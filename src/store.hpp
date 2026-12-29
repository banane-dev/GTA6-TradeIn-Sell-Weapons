#pragma once
#include "showcase.hpp"

namespace trade {
// GTA's single-label version of the service list takes one UTF-8 string.
// A second column collides with long translated model names.
inline constexpr Signature storeChecks[]={
    {0x225E620,{0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x20,0x48,0x89}},
    {0x44F2E80,{0x56,0x57,0x53,0x48,0x83,0xEC,0x50,0x44,0x89,0xC6,0x48,0x89,0xD7,0x48,0x89,0xCB}}
};
struct Entry {
    std::string description;
    bool enabled{};
    bool operator==(const Entry&) const = default;
};
struct StoreText {
    static Addr provider() {return get<Addr>(image+0x74f8ae8);}
    static bool insert(Addr list,const Entry& entry) {
        bool ok=false;
        Widgets::lock();
        __try {
            if (list==provider() && plausible(list,0x2a0)) {
                using Add=void(*)(Addr,const char*,bool,bool,bool,int);
                reinterpret_cast<Add>(image+0x225e620)(list,entry.description.c_str(),true,entry.enabled,true,-1);
                ok=true;
            }
        } __finally {Widgets::unlock();}
        return ok;
    }
};
inline std::string promotion(Special deal,msg::Text tr) {
    constexpr msg::Key families[]={msg::FamilyPistols,msg::FamilyRevolvers,msg::FamilySMG,
        msg::FamilyAssault,msg::FamilyRifles,msg::FamilyShotguns,msg::FamilySniper,msg::FamilyMG,
        msg::FamilyLaunchers,msg::FamilySpecial,msg::FamilySpecial,msg::FamilyBlades,msg::FamilyClubs};
    if (!deal || deal.family==10 || deal.family>=static_cast<int>(std::size(families))) return {};
    return tr.format(msg::Promo,{{"family",tr(families[deal.family])},{"rate",std::to_string(deal.bonus)}});
}
struct Storefront {
    Special deal{};
    Addr list{};
    std::vector<Entry> rows;
    // The game queues CLEAR and INSERT for a later HUD update. During
    // that transition the last acknowledged list can still be on screen.
    std::vector<Entry> previousRows;
    U64 timeout{};
    int selected{-1};
    bool visible{},viewPinned{};
    float heading{},pitch{};
    static void lockSelection() {
        // The pad navigation block does not cover the bumpers, X or Y.
        // Suppress the dealer inputs, wheel, holster and weapon cycling
        // for this frame only, including the frame that submits the sale.
        for (U32 key:{n::contextX,0x26A18F47u,0x09A92B8Bu,0xD51B784Fu,
                      0xAC4BD4F1u,0xB238FE0Bu,0x6070D032u,0xFD0F0C2Cu,0xCC1075A7u,
                      0xD0842EDFu,0xF78D7337u,0x1F6D95E5u,0x77E56FB3u,0xE624C062u,0x91E9231Cu})
            api.read(n::blockControl,0,key,1);
    }
    void protect(bool lockView=true) {
        api.block(7);
        // ViceHook 0.3.4 blocks pad navigation, not the right stick. Include
        // mouse look and movement from the stick that also scrolls the list.
        for (U32 key:{n::lookHorizontal,n::lookVertical,0xC0651D40u,0x8ED92E16u,0x08F8BC6Du,0xA1EB1353u,
                      0x427D9AF8u,0x3D23549Au,0xEB4130DFu,0xA6B769E9u,0x27A5EBC0u,0x4D8FB4C1u,0xFDA83190u,
                      0x9959A6F0u,0x7F8D09B8u,0x620A6C5Eu,n::accept,n::cancel,0x09A92B8Bu,0xD51B784Fu,0x9D2AEA88u,0x171910DCu,0xEFEE14A4u,0x07CE1E61u})
            api.read(n::blockControl,0,key,1);
        // Restore the same two gameplay-camera axes on every running frame,
        // including frames where the window is visible behind another app.
        // No persistent camera or player-control toggle survives this list.
        if (!lockView || !api.supports(n::viewLock) || !api.yes(n::gameplayCamera)) return;
        if (!viewPinned) {
            heading=api.read<float>(n::relativeHeading);
            pitch=api.read<float>(n::relativePitch);
            viewPinned=std::isfinite(heading) && std::isfinite(pitch);
        }
        if (viewPinned) api.read(n::setViewAngles,std::bit_cast<U32>(heading),std::bit_cast<U32>(pitch));
    }
    static bool sameText(Addr field,const std::string& value) {
        char buffer[256]{};
        return value.size()<sizeof(buffer) && readBytes(get<Addr>(field),buffer,value.size()+1) &&
               !std::memcmp(buffer,value.c_str(),value.size()+1);
    }
    bool current() const {
        return list && StoreText::provider()==list && get<BYTE>(list+0x299)==1;
    }
    bool matchesRows(const std::vector<Entry>& expected) const {
        if (expected.empty() || !current()) return false;
        const auto count=get<U32>(list+0x16c);
        if (count!=expected.size()+2 && count!=expected.size()+4) return false;
        const auto first=get<Addr>(list+0x170)+48;
        for (size_t j=0;j<expected.size();++j) {
            const auto field=first+24*j;
            if (!sameText(field,expected[j].description) || (get<Addr>(field+8) && !sameText(field+8,"")) ||
                get<BYTE>(field+17)!=static_cast<BYTE>(expected[j].enabled)) return false;
        }
        return true;
    }
    bool focused() const {return matchesRows(rows);}
    bool updating(U64 now) const {
        if (previousRows.empty() || now>=timeout || !current()) return false;
        const auto count=get<U32>(list+0x16c);
        return count==0 || count==2 || matchesRows(previousRows);
    }
    bool request(const Counter& dealer) {
        if (!dealer.browse || !dealer.prompt || !api.yes(n::hasAction,dealer.browse) ||
            api.yes(n::disabledAction,dealer.browse)) return false;
        const auto provider=StoreText::provider();
        BYTE active{};
        if (!plausible(provider,0x2a0) || !readBytes(provider+0x299,&active,1) || active) return false;
        list=provider;
        protect();
        api.read(n::openList,0,0,0,0);
        return true;
    }
    void restore() {
        if (focused() || matchesRows(previousRows)) {
            api.read(n::clearList);
            api.read(n::closeList);
        }
        *this={};
    }
    int firstOffer() const {return deal ? 2 : 1;}
    int selection(const Menu& menu) const {return firstOffer()+static_cast<int>(menu.index);}
    std::vector<Entry> lines(const Menu& m,msg::Text tr,int left,int limit) const {
        std::string title=tr(msg::SellWeapons);
        std::vector<Entry> result{{title+" · "+std::to_string(left)+"/"+std::to_string(limit),false}};
        if (deal) result.push_back({promotion(deal,tr),false});
        if (m.items.empty()) result.push_back({tr(msg::NoWeapons),false});
        else for (const auto& item:m.items) {
            const auto name=Retail::name(item,tr);
            const auto line=item.paid ? tr.format(msg::PaidRow,{{"name",name}}) :
                tr.format(msg::Row,{{"name",name},{"price",dollars(item.price,tr)}});
            result.push_back({line,item.fits(m.cash)});
        }
        return result;
    }
    template<class Text=StoreText>
    bool render(Menu& menu,msg::Text tr,int left,int limit,U64 now,bool processing=false) {
        if (!list || list!=StoreText::provider()) return false;
        if (!rows.empty() && !focused()) {
            menu.canAccept=false;
            return !visible && now<timeout;
        }
        previousRows.clear();
        const auto target=processing ? std::vector<Entry>{{tr(msg::Selling),false}}
                                     : lines(menu,tr,left,limit);
        if (target!=rows) {
            api.read(n::clearList);
            for (const auto& row:target) if (!Text::insert(list,row)) return false;
            previousRows=std::move(rows);
            rows=target;visible=false;menu.canAccept=false;
            selected=-1;timeout=now+800;
            api.report("TradeIn: vendor list offers=%u, quota=%d/%d.",
                       static_cast<U32>(menu.items.size()),left,limit);
            if (!processing && deal) api.report("TradeIn: special %s.",rows[1].description.c_str());
            if (!processing && !menu.items.empty()) api.report("TradeIn: vendor row %s.",rows[firstOffer()].description.c_str());
        } else visible=true;
        if (processing || !menu.selectable()) return true;
        const int index=selection(menu);
        if (index!=selected) {
            selected=index;
            api.read(n::pickList,selected);
            menu.canAccept=false;
        }
        return true;
    }
};
} // namespace trade
