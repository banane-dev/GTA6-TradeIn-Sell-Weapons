#pragma once
#include "runtime.hpp"
#include <emmintrin.h>

namespace trade {
// Two script heaps in 1.0.2.1, the young generation and the older objects.
// Never cache a dereference across frame boundaries. GC can move either side.
struct Area {
    Addr start{},size{};
    bool operator==(const Area&) const = default;
    bool contains(Addr p,size_t bytes) const {
        return start && p>=start && bytes<=size && p-start<=size-bytes;
    }
};
struct Heap {
    Area space[2]{};
    bool operator==(const Heap&) const = default;
    static Heap current() {
        Heap h{};
        for (int i=0;i<2;++i) {
            const Addr address=get<Addr>(image+(i ? 0xabce1e8 : 0xabce178));
            const Addr bytes=i ? 0x1000000 : 0x200000;
            if (!(address&7) && plausible(address,bytes)) h.space[i]={address,bytes};
        }
        return h;
    }
    bool has(Addr p,size_t bytes) const {
        return !(p&7) && (space[0].contains(p,bytes)||space[1].contains(p,bytes));
    }
    // Search aligned objects in committed script data only. Scratch reads are
    // guarded. Only a tag match reaches the (more expensive) graph checks.
    template<class Match>
    bool scan(Addr& cursor,Addr budget,U32 key,Match match) const {
        alignas(16) static U32 scratch[16384];
        const auto word=_mm_set1_epi32(static_cast<int>(key));
        while (budget && cursor<space[0].size+space[1].size) {
            const bool second=cursor>=space[0].size;
            const auto part=space[second ? 1 : 0];
            const Addr offset=cursor-(second ? space[0].size : 0);
            const Addr address=part.start+offset;
            MEMORY_BASIC_INFORMATION region{};
            if (!VirtualQuery(reinterpret_cast<void*>(address),&region,sizeof(region))) {
                cursor+=part.size-offset;
                continue;
            }
            const Addr end=ptr(region.BaseAddress)+region.RegionSize;
            if (end<=address) {cursor+=part.size-offset;continue;}
            const Addr left=std::min(end-address,part.size-offset);
            if (region.State!=MEM_COMMIT || region.Protect!=PAGE_READWRITE ||
                (region.Type!=MEM_PRIVATE && region.Type!=MEM_MAPPED)) {cursor+=left;continue;}
            const size_t size=std::min({left,budget,sizeof(scratch)});
            cursor+=size;
            budget-=size;
            if (!readBytes(address,scratch,size)) continue;
            for (size_t j=0;j<size/4;j+=4) {
                const auto block=_mm_load_si128(reinterpret_cast<const __m128i*>(scratch+j));
                if (!_mm_movemask_epi8(_mm_cmpeq_epi32(block,word))) continue;
                for (size_t k=j;k<j+4 && k<size/4;++k)
                    if (scratch[k]==key && match(address+4*k)) {cursor=0;return true;}
            }
        }
        if (cursor>=space[0].size+space[1].size) cursor=0;
        return false;
    }
};
inline bool shopKind(U32 key) {
    return key==0x6B8CA88F || key==0x8CC272BA || key==0xFF992F08; // AmmunationStand, PawnWeaponStand, shootingrange
}
inline U32 activeShop(Entity player) {
    if (!api.yes(n::shop,player.a,player.b,0x669F81FA) ||
        api.read<int>(n::wanted,player.a,player.b)!=0) return 0;
    const auto key=api.read(n::shopKey,player.a,player.b,0x6F330D45);
    return shopKind(key) ? key : 0;
}
// Shop program 83BDC / 81769 creates a service for the conversation. The
// standalone View and Locker paths (86090) have no dealer in this field.
// A4813 / A4C3C set and clear the active flag and both ped blackboard keys.
struct PurchaseReader {
    Addr cached{},cursor{};
    U64 retry{};
    U32 kind{};
    std::optional<Counter> check(const Heap& h,Addr p,Entity player) const {
        if (!h.has(p,0x90) || get<U32>(p+0x40)!=kind || get<BYTE>(p+0x46)!=1 ||
            get<BYTE>(p+0x44)!=1 || !h.has(get<Addr>(p+0x38),8)) return {};
        const auto type=get<Addr>(p)&0x00ffffffffffffffULL;
        if (!plausible(type,0x88) || get<U32>(type+0x1c)!=0x476) return {};
        const auto program=get<Addr>(type+0x50);
        if (!plausible(program,0x180) || get<U32>(program+0x10)!=0xE47A9882 ||
            get<U32>(program+0x28)!=1169 || get<U32>(program+0xf8)!=677597 ||
            get<Addr>(program+0x30)!=type-0x88ULL*0x476) return {};
        const auto npc=get<Entity>(p+0x50);
        if (!npc || npc==player || !api.yes(n::exists,npc.a,npc.b) || api.yes(n::dead,npc.a,npc.b,1)) return {};
        const auto where=api.read<Point>(n::position,npc.a,npc.b,0);
        const auto customer=api.read<Point>(n::position,player.a,player.b,0);
        if (!customer.within(where,9.f)) return {};
        return Counter{kind,npc,where};
    }
    std::optional<Counter> inStore(const Heap& h,Entity player,U64 now,U32 expected) {
        if (api.read(n::wanted,player.a,player.b)) return {};
        if (shopKind(expected)) return poll(h,player,now,expected);
        for (U32 k:{0x8CC272BAu,0x6B8CA88Fu,0xFF992F08u})
            if (auto c=poll(h,player,now,k)) return c;
        return {};
    }
    std::optional<Counter> poll(const Heap& h,Entity player,U64 now,U32 expected=0) {
        const auto k=expected ? expected : activeShop(player);
        if (kind!=k) {*this={};kind=k;}
        if (!kind || now<retry) return {};
        if (cached) {
            if (auto c=check(h,cached,player)) return c;
            cached=0;
        }
        std::optional<Counter> result;
        h.scan(cursor,expected ? 18u<<20 : 4u<<20,kind,[&](Addr q){
            result=check(h,q-0x40,player);
            if (result) cached=q-0x40;
            return result.has_value();
        });
        if (!result && !cursor) retry=now+180;
        return result;
    }
};
// The LT interaction precedes the purchase service. At this point the
// game already owns a merchant, an interaction and a "Weapons & Mods"
// action, but the purchase blackboard and type 0x476 do not exist yet.
struct ShopReader {
    PurchaseReader purchase;
    Addr cached{},controllerType{},cursor{},links{};
    U64 retry{};

    static Addr shopType(Addr object,U32 index) {
        const auto type=get<Addr>(object)&0x00ffffffffffffffULL;
        if (!plausible(type,0x88) || get<U32>(type+0x1c)!=index) return 0;
        const auto program=get<Addr>(type+0x50);
        if (!plausible(program,0x180) || get<U32>(program+0x10)!=0xE47A9882 ||
            get<U32>(program+0x28)!=1169 || get<U32>(program+0xf8)!=677597 ||
            get<Addr>(program+0x30)!=type-0x88ULL*index) return 0;
        return type;
    }
    static bool weaponLabel(U32 text) {
        // 83BDC builds six labels for a standard store, a pawn store and
        // the two-character versions. None of the locker labels match.
        switch (text) {
        case 0x1845CA86:case 0x04F9AB6C:case 0x056148C9:case 0x7CD5B7B0:
        case 0x8B3DC626:case 0x85903AB7:return true;
        default:return false;
        }
    }
    static int browseAction(const Heap& h,Addr cfg) {
        const auto list=get<Addr>(cfg+8);
        if (!h.has(list,0x18)) return 0;
        const auto array=get<Addr>(list+8);
        const auto count=get<U32>(list+0x10);
        if (!count || count>8 || !h.has(array,0x28+count*8) || get<U32>(array+8)<count) return 0;
        for (U32 j=0;j<count;++j) {
            const auto row=get<Addr>(array+0x28+j*8);
            if (h.has(row,0x18) && get<U32>(row+12)==n::browseSlot &&
                weaponLabel(get<U32>(row+16)) && shopType(row,0x435)) return get<int>(row+8);
        }
        return 0;
    }
    static std::optional<Counter> interaction(const Heap& h,Addr obj,Entity player,Entity target) {
        if (!h.has(obj,0x78) || !shopType(obj,0x35f) || !(get<U32>(obj+0x64)&2)) return {};
        const auto cfg=get<Addr>(obj+0x58);
        if (!h.has(cfg,0x24) || !shopType(cfg,0x15f)) return {};
        const auto kind=get<U32>(cfg+0x1c);
        if (!shopKind(kind)) return {};
        const auto npc=get<Entity>(obj+0x68);
        if (!npc || npc==player || (target && npc!=target)) return {};
        const int prompt=get<int>(obj+0x60),browse=browseAction(h,cfg);
        if (!prompt || !browse || !api.yes(n::hasInteraction,prompt) || !api.yes(n::hasAction,browse) ||
            api.read<int>(n::findAction,prompt,n::browseSlot)!=browse || api.yes(n::disabledAction,browse)) return {};
        if (!api.yes(n::exists,npc.a,npc.b) || !api.yes(n::isPed,npc.a,npc.b) ||
            api.yes(n::dead,npc.a,npc.b,1)) return {};
        const auto where=api.read<Point>(n::position,npc.a,npc.b,0);
        const auto customer=api.read<Point>(n::position,player.a,player.b,0);
        if (!customer.within(where,target ? 5.f : 3.5f)) return {};
        return Counter{kind,npc,where,prompt,browse};
    }
    std::optional<Counter> poll(const Heap& h,Entity player,U64 now,bool supported,
                                bool trigger,const Counter* keep) {
        if (!supported) return purchase.poll(h,player,now);
        alignas(16) Entity target{};
        if (keep) target=keep->dealer;
        else {
            const int index=api.read<int>(n::playerIndex);
            if (index<0 || !api.yes(n::interactionTarget,index,ptr(&target),0,0)) target={};
            if (!target && !trigger) return {};
        }
        if (api.read(n::wanted,player.a,player.b) || activeShop(player)) return {};
        if (cached) {
            if (auto c=interaction(h,cached,player,target)) return c;
            cached=links=0;
        }
        if (!keep && now<retry) return {};
        // A collection may move the controller and the list independently.
        // Learn its type table from the live action, never from a saved address.
        constexpr Addr budget=6u<<20;
        if (!controllerType) {
            h.scan(cursor,budget,n::browseSlot,[&](Addr q) {
                if (!h.has(q-12,0x18) || !weaponLabel(get<U32>(q+4))) return false;
                const Addr type=shopType(q-12,0x435);
                if (!type) return false;
                controllerType=type-(0x435-0x35f)*0x88;
                return true;
            });
            if (!controllerType) {if (!cursor) retry=now+180;return {};}
        }
        std::optional<Counter> result;
        h.scan(links,keep ? 18u<<20 : budget,static_cast<U32>(controllerType),[&](Addr q) {
            result=interaction(h,q,player,target);
            if (result) cached=q;
            return result.has_value();
        });
        if (!result && !links) {controllerType=0;retry=now+120;}
        return result;
    }
    bool valid(Entity ped,const Counter& store) const {
        const auto h=Heap::current();
        if (store.prompt) {
            if (api.read(n::wanted,ped.a,ped.b) || activeShop(ped)) return false;
            const auto c=interaction(h,cached,ped,store.dealer);
            return c && c->same(store);
        }
        if (purchase.kind!=store.kind || api.read(n::wanted,ped.a,ped.b)) return false;
        const auto c=purchase.check(h,purchase.cached,ped);
        return c && c->same(store);
    }
};
struct Focus {
    Guid guid{};
    U32 model{};
    bool loadout{};
    bool operator==(const Focus&) const = default;
};
struct WheelReader {
    Addr host{},owner{},cursor{},links{},cells{};
    Addr activeUi{};
    U32 highlighted{},slotName{};
    U64 retry{},tilesAfter{},linksAfter{};
    U32 lastSelection=UINT32_MAX;
    std::array<Addr,12> controllers{};
    static constexpr U32 quickSelect=0x2C790E9C;
    // Both screens use HUD_QUICK_SELECT. Mode 5 scrolls different copies
    // within the same tile, including weapons that aren't being carried.
    static constexpr U32 normalMode=4,loadoutMode=5;
    bool loadout{};
    static bool isHost(const Heap& h,Addr p) {
        if (!h.has(p,0x20)) return false;
        const auto mode=get<U32>(p+0x1c);
        return get<U32>(p+0x0c)==quickSelect &&
            h.has(get<Addr>(p+0x10),8) && (mode==normalMode || mode==loadoutMode);
    }
    static bool opened(Addr p) {return get<BYTE>(p+0x18)==1 && !get<BYTE>(p+0x19);}
    // GameModes 27B5B0 and 320E3. Match the event binding and the actual
    // view model, not just a copy of the channel name in another screen.
    Addr root(const Heap& h,Addr p) const {
        if (!h.has(p,0xe8) || get<Addr>(p+0xb0)!=host) return 0;
        const auto channel=get<Addr>(p+0xc0);
        const auto ui=get<Addr>(p+0xd8);
        if (!h.has(channel,0x48) || get<U32>(channel+8)!=quickSelect ||
            get<U32>(channel+12)!=quickSelect || !h.has(get<Addr>(channel+0x10),8) ||
            !h.has(ui,0x1c8) || !h.has(get<Addr>(ui+0x20),0x18)) return 0;
        return ui;
    }
    // Shared 5219B8/5219C0 and GameModes 7E14B, 1A0F94, 1A1945.
    // The slot controller points at the tile AND the weapon model & GUID.
    static Focus readSlot(const Heap& h,Addr ui,U32 selected,Addr c) {
        if (!h.has(c,0x20) || get<Addr>(c+8)!=ui) return {};
        const auto tile=get<Addr>(c+0x18),data=get<Addr>(c+0x10);
        if (!h.has(tile,0x68) || !h.has(data,0x48) || get<U32>(tile+8)!=selected ||
            get<BYTE>(tile+0x18)!=1) return {};
        const auto id=get<U32>(data+0x18);
        const auto guid=get<Guid>(data+0x1c);
        if (!guid || !model(id)) return {};
        return {guid,id};
    }
    Focus poll(const Heap& h,U64 now,Entity ped={}) {
        activeUi=0;highlighted=slotName=0;
        if (!host || !isHost(h,host)) {
            if (host) *this={};
            if (now<retry) return {};
            h.scan(cursor,2u<<20,quickSelect,[&](Addr q){
                if (!isHost(h,q-12)) return false;
                host=q-12;return true;
            });
            if (!host) {if (!cursor) retry=now+120;return {};}
        }
        if (!opened(host)) {cells=0;tilesAfter=linksAfter=0;controllers={};return {};}
        const bool atVehicle=get<U32>(host+0x1c)==loadoutMode;
        if (loadout!=atVehicle) {
            loadout=atVehicle;cells=0;tilesAfter=0;controllers={};lastSelection=UINT32_MAX;
        }
        auto ui=root(h,owner);
        if (!ui) {
            if (now<linksAfter) return {};
            h.scan(links,6u<<20,static_cast<U32>(host),[&](Addr q){
                ui=root(h,q-0xb0);
                if (ui) owner=q-0xb0;
                return ui!=0;
            });
            if (!ui) {if (!links) linksAfter=now+120;return {};}
            controllers={};cells=0;tilesAfter=0;
        }
        if (get<U32>(ui+0x104)!=0 || get<BYTE>(ui+0x18c) || get<BYTE>(ui+0x10f)) return {};
        const U32 selected=get<U32>(ui+0xfc);
        if (selected>=controllers.size()) return {};
        activeUi=ui;
        // GameModes 23B585 / 25D3EF set these two keys for the highlighted
        // weapon. 7E782 removes both. The tile can still be loading.
        // The script's player-level helper can still point at the equipped
        // item while RT/LT have already selected another stored copy.
        if (!loadout && ped && api.available(n::wheelLabel)) {
            highlighted=api.read(n::wheelLabel,ped.a,ped.b,0x865DAADF);
            slotName=api.read(n::wheelLabel,ped.a,ped.b,0x0FF8DB28);
            if (highlighted && !model(highlighted)) return {};
        }
        if (selected!=lastSelection) {lastSelection=selected;tilesAfter=0;}
        auto result=readSlot(h,ui,selected,controllers[selected]);
        if (!result.guid) {
            if (now<tilesAfter) return {};
            h.scan(cells,6u<<20,static_cast<U32>(ui),[&](Addr q){
                const Addr c=q-8;
                if (!h.has(c,0x20)) return false;
                const auto tile=get<Addr>(c+0x18);
                if (!h.has(tile,0x68)) return false;
                const U32 i=get<U32>(tile+8);
                if (i>=controllers.size()) return false;
                auto candidate=readSlot(h,ui,i,c);
                if (!candidate.guid) return false;
                controllers[i]=c;
                if (i!=selected) return false;
                result=candidate;
                return true;
            });
            if (!cells && !result.guid) tilesAfter=now+140;
        }
        if (!opened(host) || root(h,owner)!=ui || get<U32>(ui+0xfc)!=selected ||
            get<U32>(host+0x1c)!=(loadout ? loadoutMode : normalMode)) return {};
        result.loadout=loadout;
        return result;
    }
};
} // namespace trade
