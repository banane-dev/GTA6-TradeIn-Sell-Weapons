#pragma once
#include "widgets.hpp"

namespace trade {
struct ShopClock {
    U32 group{};
    int pin{};
    Point anchor{};

    static bool merchant(U32 group) {
        if (!group) return false;
        switch (api.read(n::attribute,group,0x0F22D5C9)) {
        case 0x5869864A: // Ammunation
        case 0xAE8A0040: // Pawn
        case 0x51029D88: // PawnWeapon
        case 0x0C04126D: // PawnShop
        case 0xFF992F08: // ShootingRange
            return true;
        default: return false;
        }
    }
    static bool available(U32 group) {
        // Leave the game's own closure, suppression and timed states alone.
        constexpr U32 blocked=(1u<<12)|(1u<<13)|(1u<<17);
        return (api.read(n::groupFlags,group)&(blocked|5u))==1;
    }
    bool sameMarker() const {
        // DOES_BLIP_EXIST additionally requires a script registration.
        // Permanent world pins are validated by the owning group, position
        // and the live HUD object's generation in Widgets::readClock.
        return pin>0 && api.read(n::pinGroup,pin)==group &&
            merchant(group) && api.read<Point>(n::pinPos,pin).within(anchor,40.f);
    }
    static U32 nearest(Point p) {
        p.unused=0;
        const auto v=std::bit_cast<std::array<U64,2>>(p);
        return api.read(n::closestGroup,v[0],v[1],std::bit_cast<U32>(40.f),0x3BCF3E4C); // Shops
    }
    static ShopClock find(Point anchor) {
        // In a shopping strip, a different business can be closer to the
        // counter than the gun shop's entrance. Try its immediate vicinity.
        constexpr Point offsets[]={{},{10,0},{-10,0},{0,10},{0,-10}};
        U32 seen[std::size(offsets)]{};
        size_t count=0;
        U32 found=0;
        for (auto off:offsets) {
            const auto group=nearest({anchor.x+off.x,anchor.y+off.y,anchor.z});
            if (!group || std::find(seen,seen+count,group)!=seen+count) continue;
            seen[count++]=group;
            if (!merchant(group) || !api.read<Point>(n::groupPos,group).within(anchor,40.f)) continue;
            if (found) return {}; // ambiguous fallback
            found=group;
            if (off.x==0 && off.y==0) break;
        }
        if (!found || !available(found)) return {};
        ShopClock result{found,api.read<int>(n::groupPin,found,-1),anchor};
        return result.sameMarker() ? result : ShopClock{};
    }
};

struct Cooldown {
    bool markers{},hints{};
    U64 next{},hideAt{};
    std::int64_t release{};
    Point visit{};
    Prompt fallback{4};
    std::vector<ShopClock> attached;

    template<class Backend>
    void syncMap(const std::vector<Point>& full,Backend& game,bool debug) {
        // Never create a blip, change its sprite/name, or set shop flags.
        // If a script respawns a blip, resolve the new handle on this pass.
        std::erase_if(attached,[&](const ShopClock& b) {
            if (!b.sameMarker()) return true;
            if (!ShopClock::available(b.group)) return false;
            const auto present=game.clockState(b.pin);
            if (present<0) return false;
            if (!present) return true;
            if (markers && std::any_of(full.begin(),full.end(),[&](Point p){return p.within(b.anchor);})
                    && api.read<int>(n::groupPin,b.group,-1)==b.pin) return false;
            const bool removed=api.yes(n::removeModifier,b.pin,n::clockModifier);
            if (debug && removed) api.report("TradeIn: clock off, group %08X, blip %d.",b.group,b.pin);
            return removed;
        });
        if (!markers) return;
        for (Point anchor:full) {
            if (std::any_of(attached.begin(),attached.end(),[&](const auto& b){return anchor.within(b.anchor);})) continue;
            const auto b=ShopClock::find(anchor);
            if (!b.pin || game.clockState(b.pin)!=0) continue;
            if (api.yes(n::addModifier,b.pin,n::clockModifier)) {
                attached.push_back(b);
                if (debug) api.report("TradeIn: clock on, group %08X, blip %d.",b.group,b.pin);
            }
        }
    }
    void resetVisit() {
        visit={};
        fallback.clear();
        next=0;
    }
    template<class Backend>
    void notify(Backend& game,int wait,msg::Text tr) {
        const auto time=remainingTime(wait,tr);
        const auto title=tr(msg::Paused);
        const auto body=tr.format(msg::PausedBody,{{"time",time}});
        if (!hints || !game.hint(title,body.c_str()))
            fallback.show(game,tr.format(msg::ShopOpen,{{"wait",duration(wait,tr)}}));
    }
    template<class Backend>
    void sync(const History& history,int clock,const Settings& cfg,msg::Text tr,U64 now,Backend& game,
              Entity ped,bool foreground) {
        if (now>=hideAt || !foreground) fallback.clear();
        else fallback.drawLabel();
        if (now<next && (!release || clock<release)) return;
        next=now+750;
        const auto full=history.full(clock,cfg);
        syncMap(full,game,cfg.debug);
        release=0;
        if (full.empty()) {
            visit={};
            fallback.clear();
            return;
        }
        const auto here=api.read<Point>(n::position,ped.a,ped.b,0);
        const bool repeat=std::any_of(full.begin(),full.end(),[&](Point p){return p.within(visit);});
        if (!repeat || !here.within(visit)) {
            visit={};
            fallback.clear();
        }
        for (const auto& p:full) {
            const int wait=history.at(p,clock,cfg).wait;
            const auto due=static_cast<std::int64_t>(clock)+wait;
            if (!release || due<release) release=due;
            if (!foreground || !here.within(p,18.f) || visit.within(p) || api.read(n::wanted,ped.a,ped.b)) continue;
            visit=p;
            hideAt=now+7000;
            notify(game,wait,tr);
        }
    }
};
} // namespace trade
