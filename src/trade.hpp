#pragma once
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>
#include "../build/locale_data.hpp"

namespace trade {
using U32=std::uint32_t;
using U64=std::uint64_t;
using Addr=std::uintptr_t;
struct Guid {
    U32 w[4]{};
    bool operator==(const Guid&) const = default;
    explicit operator bool() const { return *this!=Guid{}; }
};
struct Entity {
    U64 a{}, b{};
    bool operator==(const Entity&) const = default;
    explicit operator bool() const { return (a|b)!=0; }
};
struct Player {
    Entity ped{};
    int inventory{};
    U32 who{};
    Guid root{}, locker{};
    bool operator==(const Player&) const = default;
};
struct Point {
    float x{},y{},z{},unused{};
    bool valid() const {
        return std::abs(x)<50000 && std::abs(y)<50000 && std::abs(z)<10000 && (x!=0 || y!=0);
    }
    bool within(const Point& to,float radius=35.f) const {
        const float dx=x-to.x,dy=y-to.y,dz=z-to.z;
        return valid() && to.valid() && dx*dx+dy*dy+dz*dz<=radius*radius;
    }
};
static_assert(sizeof(Guid)==16 && sizeof(Point)==16 && sizeof(Entity)==16);
struct Model {
    U32 hash,slot,base;
    int estimate,first,count;
    const char* name;
    int category{},family{},finishFirst{},finishCount{};
};
struct Upgrade { U32 slot,hash; };
struct FinishSlot { U32 slot; int first,count; };
struct Variant { U32 hash,weapon,slot; const char* name; };
#include "catalog.inc"
inline const Model* model(U32 hash) {
    auto entry=std::lower_bound(std::begin(models),std::end(models),hash,
                               [](const Model& m,U32 key){return m.hash<key;});
    return entry!=std::end(models) && entry->hash==hash ? entry : nullptr;
}
inline const Variant* variant(U32 hash) {
    const auto it=std::lower_bound(std::begin(variants),std::end(variants),hash,
                                   [](const Variant& v,U32 key){return v.hash<key;});
    return it!=std::end(variants) && it->hash==hash ? it : nullptr;
}
inline bool unique(U32 hash) {return variant(hash)!=nullptr;}
struct Part {
    Guid guid{},parent{};
    U32 slot{},id{};
    bool fitted{};
    bool operator==(const Part&) const = default;
};
struct Pricing {
    int base=35,parts=15,finishes=7,maximum=85,rounding=5;
    bool sellLegendary=false;
    int legendaryPercent=300; // fixed-point, i.e. 3.00x
    int bonusMin=15,bonusMax=50,bonusStep=5,bonusChance=100,bonusHours=24;
};
constexpr int walletCap=20000;
struct Offer {
    Guid guid{};
    const Model* item{};
    std::vector<Part> parts;
    int extras{},price{},retail{},bonus{};
    bool paid{},pickup{};
    int hardware{},paint{},finishes{};
    U32 legendary{};
    int legendaryBasis{};
    bool validPrice() const {return price>0 && price<(legendary ? legendaryBasis : retail);}
    bool fits(int cash) const {
        return cash>=0 && cash<=walletCap && (paid || (validPrice() && price<=walletCap-cash));
    }
    bool operator==(const Offer&) const = default;
};
// Keep the buy-back ceiling separate from part prices. Build 1794606036
// has a $25 item record for the loot-only Shocker, no shop offer. Use the
// entry revolver as a comparable only for that known placeholder.
inline int buyValue(const Model& m,int cash) {
    if (cash<0 || cash>100000) return 0;
    if (!cash) return m.estimate;
    switch (m.hash) {
    case 0xF591E1D5: return cash==25 ? 600 : cash;
    case 0x58A6DAA2: return std::min(cash,1700); // K17 MCD at Big Shots
    case 0xF238661C: return std::min(cash,350);  // Moreland 850, Gear Up
    case 0xE685E32F: return std::min(cash,450);  // Mediator, Gear Up
    default: return cash;
    }
}
inline bool isFinish(const Model& m,const Part& p) {
    for (int j=m.finishFirst;j<m.finishFirst+m.finishCount;++j) {
        const auto& f=finishSlots[j];
        if (p.slot==f.slot && std::binary_search(finishIds+f.first,finishIds+f.first+f.count,p.id))
            return true;
    }
    return false;
}
// One category per branch and time window. Reopening the menu cannot
// reroll a bonus. The default schedule keeps the existing weighted rates.
struct Special {
    int family{-1},bonus{};
    bool operator==(const Special&) const = default;
    explicit operator bool() const {return family>=0;}
    static U32 period(int clock,const Pricing& rules) {
        return static_cast<U32>(clock)/(3600u*rules.bonusHours);
    }
    static Special at(Point branch,int clock,const Pricing& rules={}) {
        if (!branch.valid() || clock<=0 || !rules.bonusChance) return {};
        const auto x=static_cast<U32>(std::lround(branch.x/32.f));
        const auto y=static_cast<U32>(std::lround(branch.y/32.f));
        const auto day=period(clock,rules);
        const U32 branchId=x*73856093u ^ y*19349663u;
        U32 s=branchId ^ day*83492791u;
        s^=s>>16; s*=0x7feb352du; s^=s>>15; s*=0x846ca68bu; s^=s>>16;
        constexpr int families[]={0,11,4,2,6,1,8,5,12,3,7,9};
        constexpr int bonuses[]={15,20,20,25,25,30,30,30,35,35,40,45,50};
        const auto index=(branchId%12u + day*((branchId&256u) ? 5u : 7u))%12u;
        if (static_cast<int>((s>>16)%100u)>=rules.bonusChance) return {};
        if (rules.bonusMin==15 && rules.bonusMax==50 && rules.bonusStep==5)
            return {families[index],bonuses[s%std::size(bonuses)]};
        const int steps=(rules.bonusMax-rules.bonusMin)/rules.bonusStep+1;
        return {families[index],rules.bonusMin+static_cast<int>(s%steps)*rules.bonusStep};
    }
    static int rounded(int price,int percent,int unit=5) {
        const int denom=unit*100;
        return std::max(unit,static_cast<int>((std::int64_t(price)*percent+denom/2)/denom)*unit);
    }
    // At low cost, credit approximately the given fraction of the extras.
    // The premium grows more slowly as their cost approaches the gun price.
    // Separate subtotals keep an expensive sight from swallowing a paint job.
    static int premium(int retail,int cost,int percent,int unit=5) {
        if (cost<=0 || !percent) return 0;
        const auto denom=100LL*unit*(retail+cost);
        const auto value=std::int64_t(retail)*cost*percent;
        return std::max(unit,static_cast<int>((value+denom/2)/denom)*unit);
    }
    void apply(Offer& o,const Pricing& rules={}) const {
        if (!o.item || o.retail<2 || o.retail>100000) {o.price=o.bonus=0;return;}
        o.bonus=family==o.item->family ? bonus : 0;
        // The extra percentage always applies to the actual normal quote.
        // Reopening, repeating a quote or changing shops cannot compound it.
        const int unit=rules.rounding;
        int base=rounded(o.retail,rules.base,unit)+premium(o.retail,o.hardware,rules.parts,unit)+
                 premium(o.retail,o.paint,rules.finishes,unit);
        int basis=o.retail;
        if (o.legendary) {
            if (!rules.sellLegendary) {o.price=0;return;}
            // Scale the base and the ceiling together. An 85% ceiling on
            // the standard model alone would swallow a 3x multiplier.
            basis=o.legendaryBasis=(o.retail*rules.legendaryPercent+50)/100;
            base=rounded(base,rules.legendaryPercent,unit);
        }
        const int offer=o.bonus ? rounded(base,100+o.bonus,unit) : base;
        const int maximum=basis*rules.maximum/100;
        const int ceiling=maximum<unit ? std::max(1,maximum) : maximum/unit*unit;
        o.price=std::min({offer,ceiling,basis-1});
    }
};
enum class Status { unknown, special, owned, locked, available };
struct Quote {
    Status status{};
    Offer offer{};
    explicit operator bool() const { return status==Status::available; }
};
// The caller has already checked the player, slot, ownership and variant tag.
// The dealer and both wheels price exactly the same active configuration.
// Keep inactive presets in the snapshot so settlement detects a change.
template<class ReadPrice>
inline Quote quote(Offer o,ReadPrice readPrice,const Pricing& rules={}) {
    const auto* m=o.item;
    if (!m || !o.guid || o.parts.size()>128) return {};
    Guid base{};
    o.legendary=0;o.legendaryBasis=0;
    bool activeBase=false,hasPresets=false;
    for (const Part& p:o.parts) {
        if (const auto* preset=variant(p.id)) {
            if ((o.pickup && !p.fitted) || !p.guid || p.parent!=o.guid || !m->base ||
                p.slot!=m->slot || preset->slot!=m->slot || preset->weapon!=m->hash)
                return {Status::special};
            if (p.fitted) {
                if (!rules.sellLegendary || o.legendary) return {Status::special};
                o.legendary=p.id;
            }
            hasPresets=true;
            continue;
        }
        if (p.parent==o.guid && p.slot==m->slot) {
            if (p.id!=m->base || base) return {Status::locked};
            if (!p.guid) return {Status::locked};
            base=p.guid;
            activeBase=p.fitted;
        }
    }
    if (hasPresets) {
        if (activeBase==bool(o.legendary)) return {Status::special};
        // The game can enumerate inactive configurations in a different order.
        std::sort(o.parts.begin(),o.parts.end(),[](const Part& a,const Part& b){
            return std::lexicographical_compare(std::begin(a.guid.w),std::end(a.guid.w),
                                                std::begin(b.guid.w),std::end(b.guid.w));
        });
    }
    // A plain pickup may have no component records at all. Never extend
    // this exception to an owned weapon or a partial/unknown assembly.
    if (m->base && !base && !o.legendary && !(o.pickup && o.parts.empty())) return {Status::locked};
    if (!m->base && !o.parts.empty()) return {Status::locked};
    o.retail=buyValue(*m,readPrice(m->hash));
    if (o.retail<2) return {Status::unknown};
    o.extras=o.hardware=o.paint=o.finishes=0;
    for (size_t j=0;j<o.parts.size();++j) {
        const auto& p=o.parts[j];
        if (!activeBase || !p.fitted || p.parent!=base) continue;
        for (size_t k=0;k<j;++k) {
            const auto& prev=o.parts[k];
            if (prev.parent==base && prev.fitted && prev.slot==p.slot) return {Status::locked};
        }
        const auto first=upgrades+m->first;
        const bool part=std::any_of(first,first+m->count,[&](const Upgrade& u){
            return p.slot==u.slot && p.id==u.hash;
        });
        if (!part && !isFinish(*m,p)) continue;
        int amount=readPrice(p.id);
        if (amount<0 || amount>100000 || (part && !amount)) return {Status::unknown};
        if (part) {
            ++o.extras;
            o.hardware+=amount;
        } else {
            // Three reward wraps have no cash offer. Value them like the
            // least expensive priced wrap. Unpriced internal slots add $0.
            if (!amount && (p.id==0x60B03D92 || p.id==0x4C6FB916 || p.id==0x36122A02)) amount=325;
            if (amount) {++o.finishes;o.paint+=amount;}
        }
    }
    Special{}.apply(o,rules);
    if (!o.validPrice()) return {};
    return {Status::available,std::move(o)};
}

struct Settings {
    int limit=2, hours=24;
    l10n::Selection language;
    Pricing pricing;
    bool wheel=true,markers=true,debug=false;
};
struct Sale {
    Point where{};
    int when{};
    Guid guid{};
    // Use the reserved fourth coordinate of the on-disk record to keep
    // paid locker IDs after the shop cooldown. Position math only uses XYZ.
    void keepCopy(bool keep) {where.unused=keep ? 1.f : 0.f;}
    bool keptCopy() const {return where.unused==1.f;}
    // The same inventory ID also exists in saves made before its sale.
    bool applies(Guid copy,int clock) const {return guid && guid==copy && when<=clock;}
};
struct Availability { int left{},wait{}; };
struct History {
    std::vector<Sale> sales;
    bool sold(Guid guid,int clock) const {
        return std::any_of(sales.begin(),sales.end(),[&](const Sale& s){return s.applies(guid,clock);});
    }
    // Keep the most recent 72 game hours, including future records if the
    // player loaded an earlier save. A future sale never blocks the past.
    void prune(int now) {
        std::erase_if(sales,[=](const Sale& s){return !s.keptCopy() && now-s.when>=72*3600;});
    }
    Availability at(Point p,int now,const Settings& settings) const {
        std::vector<int> remaining;
        for (auto& s:sales) {
            const int age=now-s.when;
            if (age>=0 && age<settings.hours*3600 && p.within(s.where))
                remaining.push_back(settings.hours*3600-age);
        }
        const int n=static_cast<int>(remaining.size());
        if (n<settings.limit) return {settings.limit-n,0};
        std::sort(remaining.begin(),remaining.end());
        return {0,remaining[n-settings.limit]};
    }
    std::vector<Point> full(int now,const Settings& settings) const {
        std::vector<Point> locations;
        for (auto& s:sales) {
            if (now<s.when || now-s.when>=settings.hours*3600) continue;
            if (std::none_of(locations.begin(),locations.end(),[&](Point p){return p.within(s.where);})
                && !at(s.where,now,settings).left) locations.push_back(s.where);
        }
        return locations;
    }
};
struct Counter {
    U32 kind{};
    Entity dealer{};
    Point where{};
    int prompt{},browse{};
    Point branch{};
    Special special(int clock,const Pricing& rules={}) const {return Special::at(branch.valid() ? branch : where,clock,rules);}
    bool same(const Counter& other) const {
        return kind==other.kind && dealer==other.dealer && prompt==other.prompt &&
            browse==other.browse && where.within(other.where,6.f);
    }
};

// Both game operations are asynchronous. Reserve before submitting either.
// Only two consistent reads of the removed copy authorize a single payout.
enum class Phase { idle, paying, removing, stopped };
enum class Outcome { waiting, refused, review, sold };
struct Exchange {
    Phase phase{};
    Player player{};
    Counter shop{};
    Offer item{};
    int cash{},epoch{},absent{};
    bool retained{};
    Pricing rules{};
    U64 since{};
    Addr purse{};
    bool busy() const { return phase==Phase::paying || phase==Phase::removing; }
    Outcome stop() { phase=Phase::stopped; return Outcome::review; }
    template<class Book>
    Outcome cancel(Book& book) {
        if (!book.cancel()) return stop();
        phase=Phase::idle;
        return Outcome::refused;
    }
    template<class Game,class Book>
    Outcome start(Game& g,Book& book,const Player& p,const Counter& store,const Offer& agreed,
                  const Settings& cfg,int clock,U64 now) {
        if (phase!=Phase::idle || !agreed.item || !agreed.guid || !agreed.validPrice() ||
            book.history.sold(agreed.guid,clock) ||
            !book.ready || agreed.paid!=book.legacy.applies(agreed.guid,clock) ||
            !book.history.at(store.where,clock,cfg).left ||
            !g.stillHere(p,store)) return Outcome::refused;
        auto check=g.inspect(p,agreed.guid,cfg.pricing);
        store.special(clock,cfg.pricing).apply(check.offer,cfg.pricing);
        check.offer.paid=agreed.paid;
        if (!check || check.offer!=agreed) return Outcome::refused;
        auto balance=g.balance(p);
        if (!balance.purse || !agreed.fits(balance.amount))
            return Outcome::refused;
        player=p;shop=store;item=agreed;epoch=clock;since=now;
        cash=balance.amount;purse=balance.purse;absent=0;retained=false;rules=cfg.pricing;
        if (!book.reserve({store.where,clock,item.guid})) return Outcome::refused;
        phase=Phase::removing;
        if (!g.remove(player,item,purse)) return cancel(book);
        return Outcome::waiting;
    }
    template<class Game,class Book>
    Outcome step(Game& g,Book& book,int clock,U64 now) {
        if (!busy()) return Outcome::waiting;
        if (clock<epoch || clock-epoch>600 || !g.samePlayer(player)) return stop();
        const auto b=g.balance(player);
        if (b.purse!=purse) return stop();
        if (phase==Phase::removing) {
            const auto gone=g.gone(player,item.guid,item.item->hash);
            // An owned weapon can leave the carried set but keep its exact
            // locker ID. Require a completed request and two stable readings.
            const bool stored=gone && !*gone && now-since>=250 && g.releasedToLocker(player,item);
            if (!gone || (!*gone && !stored)) {
                absent=0;
                if (now-since<3000) return Outcome::waiting;
                // A failed request must not lock every dealer. Only release
                // the reservation when the same weapon is still in hand.
                const auto kept=g.inspect(player,item.guid,rules);
                if (gone && kept && kept.offer.guid==item.guid && kept.offer.item==item.item)
                    return cancel(book);
                return stop();
            }
            if (retained!=stored) {absent=0;retained=stored;}
            if (++absent<2) return Outcome::waiting;
            if (!item.paid) {
                if (!item.fits(b.amount)) return stop();
                cash=b.amount;
                phase=Phase::paying;
                since=now;
                if (!g.credit(player,purse,cash,item.price)) return stop();
                return Outcome::waiting;
            }
        } else {
            if (b.amount==cash && now-since<5000) return Outcome::waiting;
            if (b.amount!=cash+item.price) return stop();
        }
        if (!book.commit(retained)) return stop();
        phase=Phase::idle;
        return Outcome::sold;
    }
};
} // namespace trade
