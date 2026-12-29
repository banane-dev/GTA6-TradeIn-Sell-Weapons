#pragma once
#include "widgets.hpp"
#include "menus.hpp"
#include "retail.hpp"
namespace trade {
constexpr U32 characterItem=0x4F31C2D3,lockerItem=0x7A2BBA25,lockerSlot=0x5FF915FB,
              weaponSlot=0x7A78C04D,variantTag=0x1F303E41;
struct alignas(16) Key {Guid guid{},reserve{};};
struct alignas(16) Record {
    Guid guid{};
    U32 hash{};
    Guid parent{};
    U32 slot{};
    BYTE fitted{},flags[7]{};
    std::int64_t count{};
    U32 children{};
    BYTE expired{},pad[195]{};
    bool valid() const {
        return guid && hash && hash!=UINT32_MAX && guid!=parent && !expired && children<=8192;
    }
};
static_assert(sizeof(Record)==256 && offsetof(Record,parent)==0x14 && offsetof(Record,slot)==0x24 &&
              offsetof(Record,fitted)==0x28 && offsetof(Record,count)==0x30 && offsetof(Record,expired)==0x3c);
inline bool record(int inv,Guid guid,Record& out) {
    Key k{guid};
    out={};
    return guid && api.yes(n::record,inv,ptr(&k),ptr(&out),0) && out.guid==guid && out.valid();
}
inline bool lookup(int inv,Guid parent,U32 kind,U32 slot,Record& out) {
    Key input{parent},result{};
    return api.yes(n::lookup,inv,ptr(&input),kind,slot,ptr(&result)) &&
        record(inv,result.guid,out) && out.hash==kind && out.slot==slot && (!parent || out.parent==parent);
}
inline std::optional<Player> identify(Entity ped) {
    const auto index=api.read<int>(n::playerIndex);
    if (index<0 || !ped) return {};
    // The player-index native can give zero in free roam. Prefer the
    // persistent record of the current ped. Never guess between the leads.
    const auto lead=api.read<Entity>(n::persistent,ped.a,ped.b);
    const auto current=lead ? api.read(n::identity,lead.a,lead.b) : 0;
    const auto byIndex=api.read(n::character,index);
    if (current && (byIndex==n::jason || byIndex==n::lucia) && byIndex!=current) return {};
    const auto who=current ? current : byIndex;
    if (who!=n::jason && who!=n::lucia) return {};
    const int inv=api.read<int>(n::inv,ped.a,ped.b);
    if (!inv || inv==-1) return {};
    Record person,locker;
    const auto slot=who==n::jason ? 0xD07C7F8Du : 0xDEA71BFAu;
    if (!lookup(inv,{},characterItem,slot,person)) {
        Record wardrobe;
        if (!lookup(inv,{},0x350BCC77,0x3DABBFA7,wardrobe) || !wardrobe.parent ||
            !lookup(inv,wardrobe.parent,characterItem,slot,person)) return {};
    }
    if (!person.parent || !lookup(inv,person.guid,lockerItem,lockerSlot,locker)) return {};
    return Player{ped,inv,who,person.parent,locker.guid};
}

inline bool weaponContainer(U32 slot) {
    return slot==weaponSlot || slot==0xB0D77466 || slot==0x1D2757A5 || slot==0x2AE8F328;
}
// Only consider direct children in a weapon slot under this lead.
// Do not look up a weapon by model across both characters' inventories.
inline std::optional<std::vector<Record>> equipped(const Player& p,bool trace=false) {
    Record locker;
    if (!record(p.inventory,p.locker,locker) || locker.hash!=lockerItem ||
        locker.slot!=lockerSlot || locker.children>512) return {};
    Key parent{p.locker};
    std::vector<Record> rows;
    for (U32 i=0;i<locker.children;++i) {
        Record r;
        if (!api.yes(n::child,p.inventory,ptr(&parent),i,ptr(&r)) ||
            !r.valid() || r.parent!=p.locker) {
            if (trace) api.report("TradeIn: unreadable child %u/%u, slot=%08X, model=%08X, valid=%d parent=%d.",
                                  i,locker.children,r.slot,r.hash,r.valid(),r.parent==p.locker);
            return {};
        }
        if (!weaponContainer(r.slot)) continue;
        if (std::any_of(rows.begin(),rows.end(),[&](const Record& prev){return prev.guid==r.guid;})) return {};
        rows.push_back(r);
    }
    return rows;
}
inline bool isUnique(U32 id) {
    return unique(id) || api.yes(n::tagged,id,variantTag,0);
}
enum class QuoteSource { carried, vehiclePreview };
inline Status partsOf(const Player& p,const Record& r,Offer& out,int depth=0) {
    if (r.children>96 || (r.children && depth>=5)) return Status::locked;
    Key parent{r.guid};
    for (U32 i=0;i<r.children;++i) {
        Record c;
        if (out.parts.size()>=128 || !api.yes(n::child,p.inventory,ptr(&parent),i,ptr(&c)) ||
            !c.valid() || c.parent!=r.guid || c.guid==out.guid ||
            std::any_of(out.parts.begin(),out.parts.end(),[&](const Part& other){return other.guid==c.guid;}))
            return Status::unknown;
        // Only a known leaf can be a stored preset. quote() also checks its
        // owner, slot and the fitted standard base, regardless of UI source.
        if (unique(c.hash)) {
            if (depth || c.children) return Status::special;
        } else if (api.yes(n::tagged,c.hash,variantTag,0)) return Status::special;
        out.parts.push_back({c.guid,c.parent,c.slot,c.hash,c.fitted!=0});
        const auto status=partsOf(p,c,out,depth+1);
        if (status!=Status::available) return status;
    }
    return Status::available;
}
inline auto bodyCheck=&Engine::worn;
inline Quote assess(const Player& p,const Record& r,bool trace=false,QuoteSource source=QuoteSource::carried,const Pricing& rules={}) {
    const auto m=model(r.hash);
    if (!m || !weaponContainer(r.slot) || r.parent!=p.locker || r.count!=1 || !r.valid()) return {};
    Key key{r.guid};
    if (isUnique(r.hash)) return {Status::special};
    // The discard-unowned prompt and the wheel's Drop test are different.
    // A trunk can preview stored items. The dealer and settlement always
    // require the exact copy to be carried. Both paths check drop permission.
    const bool preview=source==QuoteSource::vehiclePreview;
    if (!preview && !api.yes(n::carrying,p.ped.a,p.ped.b,r.hash)) return {Status::locked};
    const bool worn=!preview && bodyCheck(p,r.hash,r.guid);
    if (!worn && !preview) return {Status::locked};
    const bool drop=api.yes(n::canDrop,p.ped.a,p.ped.b,ptr(&key));
    const bool owned=api.yes(n::owned,p.inventory,ptr(&key));
    if (trace) {
        api.report("TradeIn: %s slot=%08X exact=%d owned=%d drop=%d.",m->name,r.slot,worn,
                   owned,drop);
        for (U32 j=0;j<std::min(16u,r.children);++j) {
            Record c;
            if (api.yes(n::child,p.inventory,ptr(&key),j,ptr(&c)) && c.valid() && c.slot==m->slot)
                api.report("TradeIn: base %08X standard=%d named=%d fitted=%d.",c.hash,c.hash==m->base,isUnique(c.hash),c.fitted);
        }
    }
    if (!drop) return {owned ? Status::owned : Status::locked};
    Offer item{r.guid,m,{}};
    item.pickup=!owned;
    const auto status=partsOf(p,r,item);
    if (status!=Status::available) return {status};
    // Confirm an empty pickup from its own record as well as the parent's
    // enumeration, so a just-loaded or changing component tree cannot pass.
    if (item.pickup && m->base && item.parts.empty()) {
        Record live;
        if (!record(p.inventory,r.guid,live) || live.hash!=r.hash || live.parent!=p.locker ||
            live.slot!=r.slot || live.count!=1 || live.children) return {};
    }
    return quote(std::move(item),Retail::cash,rules);
}
struct Game:Engine,Widgets {
    ShopReader shops{};
    static bool samePlayer(const Player& p) {
        return api.read<Entity>(n::ped)==p.ped && identify(p.ped)==p;
    }
    bool stillHere(const Player& p,const Counter& store) const {
        const auto ped=api.read<Entity>(n::ped);
        return ped==p.ped && !paused() && playable(ped) && identify(ped)==p && shops.valid(ped,store);
    }
    static Quote inspect(const Player& p,Guid guid,const Pricing& rules={}) {
        Record r;
        return record(p.inventory,guid,r) ? assess(p,r,false,QuoteSource::carried,rules) : Quote{};
    }
    static Quote wheelQuote(const Player& p,const Focus& tile,const Pricing& rules={}) {
        Record r;
        if (!tile.guid || !tile.model || !record(p.inventory,tile.guid,r) ||
            r.guid!=tile.guid || r.hash!=tile.model) return {};
        return assess(p,r,false,tile.loadout ? QuoteSource::vehiclePreview : QuoteSource::carried,rules);
    }
    static std::vector<Offer> list(const Player& p,bool trace=false,const Pricing& rules={}) {
        std::vector<Offer> result;
        if (auto rows=equipped(p,trace)) {
            for (auto& r:*rows) {
                auto q=assess(p,r,trace,QuoteSource::carried,rules);
                if (trace && q) {
                    const auto& o=q.offer;
                    api.report("TradeIn: offer %s %s $%d (basis $%d, parts %d/$%d, finishes %d/$%d).",
                        o.legendary ? "legendary" : o.pickup ? "pickup" : "owned",o.item->name,o.price,o.retail,o.extras,o.hardware,o.finishes,o.paint);
                    if (bodyCheck==&Engine::worn) Engine::reportCopy(p,q.offer);
                }
                if (q) result.push_back(std::move(q.offer));
            }
            if (trace) api.report("TradeIn: %u weapon records, %u offers.",static_cast<U32>(rows->size()),static_cast<U32>(result.size()));
        } else if (trace) api.log("TradeIn: locker unreadable.");
        return result;
    }
    U32 transaction{},lastState{};
    bool tracking{},requestSeen{};
    const char* lockerStatus="not checked";
    void observeRemoval(const Player& p) {
        if (!tracking) return;
        const auto state=api.read(n::transactionState,p.inventory,transaction);
        if (state && state!=UINT32_MAX) requestSeen=true;
        if (state!=lastState) api.report("TradeIn: carried request %08X state=%u.",transaction,state);
        lastState=state;
    }
    bool remove(const Player& p,const Offer& offer,Addr purse) {
        // Resolve the live item inside the game's native lock. The old
        // generic inventory request could leave a carried weapon equipped.
        tracking=requestSeen=false;
        lockerStatus="not checked";
        Widgets::lock();
        __try {
            tracking=Engine::releaseCarried(p,offer,purse,transaction);
        } __finally {Widgets::unlock();}
        lastState=UINT32_MAX;
        api.report("TradeIn: carried removal %08X request=%08X accepted=%d.",offer.item->hash,transaction,tracking);
        observeRemoval(p);
        return tracking;
    }
    bool releasedToLocker(const Player& p,const Offer& sold) {
        // Keep the last blocker for the one diagnostic at settlement timeout.
        // Never log per frame, player IDs or the contents of the locker.
        auto reject=[&](const char* reason){lockerStatus=reason;return false;};
        if (!tracking || !requestSeen || lastState!=0) return reject("removal not confirmed");
        if (sold.pickup || !sold.item) return reject("pickup still listed");
        if (api.yes(n::carrying,p.ped.a,p.ped.b,sold.item->hash)) return reject("still carried");
        if (bodyCheck(p,sold.item->hash,sold.guid)) return reject("still equipped");
        // A missing model, a different character's copy or an unreadable
        // locker is never sufficient evidence of a successful transfer.
        Record live;
        Key key{sold.guid};
        if (!record(p.inventory,sold.guid,live)) return reject("missing record");
        if (live.hash!=sold.item->hash || live.count!=1 || live.parent!=p.locker ||
            !weaponContainer(live.slot)) return reject("inconsistent record");
        if (!api.yes(n::owned,p.inventory,ptr(&key))) return reject("ownership changed");
        Offer current{sold.guid,sold.item,{}};
        if (partsOf(p,live,current)!=Status::available) return reject("unreadable components");
        lockerStatus="confirmed";
        if (!sold.item->base) return current.parts.empty() || reject("unexpected components");
        // Allow a stowed base equipped before sale to have "fitted" cleared. Match
        // the actual base record under the reserved weapon ID in that case.
        // Never credit a different fitted preset or a substituted component.
        const U32 expected=sold.legendary ? sold.legendary : sold.item->base;
        const Part* base=nullptr;
        for (const auto& part:current.parts) {
            if (part.parent!=sold.guid || part.slot!=sold.item->slot) continue;
            if (part.id!=expected) {
                if (part.fitted) return reject("different active preset");
                continue;
            }
            if (base) return reject("ambiguous base");
            base=&part;
        }
        if (!base) return reject("missing base");
        return std::any_of(sold.parts.begin(),sold.parts.end(),[&](const Part& old) {
            return old.parent==sold.guid && old.slot==base->slot && old.id==expected && old.guid==base->guid;
        }) || reject("different base ID");
    }
    static std::optional<bool> gone(const Player& p,Guid guid,U32 weapon) {
        // A temporary gap in the locker must not qualify a gun that is
        // still linked to the active character in the weapon wheel.
        if (bodyCheck(p,weapon,guid)) return false;
        auto rows=equipped(p);
        if (!rows) return {};
        for (auto& item:*rows) if (item.guid==guid) return false;
        Key key{guid};Record raw;
        if (api.yes(n::record,p.inventory,ptr(&key),ptr(&raw),0)) return false;
        // A successful parent read distinguishes a missing GUID from unload.
        if (!record(p.inventory,p.locker,raw) || raw.hash!=lockerItem || raw.slot!=lockerSlot) return {};
        return true;
    }
};
} // namespace trade
