#pragma once
#include "cooldown.hpp"
#include "store.hpp"
#include "mapcard.hpp"

namespace trade {
// Same world marker index as Switchboard. We only read the keys here.
// The game's own map functions resolve and label each current shop pin.
inline constexpr Signature mapIndexChecks[]={
    {0x2F6A010,{0x56,0x57,0x85,0xC9,0x0F,0x84,0xB1,0x00,0x00,0x00,0x44,0x8B,0x0D,0x4F,0xB0,0xEB}},
    {0x2F6A072,{0xF3,0x44,0x0F,0xBC,0xDE,0x49,0x69,0xFB,0xD0,0x00,0x00,0x00,0x41,0x39,0x0C,0x3A}},
};
inline constexpr Signature mapNameChecks[]={
    {0x44F85E0,{0x56,0x57,0x48,0x83,0xEC,0x38,0x85,0xC9,0x74,0x3E,0x48,0x89,0xD7,0xE8,0xDE,0xC0}},
    {0x375E010,{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x28,0x48,0x89,0xD6,0x48,0x89,0xCF,0x31}},
    {0x0C1B770,{0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x8A,0x81,0x4B,0x01,0x00,0x00,0x48,0x89,0xD7}},
    {0x0C1B950,{0x56,0x48,0x83,0xEC,0x20,0x31,0xD2,0x48,0x89,0xCE,0xE8,0x11,0x00,0x00,0x00,0x48}},
    {0x0420340,{0x48,0x8D,0x81,0xC0,0x00,0x00,0x00,0xC3,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC}}
};
// The pause-map description, pin name and cooldown icon have different
// dependencies. A blocked icon must never take down the shop descriptions.
struct MapSupport {
    bool index{},names{},clocks{};
    MapCard::Provider text{};
    static MapSupport detect(MapOwner owns=mapModuleOwns) {
        MapSupport support;
        const bool pins=matches(pinChecks);
        // SaddleGear only filters rider initials on personal motorcycles.
        support.clocks=pins && matches(removeChecks) && (matches(appendChecks) ||
            mapForwarder(appendChecks[0],L"SaddleGear.asi",owns));
        support.index=matches(mapIndexChecks);
        if (support.index) {
            support.names=pins && matches(mapNameChecks);
            support.text=MapCard::provider(owns);
        }
        return support;
    }
};
struct ShopLabels {
    struct Table {
        U32 count{},pad{};
        Addr data{};
        bool operator==(const Table&) const = default;
        bool valid() const {
            return std::has_single_bit(count) && count<=4096 && !(data&15) && plausible(data,count*0xd10ull);
        }
    };
    struct Name {const char* text{};U32 key{};};
    struct Branch {U32 group{};Point position{};};
    bool enabled{},names{},cards{},logged{},checked{},named{};
    Table table{};
    std::vector<Branch> shops;
    U64 rescan{},refresh{};
    U32 bucket{},day{},language{UINT32_MAX};
    size_t cursor{};

    bool languageChanged(U32 current) {
        if (current==language) return false;
        // A language switch replaces the dictionary even on the same game
        // day. Repopulate the new entries as soon as the story script resumes.
        language=current;cursor=0;refresh=0;rescan=0;
        return true;
    }
    static bool dedicated(U32 type) {
        // A pawn counter has a separate gun icon. Leave its other pin alone.
        return type==0x5869864A || type==0x51029D88 || type==0xFF992F08;
    }
    static std::string shopName(U32 id,U32 type,msg::Text tr) {
        // Location keys can be unloaded while the shop itself is off-screen.
        // Only use a chain name for an unambiguous weapon-shop category.
        if (!dedicated(type)) return {};
        auto title=Retail::label(id);
        if (title.empty()) title=Retail::label(type);
        if (!title.empty()) return title;
        if (type==0x5869864A) return "Ammu-Nation";
        if (type==0x51029D88) return "Pawn & Gun";
        return tr(msg::SellWeapons);
    }
    static U32 shopKey(Addr row) {
        if ((get<U32>(row+0x18)&5u)!=1) return 0;
        const auto def=get<Addr>(row+0x10);
        if (!plausible(def,0x18)) return 0;
        const auto data=get<Addr>(def+0x10);
        if (!plausible(data,0x38) || get<U32>(data+0x34)!=3) return 0;
        return get<U32>(row);
    }
    static bool mayReplace(const Name& current,U32 key,const char* original,const char* desired) {
        if (!current.text) return current.key==key && desired;
        char text[192]{};
        for (size_t j=0;j<sizeof(text);++j) {
            if (!readBytes(ptr(current.text)+j,text+j,1)) return false;
            if (!text[j]) {
                if (desired && !std::strcmp(text,desired)) return false;
                // A game-owned literal may still be present after an ASI reload.
                const auto n=std::strlen(original);
                if (j<=n+4 || std::memcmp(text,original,n) || std::memcmp(text+n," · ",4)) return false;
                // The native label can outlive a language change. Recognise
                // all configured rates and the translated percent placements.
                std::string_view previous{text+n+4,j-n-4};
                const auto plus=previous.find('+');
                if (plus==std::string_view::npos) return false;
                previous.remove_prefix(plus+1);
                const bool leading=previous.starts_with('%');
                if (leading) previous.remove_prefix(1);
                int rate=0;
                while (!previous.empty() && previous.front()>='0' && previous.front()<='9') {
                    rate=rate*10+(previous.front()-'0');
                    if (rate>200) return false;
                    previous.remove_prefix(1);
                }
                if (!rate) return false;
                if (leading) return previous.empty() || previous.starts_with(' ');
                if (previous.starts_with(' ')) previous.remove_prefix(1);
                return previous.starts_with('%') || previous.starts_with("\xd9\xaa");
            }
        }
        return false;
    }
    static bool update(int pin,U32 key,const char* original,const char* desired) {
        // VI_SET_BLIP_NAME after conversion of its script string. The HUD
        // copies the temporary into its own storage, including deferred jobs.
        bool changed=false;
        Widgets::lock();
        __try {
            const auto obj=reinterpret_cast<Addr(*)(int)>(image+0x15446d0)(pin);
            if (plausible(obj,0x150) && get<int>(obj+0x140)==pin &&
                mayReplace(get<Name>(obj+0xc0),key,original,desired)) {
                Name label{nullptr,key};
                if (desired) reinterpret_cast<Name*(*)(Name*,const char*,bool)>(image+0x375e010)(&label,desired,true);
                if (!desired || label.text) {
                    reinterpret_cast<void(*)(Addr,const Name*)>(image+0xc1b770)(obj,&label);
                    changed=true;
                }
                if (desired) reinterpret_cast<void(*)(Name*)>(image+0xc1b950)(&label);
            }
        } __finally {Widgets::unlock();}
        return changed;
    }
    Point nearest(Point here,float radius) const {
        Point best{};
        for (const auto& shop:shops) if (here.within(shop.position,radius)) {
            const auto p=shop.position;
            const auto x=here.x-p.x,y=here.y-p.y,z=here.z-p.z;
            best=p;radius=std::sqrt(x*x+y*y+z*z);
        }
        return best;
    }
    void scan(U64 now) {
        if (!bucket && now<rescan) return;
        const auto index=get<Table>(image+0x9e25070);
        if (!index.valid() || index!=table) {
            table=index;bucket=0;shops.clear();cursor=0;
            if (!index.valid()) {rescan=now+1000;return;}
        }
        const auto end=std::min(index.count,bucket+12);
        for (;bucket<end;++bucket) {
            const auto base=index.data+bucket*0xd10ull;
            BYTE tags[16]{};
            if (!readBytes(base,tags,sizeof(tags))) continue;
            for (int j=0;j<16;++j) {
                if (tags[j]>=128) continue;
                const auto id=shopKey(base+16+j*0xd0);
                if (!id || (id&127)!=tags[j] || !dedicated(api.read(n::attribute,id,0x0F22D5C9))) continue;
                const auto p=api.read<Point>(n::groupPos,id);
                if (!p.valid()) continue;
                auto it=std::find_if(shops.begin(),shops.end(),[&](const Branch& b){return b.group==id;});
                if (it!=shops.end()) it->position=p;
                else if (shops.size()<96) shops.push_back({id,p});
            }
        }
        if (bucket==index.count) {
            if (!logged && !shops.empty()) {
                api.report("TradeIn: %u weapon shops indexed for map offers.",static_cast<U32>(shops.size()));
                logged=true;
            }
            bucket=0;rescan=now+(shops.empty() ? 2000 : 30000);
        }
    }
    static std::string offer(const Branch& shop,int clock,const Book& book,const Settings& cfg,msg::Text tr) {
        if (!cfg.markers || clock<=0 || !book.ready || book.interrupted ||
            !ShopClock::available(shop.group) || !book.history.at(shop.position,clock,cfg).left) return {};
        return promotion(Special::at(shop.position,clock,cfg.pricing),tr);
    }
    void tick(U64 now,int clock,const Book& book,const Settings& cfg,msg::Text tr) {
        if (!enabled) return;
        scan(now);
        if (!cards && !names) return;
        const auto current=Special::period(clock,cfg.pricing);
        if (day!=current) {day=current;cursor=0;refresh=0;}
        if (now<refresh || shops.empty()) return;
        // One shop per frame. Never recreate the vanilla marker or its style.
        if (cursor>=shops.size()) {
            if (bucket) return; // still indexing other branches
            cursor=0;
        }
        const auto shop=shops[cursor++];
        if (cursor==shops.size() && !bucket) refresh=now+3500;
        const auto id=shop.group;
        const auto type=api.read(n::attribute,id,0x0F22D5C9);
        if (!dedicated(type)) return;
        const int pin=api.read<int>(n::groupPin,id,-1);
        const auto group=pin>0 ? api.read(n::pinGroup,pin) : 0u;
        const auto nearPin=pin>0 && api.read<Point>(n::pinPos,pin).within(shop.position,40.f);
        auto original=shopName(id,type,tr);
        const auto bonus=offer(shop,clock,book,cfg,tr);
        const bool active=!bonus.empty();
        if (!checked) {
            api.report("TradeIn: map shop %08X pin=%d owner=%08X near=%d active=%d name=%s.",
                       id,pin,group,nearPin,active,original.c_str());
            checked=true;
        }
        if (!nearPin || group!=id || original.empty()) return;
        if (cards) {
            char title[192]{};
            const auto result=MapCard::update(id,bonus.c_str(),title);
            if (*title) original=title;
            if (result==MapCard::Result::updated || result==MapCard::Result::restored)
                api.report("TradeIn: map card %08X %s: %s (%s).",id,original.c_str(),active ? bonus.c_str() : "restored",
                           *title ? "location title" : "description");
        }
        if (!names) return;
        const auto line=original+" · "+bonus;
        if (line.size()>=190) return;
        if (update(pin,id,original.c_str(),active ? line.c_str() : nullptr) && (cfg.debug || !named)) {
            api.report("TradeIn: native map label %08X: %s.",id,active ? line.c_str() : original.c_str());
            named=true;
        }
    }
};
} // namespace trade
