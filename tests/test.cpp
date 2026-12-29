#include "fixture.hpp"
#include "store.hpp"
#include "card.hpp"
#include "pricing.hpp"
using namespace fixture;

void history() {
    Settings options;
    CHECK(options.limit==2 && options.hours==24);
    History h;
    CHECK(h.at(street,today,options).left==2);
    h.sales={{street,today,id(1)},{street,today+30,id(2)}};
    CHECK(h.sold(id(1),today) && !h.sold(id(2),today) && h.sold(id(2),today+30));
    CHECK(h.at(street,today+30,options).left==0 && h.at(other,today+30,options).left==2);
    CHECK(h.at(street,today+86400,options).left==1);
    options.limit=3;
    h.sales.clear();
    for (int i=0;i<3;++i) h.sales.push_back({street,today+i*3600,id(500+i)});
    CHECK(h.at(street,today-1,options).left==3);
    CHECK(h.at(other,today+7200,options).left==3);
    CHECK(h.at(street,today+7200,options).wait==22*3600);
    CHECK(h.full(today+86399,options).size()==1);
    CHECK(h.at(street,today+86400,options).left==1);
    CHECK(h.at(street,today+90000,options).left==2);
    CHECK(h.at(street,today+93600,options).left==3);
    options.limit=1;
    CHECK(h.at(street,today+86400,options).wait==7200);
    CHECK(duration(1,true)=="Waffenankauf in 1 Min.");
    CHECK(duration(22*3600,true)=="Waffenankauf in 22 Std.");
    CHECK(duration(22*3600+279,true)=="Waffenankauf in 22 Std. 05 Min.");
    CHECK(duration(3599,false)=="Selling available in 1h");
    h.prune(today+4*86400);CHECK(h.sales.empty());

    Book b,c;
    b.open(id(7000),today);CHECK(b.ready);
    CHECK(b.reserve({street,today,id(200)}) && !b.ready);
    c.open(id(7000),today);
    CHECK(c.interrupted && !c.ready && c.pending.guid==id(200) && c.history.sales.empty());
    CHECK(!c.reserve({street,today,id(300)}));
    CHECK(b.commit());
    c.open(id(7000),today);
    CHECK(c.ready && !c.interrupted && c.history.sales.size()==1);
    std::ofstream corrupt(c.file,std::ios::binary|std::ios::app);
    corrupt << "damage";corrupt.close();
    c.open(id(7000),today);
    CHECK(!c.ready && c.history.sales.empty());
    c.open(id(7001),today);
    CHECK(c.ready && c.history.sales.empty());
    // Legacy files used the low pending bit for cash-first reservations.
    b.open(id(7002),today);
    b.legacy={street,today,id(800)};
    CHECK(b.write({},false));
    c.open(id(7002),today);
    CHECK(c.ready && c.legacy.guid==id(800) && !c.interrupted);
    CHECK(c.reserve({other,today,id(900)}));
    b.open(id(7002),today);
    CHECK(!b.ready && b.legacy.guid==id(800) && b.pending.guid==id(900));
    CHECK(c.cancel());
    CHECK(c.reserve({other,today,id(900)}) && c.commit());
    CHECK(c.reserve({street,today,id(800)}) && c.commit());
    b.open(id(7002),today);
    CHECK(b.ready && !b.legacy.guid && !b.interrupted && b.history.sales.size()==2);
    // A previous save can carry the exact same knife before the cash-first
    // receipt. A cancellation must remove the new reservation from disk
    // without discarding the receipt for the later save.
    b.open(id(7004),today);
    b.legacy={street,today,id(800)};
    CHECK(b.write({},false));
    c.open(id(7004),today-600);
    CHECK(!c.legacy.applies(id(800),today-600) && c.legacy.applies(id(800),today));
    CHECK(c.reserve({other,today-600,id(800)}));
    b.open(id(7004),today-600);
    CHECK(!b.ready && b.interrupted && b.pending.when==today-600 && b.legacy.when==today);
    CHECK(c.cancel());
    b.open(id(7004),today-600);
    CHECK(b.ready && b.legacy.when==today && b.history.sales.empty());
    CHECK(b.reserve({other,today-600,id(800)}) && b.commit());
    c.open(id(7004),today);
    CHECK(c.ready && c.legacy.applies(id(800),today) && c.history.sales.size()==1);
    CHECK(c.history.sales.front().when==today-600);
    b.open(id(7003),today);
    CHECK(b.reserve({street,today,id(900)}) && b.cancel());
    c.open(id(7003),today);
    CHECK(c.ready && !c.interrupted && c.history.sales.empty());
    std::puts("Ledger OK: sliding window, separate locations, reload, pending sale, damaged data.");
}

struct Trial {
    bool ready=true,allow=true,here=true,taken=false,writeOk=true,verify=true,creditOk=true,removeOk=true;
    int amount=10,added{},removed{},saved{};
    History history;
    Sale legacy{};
    int cancelled{};
    bool cancel() {++cancelled;return writeOk;}
    bool samePlayer(const Player&) const {return here;}
    Offer offered{id(100),model(Nipper),{},0,65,185};
    Addr purse=1000;
    bool stillHere(const Player&,const Counter&) const {return here;}
    Quote inspect(const Player&,Guid,const Pricing& ={}) const {return {Status::available,offered};}
    Balance balance(const Player&) const {return {purse,amount,1};}
    bool credit(const Player&,Addr,int,int) {++added;return creditOk;}
    bool reserve(Sale) {return allow;}
    bool remove(const Player&,const Offer&,Addr) {++removed;return removeOk;}
    bool releasedToLocker(const Player&,const Offer&) const {return false;}
    bool commit(bool) {++saved;return writeOk;}
    std::optional<bool> gone(const Player&,Guid,U32) const {
        if (!verify) return {};return taken;
    }
};
void payments() {
    const auto item=Trial{}.offered;
    Counter shop{counterId,dealer,street};
    for (int mode=0;mode<16;++mode) {
        Trial t;Exchange e;
        if (mode==0) t.allow=false;
        if (mode==1) t.amount=walletCap-64;
        if (mode==2) t.offered.retail=200;
        if (mode==3) t.here=false;
        if (mode==4) t.history.sales.resize(3,{street,today,id(200)});
        if (mode==5) t.removeOk=false;
        const auto start=e.start(t,t,{},shop,item,{},today,1);
        if (mode<=5) {
            CHECK(start==Outcome::refused && !t.added && t.removed==(mode==5));
            CHECK(t.cancelled==(mode==5));
            continue;
        }
        CHECK(start==Outcome::waiting && !t.added && t.removed==1);
        CHECK(e.start(t,t,{},shop,item,{},today,2)==Outcome::refused);
        CHECK(e.step(t,t,today,3)==Outcome::waiting && !t.added);
        if (mode==6 || mode==7) {
            t.verify=mode!=7;
            CHECK(e.step(t,t,today,5000)==(mode==7 ? Outcome::review : Outcome::refused));
            CHECK(!t.added && !t.saved && t.cancelled==(mode==6));
            continue;
        }
        t.taken=true;
        if (mode==8) ++t.purse;
        if (mode==9) t.here=false;
        const auto step=e.step(t,t,today,4);
        if (mode==8 || mode==9) { CHECK(step==Outcome::review && !t.added);continue; }
        CHECK(step==Outcome::waiting && !t.added);
        if (mode==10) t.creditOk=false;
        if (mode==11) t.amount=walletCap;
        const auto pay=e.step(t,t,today,5);
        if (mode==10 || mode==11) {CHECK(pay==Outcome::review && !t.saved);continue;}
        CHECK(pay==Outcome::waiting && t.added==1 && t.removed==1);
        if (mode!=12) t.amount+=65;
        if (mode==13) ++t.amount;
        if (mode==14) t.writeOk=false;
        CHECK(e.step(t,t,today,mode==12 ? 6000 : 6)==(mode==15 ? Outcome::sold : Outcome::review));
        CHECK(t.added==1 && t.removed==1 && t.saved==(mode>=14) && !e.busy());
    }
    Trial handIn;
    Trial invalid;
    Exchange sale;
    invalid.offered.retail=65;
    CHECK(sale.start(invalid,invalid,{},shop,invalid.offered,{},today,1)==Outcome::refused);
    invalid.offered=item;
    invalid.history.sales.push_back({other,today,item.guid});
    CHECK(sale.start(invalid,invalid,{},shop,item,{},today,1)==Outcome::refused);
    CHECK(!invalid.added && !invalid.removed);
    handIn.legacy={street,today,item.guid};
    Exchange previous;
    CHECK(previous.start(handIn,handIn,{},shop,item,{},today,1)==Outcome::refused);
    auto paid=item;paid.paid=true;
    CHECK(previous.start(handIn,handIn,{},shop,paid,{},today,1)==Outcome::waiting);
    handIn.taken=true;
    CHECK(previous.step(handIn,handIn,today,2)==Outcome::waiting);
    CHECK(previous.step(handIn,handIn,today,3)==Outcome::sold);
    CHECK(!handIn.added && handIn.saved==1 && handIn.removed==1);
    std::puts("Payments OK: verified removal before payout, rejected copies, manual hand-in, no repeat.");
}
void specials() {
    std::array<int,8> rates{};
    std::array<int,13> families{};
    int differences=0;
    int at=0;
    const int midnight=today-today%86400;
    for (int day=0;day<150;++day) {
        const auto time=midnight+86400*day;
        const auto deal=Special::at(street,time);
        CHECK(deal && deal==Special::at(street,time+86399));
        CHECK(deal.family!=Special::at(street,time+86400).family);
        differences+=deal!=Special::at(other,time);
        CHECK(deal.bonus>=15 && deal.bonus<=50 && deal.bonus%5==0);
        ++rates[(deal.bonus-15)/5]; ++families[deal.family];
        if (deal.family==0) at=time+86399;
        Offer knife{id(9),model(0xA17B7528),{},0,110,315};
        deal.apply(knife);
        CHECK(knife.price==(deal.family==11 ? (110*(100+deal.bonus)+250)/500*5 : 110));
        const int price=knife.price;deal.apply(knife);CHECK(price==knife.price && price%5==0);
        Special{}.apply(knife);CHECK(knife.price==110);
    }
    CHECK(at && differences>98 && std::all_of(rates.begin(),rates.end(),[](int c){return c>0;}));
    for (int k=0;k<13;++k) if (k!=10) CHECK(families[k]>=12);
    CHECK(promotion({11,30},true)=="+30 % auf Klingen");
    Counter shop{counterId,dealer,street};
    Trial t;
    t.offered.retail=550;t.offered.price=195;
    Offer offer=t.offered;
    shop.special(at).apply(offer);
    CHECK(offer.bonus>=15 && offer.price==(195*(100+offer.bonus)+250)/500*5 && shop.special(at+1).family!=0);
    Exchange sale;
    CHECK(sale.start(t,t,{},shop,offer,{},at+1,5)==Outcome::refused && !t.added);
    CHECK(sale.start(t,t,{},shop,t.offered,{},at,5)==Outcome::refused && !t.added);
    CHECK(sale.start(t,t,{},shop,offer,{},at,10)==Outcome::waiting && !t.added);
    CHECK(sale.step(t,t,at+1,20)==Outcome::waiting && t.removed==1);
    t.taken=true;
    CHECK(sale.step(t,t,at+2,30)==Outcome::waiting && sale.step(t,t,at+3,40)==Outcome::waiting && t.added==1);
    t.amount+=offer.price;
    CHECK(sale.step(t,t,at+4,50)==Outcome::sold);
    std::puts("Specials OK: 150 game days, locations, all rates, expiry before and during payout.");
}
void hook(U32 build=buildStamp,U64 missing=0) {
    setMock(dispatch,log,build,missing);
    setView(reinterpret_cast<void*>(image));
    CHECK(api.bind());
}
void plugin() {
    for (const auto& check:retailChecks) put(image+check.offset,check.bytes);
    for (int mode=0;mode<7;++mode) {
        hook(buildStamp+(mode==0),mode==1 ? n::canDrop : mode==4 ? n::setEnabled : 0);
        const auto dll=LoadLibraryW(L"TradeIn.asi");
        CHECK(dll);
        if (mode>=3) for (const auto& check:promptChecks) put(image+check.offset,check.bytes);
        if (mode==5) put(image+promptChecks[3].offset,BYTE{});
        if (mode==6) put(image+promptChecks[1].offset,BYTE{});
        world.requests=0;
        const auto wait=advanceFiber();
        if (mode<3 || mode==6) CHECK(wait==5000 && world.requests==0);
        else {
            CHECK(wait==0 && world.requests>0);
            world.inShop=true;put(world.host+0x18,BYTE{0});
            setKey('V',FALSE);CHECK(advanceFiber()==0);
            CHECK(!world.pays && !world.removals);
            setKey('V',TRUE);world.inShop=false;
        }
        CHECK(FreeLibrary(dll) && stopped());
    }
    std::puts("Actual ASI OK: registration, wrong build, missing native, missing UI, disabled wallet, unload.");
}
void promptCompatibility() {
    for (const auto& check:promptChecks) put(image+check.offset,check.bytes);
    for (const auto& check:moneyChecks) put(image+check.offset,check.bytes);
    for (const auto& check:carryChecks) put(image+check.offset,check.bytes);
    for (const auto& check:storeChecks) put(image+check.offset,check.bytes);
    for (auto id:n::prompts) {
        hook(buildStamp,id);
        Application<Sim,MockText> test;
        CHECK(test.start() && test.shopEnabled && !api.directPrompts);
    }
    hook();
    for (size_t i=0;i<std::size(promptChecks);++i) {
        const auto& check=promptChecks[i];
        put(image+check.offset,BYTE{});
        Application<Sim,MockText> test;
        const bool ok=test.start();
        if (i<2) CHECK(!ok && !test.shopEnabled);
        else CHECK(ok && test.shopEnabled && !api.directPrompts);
        put(image+check.offset,check.bytes);
    }
    hook(buildStamp,n::setEnabled);
    api.draw=nullptr;
    CHECK(!selectPrompts());
    static int created=0,deleted=0,drawn=0;
    static bool accepted=true;
    static std::string last;
    api.draw=[](const char* text,float,float,float,U32,int){last=text;++drawn;};
    api.hudCreate=[](const char*,U32 button){CHECK(button==n::contextX);++created;return accepted ? 13 : 0;};
    api.hudShown=[](int id)->BOOL{return id==13;};
    api.hudPressed=[](int id)->BOOL{return id==13;};
    api.hudDelete=[](int id){CHECK(id==13);++deleted;};
    CHECK(selectPrompts() && !api.directPrompts);
    Sim game;
    Prompt row;
    CHECK(row.show(game,"Sell",n::contextX) && row.pressed());
    CHECK(row.show(game,"Sell",n::contextX) && created==1 && !drawn);
    CHECK(row.show(game,"Wait",n::contextX,false) && !row.pressed() && deleted==1 && last=="Wait");
    CHECK(row.show(game,"Value") && !row.pressed() && created==1 && last=="Value");
    accepted=false;
    CHECK(row.show(game,"Sell",n::contextX) && !row.pressed() && !row.handle && last=="[X / V]  Sell");
    CHECK(row.show(game,"Sell",n::contextX) && drawn==4 && created==2);
    row.clear();
    CHECK(!row.pressed() && !world.pays && !world.removals && deleted==1);
    accepted=true;
    api.hudShown=[](int)->BOOL{return FALSE;};
    CHECK(row.show(game,"Open",n::contextX) && !row.pressed() && created==3);
    CHECK(row.show(game,"Open",n::contextX) && !row.handle && deleted==2 && last=="[X / V]  Open");
    CHECK(row.show(game,"Open",n::contextX) && created==3 && drawn==6);
    row.clear();
    CHECK(deleted==2 && !world.pays && !world.removals);
    hook();
    CHECK(selectPrompts() && api.directPrompts);
    std::puts("Prompt compatibility OK: nine missing natives, four signatures, host lifetime, input and fallback.");
}
void adapters() {
    alignas(16) std::array<BYTE,0x300> data{};
    const Addr inv=ptr(data.data()), item=inv+0x1a0, def=inv+0x240;
    put(inv+0x198,inv);put(item,inv);put(item+0x78,def);put(item+0x38,def);
    put(def+8,Nipper);put(item+0x20,Engine::scriptGuid(id(100)));
    U32 tx=0;
    const auto release=+[](Addr group,U32* out,Addr copy,U32 reason){
        CHECK(copy==group+0x10 && reason==0x8F86DE4Fu);
        *out=37;
    };
    CHECK(!Engine::releaseCopy(inv,item,Nipper,id(101),tx,release));
    CHECK(!Engine::releaseCopy(inv,item,Hind,id(100),tx,release));
    put(def+0x18,BYTE{1});
    CHECK(!Engine::releaseCopy(inv,item,Nipper,id(100),tx,release));
    put(def+0x18,BYTE{0});put(inv+0x198,item);
    CHECK(!Engine::releaseCopy(inv,item,Nipper,id(100),tx,release) && !tx);
    put(inv+0x198,inv);
    CHECK(Engine::releaseCopy(inv,item,Nipper,id(100),tx,release) && tx==37);
    const char original[]="Pawn & Gun", line[]="Pawn & Gun · +30 % auf Klingen";
    CHECK(ShopLabels::mayReplace({nullptr,77},77,original,line));
    CHECK(!ShopLabels::mayReplace({nullptr,76},77,original,line));
    CHECK(!ShopLabels::mayReplace({line,0},77,original,line));
    CHECK(ShopLabels::mayReplace({line,0},77,original,nullptr));
    CHECK(ShopLabels::mayReplace({"Pawn & Gun · Klingen +20%",0},77,original,line));
    CHECK(!ShopLabels::mayReplace({"Pawn & Gun · Test +45",0},77,original,line));
    CHECK(!ShopLabels::mayReplace({"Home · +30 % auf Klingen",0},77,original,line));
    CHECK(ShopLabels::mayReplace({"Pawn & Gun \xc2\xb7 +7 % auf Klingen",0},77,original,line));
    CHECK(ShopLabels::mayReplace({"Pawn & Gun \xc2\xb7 +123% on Blades",0},77,original,line));
    CHECK(!ShopLabels::mayReplace({"Pawn & Gun \xc2\xb7 +201% on Blades",0},77,original,line));
    CHECK(!ShopLabels::mayReplace({"Pawn & Gun \xc2\xb7 +",0},77,original,line));
    CHECK(ShopLabels::dedicated(0x5869864A) && !ShopLabels::dedicated(0));
    CHECK(ShopLabels::shopName(0,0x5869864A,true)=="Ammu-Nation");
    CHECK(ShopLabels::shopName(0,0x51029D88,true)=="Pawn & Gun");
    CHECK(ShopLabels::shopName(0,0xAE8A0040,true).empty());
    put(inv,77u);put(inv+0x10,item);put(item+0x10,def);put(def+0x34,3u);put(inv+0x18,1u);
    CHECK(ShopLabels::shopKey(inv)==77);
    put(inv+0x18,5u);CHECK(!ShopLabels::shopKey(inv));
    std::puts("Adapters OK: exact carried copy, owner, protection, shop pins and unrelated labels.");
}
void inventory() {
    CHECK(Engine::scriptGuid(Guid{{2,1,4,3}})==Guid{{1,2,3,4}});
    const auto p=identify(hero);
    CHECK(p && p->root==id(1) && p->inventory==7);
    CHECK(Game::inspect(*p,id(500)).status==Status::special);
    CHECK(Game::inspect(*p,id(600)).status==Status::owned);
    world.owned=100;
    CHECK(Game::inspect(*p,id(100)) && !Game::inspect(*p,id(100)).offer.pickup && !Game::inspect(*p,id(600)));
    CHECK(Game::inspect(*p,id(200)).offer.pickup);
    world.inventory[2].children=0;
    CHECK(!Game::inspect(*p,id(100)));
    world.owned=600;
    CHECK(Game::inspect(*p,id(100)) && Game::inspect(*p,id(100)).offer.pickup);
    auto otherView=world.inventory[2];
    world.inventory[2].children=1;
    CHECK(!assess(*p,otherView));
    world.inventory[2].slot=0x2AE8F328;
    CHECK(Game::inspect(*p,id(100)) && Game::list(*p).size()==4);
    world.inventory[2].slot=0xB0D77466;
    CHECK(Game::inspect(*p,id(100)) && Game::list(*p).size()==4);
    world.inventory[2].slot=0x1D2757A5;
    CHECK(Game::inspect(*p,id(100)) && Game::list(*p).size()==4);
    world.inventory[2].slot=0xDEADBEEF;
    CHECK(!Game::inspect(*p,id(100)) && Game::list(*p).size()==3);
    world.inventory[2].slot=weaponSlot;world.owned=600;
    CHECK(Game::inspect(*p,id(200)).offer.extras==1);
    bodyCheck=[](const Player&,U32,Guid g){return g!=id(200);};
    CHECK(!Game::inspect(*p,id(200)) && Game::list(*p).size()==3);
    bodyCheck=[](const Player&,U32,Guid){return true;};
    CHECK(Game::list(*p).size()==4);
    world.denied=true;CHECK(Game::list(*p).empty());world.denied=false;
    world.malformed=true;CHECK(Game::list(*p).empty());world.malformed=false;
    world.tag=model(Nipper)->base;
    CHECK(Game::inspect(*p,id(100)).status==Status::special);world.tag=0;
    const auto hash=world.inventory[3].hash;
    world.inventory[3].hash=0x78966fff;CHECK(!Game::inspect(*p,id(100)));
    world.inventory[3].hash=hash;
    world.inventory[2].count=2;CHECK(!Game::inspect(*p,id(100)));world.inventory[2].count=1;
    world.who=n::lucia;world.inventory[0].slot=0xDEA71BFA;
    CHECK(identify(hero)->who==n::lucia);
    world.byIndex=n::jason;CHECK(!identify(hero));world.byIndex=0;
    world.who=n::jason;world.inventory[0].slot=0xD07C7F8D;
    CHECK(Game::gone(*p,id(147),K17)==false);
    bodyCheck=[](const Player&,U32,Guid g){return world.exists(g);};
    world.failParent=true;CHECK(!Game::gone(*p,id(147),K17).has_value());world.failParent=false;
    CHECK(Game::gone(*p,id(147),K17)==true);
    std::puts("Inventory OK: both leads, ordinary vs named on same model, owned, tagged, protected, incomplete.");
}
void wheelConfigurations() {
    const auto p=identify(hero);
    CHECK(p);
    const auto saved=world.inventory;
    const auto owner=world.owned;
    const auto previous=bodyCheck;
    world.owned=701;
    for (const auto& m:models) {
        world.inventory.resize(2);
        world.inventory[1].children=1;
        if (m.base) world.add(701,m.hash);
        else world.inventory.push_back(item(701,m.hash,id(3),weaponSlot));
        const auto carried=Game::wheelQuote(*p,{id(701),m.hash,false});
        const auto trunk=Game::wheelQuote(*p,{id(701),m.hash,true});
        CHECK(carried && trunk && carried.offer==trunk.offer && carried.offer.validPrice());
        CHECK(Game::inspect(*p,id(701)).offer==carried.offer);
        if (!m.base) continue;
        ++world.inventory[2].children;
        world.inventory.push_back(item(703,variants[2].hash,id(701),m.slot));
        CHECK(!Game::wheelQuote(*p,{id(701),m.hash,false}));
        CHECK(!Game::wheelQuote(*p,{id(701),m.hash,true}));
        CHECK(!Game::inspect(*p,id(701)));
    }
    // Same arrangement seen in the blue W-10: both unselected presets
    // share the weapon's ID. Neither can contribute to the standard price.
    constexpr U32 w10=0x241C85A2;
    world.inventory.resize(2);
    world.add(701,w10);
    world.inventory[2].children=3;world.inventory[3].children=7;
    const Upgrade factory[]={{0x6BA562D4,0x06CACFFE},{0x6A73547B,0x12706346},{0x453E6ECD,0x136B939B},
        {0xF3BE9DAB,0x1878BE48},{0xBDD96FBD,0x9B4BD939},{0x867CCE97,0xCD059395},{0x9BAE6E9D,0xF03F917D}};
    U32 i=710;
    for (auto part:factory) world.inventory.push_back(item(++i,part.hash,id(702),part.slot));
    for (U32 variant:{0x9B775A81u,0x71500633u}) {
        world.inventory.push_back(item(++i,variant,id(701),0xFE5D2084));
        world.inventory.back().fitted=0;
    }
    const Focus normal{id(701),w10,false},vehicle{id(701),w10,true};
    auto active=Game::wheelQuote(*p,normal);
    CHECK(active && active.offer.price==290 && !active.offer.pickup);
    CHECK(Game::wheelQuote(*p,vehicle).offer==active.offer);
    CHECK(Game::inspect(*p,id(701)).offer==active.offer);
    auto options=Game::list(*p);
    CHECK(options.size()==1 && options.front()==active.offer && options.front().parts.size()==10);
    struct Seller:Sim {bool stillHere(const Player&,const Counter&) const {return true;}} game;
    Counter shop{counterId,dealer,street};
    Book book;book.open(id(7019),today);
    Exchange sale;
    auto agreed=options.front();
    shop.special(today).apply(agreed);
    bodyCheck=[](const Player&,U32,Guid){return false;};
    CHECK(!Game::wheelQuote(*p,normal) && Game::wheelQuote(*p,vehicle).offer==active.offer);
    CHECK(Game::list(*p).empty());
    bodyCheck=previous;
    world.denied=true;
    CHECK(!Game::inspect(*p,id(701)));
    world.denied=false;
    world.inventory.back().fitted=1;
    CHECK(!Game::wheelQuote(*p,normal) && !Game::wheelQuote(*p,vehicle));
    CHECK(Game::list(*p).empty() && sale.start(game,book,*p,shop,agreed,{},today,1)==Outcome::refused);
    Settings cfg;
    cfg.pricing.sellLegendary=true;
    CHECK(Game::list(*p,false,cfg.pricing).empty()); // two active presets
    world.inventory[3].fitted=0;
    CHECK(!Game::wheelQuote(*p,normal) && !Game::wheelQuote(*p,vehicle));
    const auto rare=Game::wheelQuote(*p,normal,cfg.pricing);
    CHECK(rare && rare.offer.price==870 && rare.offer.legendary==world.inventory.back().hash);
    CHECK(Game::wheelQuote(*p,vehicle,cfg.pricing).offer==rare.offer);
    CHECK(Game::list(*p,false,cfg.pricing).front()==rare.offer);
    auto finalPrice=rare.offer;
    shop.special(today,cfg.pricing).apply(finalPrice,cfg.pricing);
    CHECK(sale.start(game,book,*p,shop,finalPrice,{},today,2)==Outcome::refused);
    world.amount=walletCap-finalPrice.price+1;
    CHECK(sale.start(game,book,*p,shop,finalPrice,cfg,today,2)==Outcome::refused && !world.removals);
    world.amount=200;
    CHECK(!Game::inspect(*p,id(701)));
    world.inventory.back().fitted=0;
    CHECK(!Game::wheelQuote(*p,normal) && !Game::wheelQuote(*p,vehicle));
    CHECK(!Game::inspect(*p,id(701)));
    world.inventory[3].fitted=1;
    std::swap(world.inventory[3],world.inventory.back());
    CHECK(Game::wheelQuote(*p,vehicle).offer==active.offer);
    const auto preset=world.inventory[3];
    world.inventory[3].slot=123;
    CHECK(!Game::wheelQuote(*p,vehicle) && !Game::inspect(*p,id(701)));
    world.inventory[3]=preset;
    world.inventory[3].hash=variants[0].weapon==w10 ? variants[10].hash : variants[0].hash;
    CHECK(!Game::inspect(*p,id(701)));
    world.inventory[3]=preset;
    world.inventory[3].children=1;
    CHECK(!Game::inspect(*p,id(701)));
    world.inventory[3]=preset;
    world.inventory[3].hash=0x7334A196; // Another valid W-10 preset since selection.
    CHECK(Game::inspect(*p,id(701)).offer.price==290);
    CHECK(sale.start(game,book,*p,shop,agreed,{},today,2)==Outcome::refused);
    world.inventory[3]=preset;
    CHECK(!world.removals && !world.pays && world.amount==200);
    CHECK(sale.start(game,book,*p,shop,agreed,{},today,3)==Outcome::waiting);
    CHECK(world.removals==1 && world.lastRemoved==id(701) && Game::list(*p).empty());
    CHECK(sale.step(game,book,today,4)==Outcome::waiting && !world.pays);
    CHECK(sale.step(game,book,today,5)==Outcome::waiting && world.pays==1);
    CHECK(sale.step(game,book,today,6)==Outcome::sold && world.amount==200+agreed.price);
    CHECK(sale.start(game,book,*p,shop,agreed,{},today,7)==Outcome::refused);
    CHECK(world.removals==1 && world.pays==1);
    world.removals=world.pays=0;world.amount=200;world.lastRemoved={};
    world.inventory=saved;world.owned=owner;
    std::puts("Wheels and dealer OK: 90 weapons, W-10 with two presets sold once, gold and changed presets blocked.");
}
// Exercise the selection, actual formatted HUD line and dealer row with
// a separate INI. No weapon, setting or cash in the running game is touched.
void legendaryDisplay(const std::wstring& dir) {
    constexpr U32 es9=0x362C337E,kalinga=0x29EB8AE0;
    const auto file=dir+L"\\legendary-wheel.ini";
    auto setting=[&](const wchar_t* key,const wchar_t* value){
        CHECK(WritePrivateProfileStringW(L"TradeIn",key,value,file.c_str()));
    };
    const auto saved=world.inventory;
    const auto owner=world.owned;
    const auto previous=bodyCheck;
    const auto open=get<BYTE>(world.host+0x18);
    world.inventory.resize(2);world.inventory[1].children=3;
    // Quarter Mile ES9 shares its ID with a normal base and another preset.
    world.add(701,es9);
    world.inventory[2].children=3;world.inventory[3].fitted=0;
    world.inventory.push_back(item(703,0x599A84FE,id(701),model(es9)->slot));
    world.inventory.back().fitted=0;
    world.inventory.push_back(item(704,0xF823D5F4,id(701),model(es9)->slot));
    // Gil's Kalinga has the preset as its only base.
    world.add(710,kalinga);world.inventory.back().hash=0x64572C77;
    world.add(720,0xA17B7528);
    Application<Sim,MockText> ui;
    ui.owner=identify(hero);CHECK(ui.owner);
    ui.tr=true;
    put(world.host+0x18,BYTE{1});
    U64 now=1000;
    int clock=today;
    auto select=[&](bool trunk,U32 index,U32 hash) {
        world.owned=index;
        put(world.host+0x1c,trunk ? 5u : 4u);
        world.select(1,index,hash);
        world.wheelModel=trunk ? Nipper : hash;
        bodyCheck=[](const Player&,U32,Guid g){return g==id(world.owned);};
        ui.updateWheel(Heap::current(),clock,now+=250);
        CHECK(ui.focus.guid==id(index) && ui.focus.loadout==trunk);
    };
    ui.cfg=readSettings(file.c_str());
    select(false,701,es9);CHECK(!ui.price && !world.shows("Verkaufswert"));
    select(true,710,kalinga);CHECK(!ui.price && !world.shows("Verkaufswert"));
    setting(L"SellLegendaryWeapons",L"1");
    setting(L"BonusMinPercent",L"30");setting(L"BonusMaxPercent",L"30");
    ui.cfg=readSettings(file.c_str());
    auto check=[&](U32 index,U32 hash,const char* name,const char* expected) {
        const std::string line=std::string("Verkaufswert: ")+expected;
        select(false,index,hash);
        CHECK(ui.price && ui.price.offer.legendary && world.shows(line));
        const auto carried=ui.price.offer;
        CHECK(Retail::name(carried,true)==name);
        const auto deal=Special::at(ui.lastBranch,clock,ui.cfg.pricing);
        auto offers=Game::list(*ui.owner,false,ui.cfg.pricing);
        CHECK(offers.size()==1);
        deal.apply(offers.front(),ui.cfg.pricing);
        CHECK(offers.front()==carried && dollars(carried.price,true)==expected);
        Storefront store;store.deal=deal;
        Menu menu;menu.replace(offers,0);
        const auto rows=store.lines(menu,true,2,2);
        CHECK(rows.back().description==std::string(name)+" verkaufen - "+expected);
        select(true,index,hash);
        CHECK(ui.price && ui.price.offer==carried && world.shows(line));
        CHECK(wheelValue(carried,true)==line+(deal ? " \xc2\xb7 +30 %" : ""));
        std::printf("Legendary display OK: %s %s (wheel, vehicle and shop).\n",name,expected);
    };
    check(701,es9,"Quarter Mile ES9","$735");
    check(710,kalinga,"Gil's Kalinga .50","$3.255");
    ui.lastBranch=ui.lastShop=world.pos;
    for (int j=0;j<12 && Special::at(world.pos,clock,ui.cfg.pricing).family!=0;++j) clock+=86400;
    check(701,es9,"Quarter Mile ES9","$955");
    check(710,kalinga,"Gil's Kalinga .50","$4.230");
    setting(L"LegendaryMultiplier",L"2.5");ui.cfg=readSettings(file.c_str());
    check(701,es9,"Quarter Mile ES9","$800");
    // 40% of $700 x 2.5 caps the price at $700 even with the bonus.
    setting(L"MaxPercent",L"40");ui.cfg=readSettings(file.c_str());
    check(701,es9,"Quarter Mile ES9","$700");
    select(true,720,0xA17B7528);
    CHECK(world.shows("Verkaufswert: $110") && !world.shows("$700") && !ui.price.offer.legendary);
    CHECK(!world.removals && !world.pays && world.amount==200);
    ui.value.clear();world.wheelModel=0;
    world.inventory=saved;world.owned=owner;bodyCheck=previous;
    put(world.host+0x1c,4u);put(world.host+0x18,open);world.select(1,100,Nipper);
}
void legendarySale() {
    struct Seller:Sim {bool stillHere(const Player&,const Counter&) const {return true;}} game;
    const auto p=identify(hero);
    CHECK(p && !world.removals && !world.pays && world.amount==200);
    const auto saved=world.inventory;
    const auto owner=world.owned;
    world.inventory.resize(2);world.inventory[1].children=1;world.owned=701;
    world.add(701,0x241C85A2);world.inventory[3].hash=0x71500633;
    Settings cfg;
    auto& rules=cfg.pricing;
    rules.sellLegendary=true;rules.bonusMin=rules.bonusMax=30;
    Counter shop{counterId,dealer,street};
    int clock=today;
    auto q=game.inspect(*p,id(701),rules);
    CHECK(q && q.offer.legendary && q.offer.price==870);
    for (int j=0;j<12 && shop.special(clock,rules).family!=q.offer.item->family;++j) clock+=86400;
    shop.special(clock,rules).apply(q.offer,rules);
    CHECK(q.offer.price==1130 && q.offer.bonus==30);
    Book book;book.open(id(7020),clock);
    Exchange sale;
    world.amount=walletCap-q.offer.price+1;
    CHECK(sale.start(game,book,*p,shop,q.offer,cfg,clock,1)==Outcome::refused);
    CHECK(!world.removals && !world.pays && book.ready && world.exists(id(701)));
    --world.amount;
    CHECK(sale.start(game,book,*p,shop,q.offer,cfg,clock,2)==Outcome::waiting);
    CHECK(sale.step(game,book,clock,3)==Outcome::waiting && !world.pays);
    CHECK(sale.step(game,book,clock,4)==Outcome::waiting && world.pays==1);
    CHECK(sale.step(game,book,clock,5)==Outcome::sold && world.amount==walletCap);
    CHECK(world.removals==1 && !world.exists(id(701)));
    world.inventory=saved;world.owned=owner;
    world.removals=world.pays=0;world.amount=200;world.lastRemoved={};
}
void retainedSale() {
    struct Seller:Sim {bool stillHere(const Player&,const Counter&) const {return true;}} game;
    const auto p=identify(hero);
    CHECK(p && !world.removals && !world.pays && world.amount==200);
    const auto saved=world.inventory;
    const auto owner=world.owned;
    const auto previous=bodyCheck;
    world.inventory.resize(2);world.inventory[1].children=1;
    world.owned=701;world.add(701,0xA17B7528);
    world.keepWeapon=true;
    Counter shop{counterId,dealer,street};
    Book book;book.open(id(7021),today);
    Exchange sale;
    auto offer=game.inspect(*p,id(701)).offer;
    shop.special(today).apply(offer);
    CHECK(sale.start(game,book,*p,shop,offer,{},today,1)==Outcome::waiting);
    game.tracking=true;game.transaction=0x000F0000;
    world.transactionStatus=1;game.observeRemoval(*p);
    world.transactionStatus=5;game.observeRemoval(*p);
    world.noCarry=true;
    bodyCheck=[](const Player&,U32,Guid){return false;};
    CHECK(sale.step(game,book,today,301)==Outcome::waiting && !world.pays);
    world.transactionStatus=0;game.observeRemoval(*p);
    game.requestSeen=false;CHECK(!game.releasedToLocker(*p,offer));game.requestSeen=true;
    world.noCarry=false;CHECK(!game.releasedToLocker(*p,offer));world.noCarry=true;
    bodyCheck=[](const Player&,U32,Guid){return true;};CHECK(!game.releasedToLocker(*p,offer));
    bodyCheck=[](const Player&,U32,Guid){return false;};
    CHECK(game.releasedToLocker(*p,offer));
    auto& baseRecord=world.inventory.back();
    baseRecord.fitted=0;
    CHECK(game.releasedToLocker(*p,offer));
    const auto partId=baseRecord.guid;
    baseRecord.guid=id(1820);CHECK(!game.releasedToLocker(*p,offer));
    baseRecord.guid=partId;
    CHECK(sale.step(game,book,today,320)==Outcome::waiting && !world.pays);
    CHECK(sale.step(game,book,today,360)==Outcome::waiting && world.pays==1);
    CHECK(sale.step(game,book,today,380)==Outcome::sold && world.amount==200+offer.price);
    Book reload;reload.open(id(7021),today+4*86400);
    CHECK(reload.history.sold(id(701),today+4*86400) && reload.history.at(street,today+4*86400,{}).left==2);
    world.keepWeapon=world.noCarry=false;bodyCheck=previous;
    CHECK(sale.start(game,reload,*p,shop,offer,{},today+4*86400,500)==Outcome::refused);
    CHECK(world.pays==1 && world.removals==1);
    world.inventory=saved;world.owned=owner;
    world.removals=world.pays=0;world.amount=200;world.lastRemoved={};
}
void pickupSale() {
    struct Seller:Sim {bool stillHere(const Player&,const Counter&) const {return true;}} game;
    const auto p=identify(hero);
    CHECK(p && world.pays==0 && world.removals==0 && world.amount==200);
    Counter shop{counterId,dealer,street};
    Book book;book.open(id(7005),today);
    Exchange sale;
    // Test a temporary pickup with no component tree in the fourth slot.
    const auto shocker=item(900,0xF591E1D5,id(3),0x2AE8F328);
    ++world.inventory[1].children;
    world.inventory.push_back(shocker);
    const auto found=game.inspect(*p,shocker.guid);
    CHECK(found && found.offer.pickup && found.offer.price==210);
    CHECK(game.list(*p).back()==found.offer);
    CHECK(game.wheelQuote(*p,{shocker.guid,shocker.hash,true}).offer==found.offer);
    auto offer=found.offer;
    shop.special(today).apply(offer);
    auto tampered=offer;
    tampered.price=offer.retail-1;
    CHECK(sale.start(game,book,*p,shop,tampered,{},today,1)==Outcome::refused);
    world.owned=900;
    CHECK(sale.start(game,book,*p,shop,offer,{},today,1)==Outcome::refused);
    world.owned=600;
    world.tag=shocker.hash;
    CHECK(sale.start(game,book,*p,shop,offer,{},today,2)==Outcome::refused);
    world.tag=0;
    CHECK(!world.removals && !world.pays && world.exists(shocker.guid));
    CHECK(sale.start(game,book,*p,shop,offer,{},today,3)==Outcome::waiting);
    CHECK(!world.exists(shocker.guid) && world.removals==1 && !world.pays);
    CHECK(sale.step(game,book,today,4)==Outcome::waiting && !world.pays);
    CHECK(sale.step(game,book,today,5)==Outcome::waiting && world.pays==1);
    CHECK(sale.step(game,book,today,6)==Outcome::sold && world.amount==200+offer.price);
    ++world.inventory[1].children;
    world.inventory.push_back(shocker);
    Book reloaded;reloaded.open(id(7005),today);
    CHECK(sale.start(game,reloaded,*p,shop,offer,{},today,7)==Outcome::refused);
    CHECK(world.removals==1 && world.pays==1 && world.exists(id(500)));
    world.fill();world.removals=world.pays=0;world.amount=200;world.lastRemoved={};
    std::puts("Pickup OK: unowned Coil Shocker, revised ownership, variant check, one payout and ledger reload.");
}
void clocks() {
    // Test the production style reader with an in-memory blip fixture.
    const auto object=world.heap+0x180000;
    const U32 styles[]={0x111,0x222,0x282F621F};
    put(object+0x140,80);
    put(object+0x48,ptr(styles));
    put(object+0x44,2u);
    CHECK(Widgets::readClock(object,80)==0 && Widgets::readClock(object,81)<0);
    put(object+0x44,3u);
    CHECK(Widgets::readClock(object,80)==1);
    put(object+0x44,65u);
    CHECK(Widgets::readClock(object,80)<0);
    put(object+0x44,3u);
    put(object+0x48,Addr{});
    CHECK(Widgets::readClock(object,80)<0);

    Sim game;
    Cooldown c;
    c.markers=true;
    auto apply=[&](){c.syncMap({street},game,false);};
    auto expire=[&](){c.syncMap({},game,false);};
    world.clockOn=true;apply();expire();
    CHECK(c.attached.empty() && world.clockOn && !world.added && !world.removed);
    world.clockOn=false;
    world.unavailable=true;apply();world.unavailable=false;
    world.pin=0;apply();world.pin=80;
    world.category=0x3DA6786C;apply();world.category=0x5869864A;
    world.marker=other;apply();world.marker=street;
    world.replaced=true;apply();world.replaced=false;
    for (U32 f:{0u,5u,4097u,8193u,131073u}) {world.flags=f;apply();}
    CHECK(c.attached.empty() && !world.added && !world.removed);
    world.flags=1;world.strip=true;
    apply();apply();CHECK(world.added==1 && c.attached.size()==1);
    // Restream, then rebuild the style list while reusing the blip.
    world.pin=90;world.clockOn=false;apply();
    CHECK(world.added==2 && !world.removed && c.attached[0].pin==90);
    world.clockOn=false;apply();CHECK(world.added==3 && c.attached.size()==1);
    world.replaced=true;expire();
    CHECK(c.attached.empty() && !world.removed); // recycled by another group
    world.replaced=false;world.clockOn=false;world.strip=false;
    world.category=0xAE8A0040;apply();
    CHECK(world.added==4 && c.attached.size()==1);
    world.flags=8193;expire();
    CHECK(world.clockOn && !world.removed);
    world.flags=1;world.rejectRemoval=true;expire();
    CHECK(world.clockOn && !world.removed);
    world.rejectRemoval=false;expire();expire();
    CHECK(!world.clockOn && world.removed==1 && c.attached.empty());
    world.pin=80;world.category=0x5869864A;
    world.added=world.removed=0;

    // No map calls required for a native HUD hint. The proximity latch
    // prevents repeats while crossing the 18 m threshold or reopening menus.
    Settings cfg;
    cfg.hours=2;cfg.limit=1;cfg.markers=false;
    History history;
    history.sales.push_back({street,today,id(710)});
    c.markers=false;c.hints=true;
    auto tick=[&](U64 now,int age=0) {c.sync(history,today+age,cfg,false,now,game,hero,true);};
    world.pos=other;tick(1000);
    CHECK(!world.notices && !world.added);
    world.pos=street;world.pos.x+=17.f;tick(2000,65);
    CHECK(world.notices==1 && !world.added && world.hintBody.find("1h 59m")!=std::string::npos);
    world.pos.x+=5.f;tick(3000);world.pos=street;tick(4000);
    CHECK(world.notices==1);
    world.pos=other;tick(5000);world.pos=street;world.rejectHint=true;tick(6000);
    CHECK(world.notices==2 && world.shows("Selling available in 2h") && !world.added);
    tick(13000);CHECK(world.quiet() && world.notices==2);
    tick(14000,7200);CHECK(!c.visit.valid() && !c.release);
    world.notices=0;world.rejectHint=false;
    std::puts("Clock and HUD OK: existing styles, nearby shops, respawn, reuse, closure, retry, proximity and prompt fallback.");
}
void flow(bool fallback) {
    hook(buildStamp,fallback ? n::setEnabled : 0);
    if (fallback) api.draw=[](const char* text,float,float,float,U32,int){world.overlay.emplace_back(text);};
    for (const auto& check:retailChecks) put(image+check.offset,check.bytes);
    for (const auto& check:moneyChecks) put(image+check.offset,check.bytes);
    for (const auto& check:carryChecks) put(image+check.offset,check.bytes);
    for (const auto& check:pinChecks) put(image+check.offset,check.bytes);
    for (const auto& check:appendChecks) put(image+check.offset,check.bytes);
    for (const auto& check:removeChecks) put(image+check.offset,check.bytes);
    for (const auto& check:hintChecks) put(image+check.offset,check.bytes);
    for (const auto& check:actionChecks) put(image+check.offset,check.bytes);
    for (const auto& check:promptChecks) put(image+check.offset,check.bytes);
    for (const auto& check:storeChecks) put(image+check.offset,check.bytes);
    Application<Sim,MockText> ui;
    CHECK(ui.start() && ui.shopEnabled && ui.targeted && ui.inlineAction && ui.cooldown.markers && ui.cooldown.hints);
    CHECK(api.directPrompts!=fallback);
    CHECK(ui.cfg.limit==2);
    ui.cfg.limit=3; // Exercise a custom limit as well as the two-sale default.
    U64 now=1000;
    auto frame=[&](int dt=20) {world.overlay.clear();now+=dt;ui.tick(now);};
    auto key=[&](DWORD code,bool held) {keyboard(code,1,0,0,0,0,!held);frame();};
    auto pad=[&](WORD mask) {setPad(mask);frame();};
    auto hold=[&]() {for (int i=0;i<7;++i) frame(100);};
    auto settle=[&]() {frame();frame();frame();frame();};
    put(world.host+0x18,BYTE{1});world.select(1,100,Nipper);frame();
    CHECK(world.shows("Verkaufswert: $195") && !ui.value.action && !blocked());
    // At a vehicle, RT changes the GUID inside the same slot. The player
    // label may still point to a different weapon that is currently worn.
    put(world.host+0x1c,5u);world.wheelModel=Nipper;
    bodyCheck=[](const Player&,U32,Guid g){return g==id(100);};
    world.select(1,200,K17);frame();
    CHECK(ui.focus.loadout && ui.focus.guid==id(200) && world.shows("Verkaufswert: $370"));
    CHECK(!Game::inspect(*ui.owner,id(200)) && Game::list(*ui.owner).size()==1);
    CHECK(!Game::wheelQuote(*ui.owner,{id(100),K17,true}));
    world.select(1,500,K17);frame();
    CHECK(ui.focus.guid==id(500) && world.quiet() && !ui.price);
    world.select(1,600,Hind);frame();CHECK(world.quiet() && !ui.price);
    world.select(1,100,Nipper);frame();CHECK(world.shows("Verkaufswert: $195"));
    world.select(1,200,K17);frame();CHECK(world.shows("Verkaufswert: $370"));
    put(world.host+0x1c,4u);world.wheelModel=0;frame();
    CHECK(!ui.focus.loadout && !ui.price && !world.shows("$370"));
    world.select(1,100,Nipper);bodyCheck=[](const Player&,U32,Guid){return true;};frame();
    CHECK(!world.removals && !world.pays && world.shows("Verkaufswert: $195"));
    std::puts("Loadout OK: stored, carried, protected, same-tile cycling, read-only quotes.");
    world.wheelModel=K17;world.wheelSlot=0xCFC61056;frame();
    CHECK(!ui.focus.guid && world.quiet()); // ambiguous carrying result
    bodyCheck=[](const Player&,U32,Guid g){return g!=id(500);};frame();
    CHECK(ui.focus.guid==id(200) && world.shows("Verkaufswert: $370"));
    world.wheelModel=0x5595784F;frame();CHECK(world.quiet());
    bodyCheck=[](const Player&,U32,Guid g){return world.exists(g);};
    world.wheelModel=world.wheelSlot=0;
    world.select(2,200,K17);frame();
    CHECK(ui.price.offer.pickup && ui.price.offer.price==370 && world.shows("$370"));
    world.select(3,600,Hind);frame();CHECK(world.shows("Nicht ablegbar") && !world.shows("$595"));
    world.select(3,500,K17);frame();CHECK(world.shows("Einzelstück"));
    // On the regular purchased K17 fit an Abstract Paint Job on top of
    // the heavy barrel. Keep a second, gold K17 in the locker throughout.
    world.owned=200;
    ++world.inventory[5].children;
    world.inventory.push_back(item(203,0x3176642C,id(201),0x06FF21B4));
    world.select(2,200,K17);frame();
    const auto fitted=ui.price.offer;
    const int shown=fitted.price;
    CHECK(!fitted.pickup && fitted.hardware==235 && fitted.paint==500);
    CHECK(shown==395 && world.shows("$395"));
    CHECK(Game::wheelQuote(*ui.owner,{id(200),K17,true}).offer==fitted);
    world.inventory.back().fitted=0;frame(210);
    CHECK(ui.price.offer.price==370 && world.shows("$370"));
    world.inventory.back().fitted=1;frame(210);
    CHECK(ui.price.offer==fitted && world.shows("$395"));
    put(world.ui+0x104,1u);frame();CHECK(world.quiet());
    put(world.ui+0x104,0u);put(world.host+0x19,BYTE{1});frame();CHECK(world.quiet());
    put(world.host+0x19,BYTE{0});put(world.host+0x18,BYTE{0});
    frame();pad(0x4000);pad(0);CHECK(world.quiet() && !ui.menu.open);
    world.focusing=true;world.away=true;frame(200);CHECK(world.quiet());
    world.away=false;put(world.merchant+0x68,Entity{});frame(200);CHECK(world.quiet());
    put(world.merchant+0x68,dealer);put(world.config+0x1c,123u);frame(200);CHECK(world.quiet());
    put(world.config+0x1c,0x8CC272BAu);world.mission=true;frame(200);CHECK(world.quiet());
    world.mission=false;world.buyDisabled=true;frame(200);CHECK(world.quiet());
    world.buyDisabled=false;put(world.purchaseRow+0x10,0x551C3AAFu);frame(200);CHECK(world.quiet());
    put(world.purchaseRow+0x10,0x04F9AB6Cu);
    world.unavailableSlot=true;frame(200);pad(0x4000);pad(0);
    CHECK(!ui.menu.open && !world.attached && world.shows("[V]"));
    world.unavailableSlot=false;frame(200);CHECK(world.shows("Waffen verkaufen"));
    CHECK(world.actionTitle=="Waffen verkaufen" && !ui.entry.handle && world.extra && !world.inShop);
    pad(64);pad(0);pad(0x8000);pad(0);pad(0x1000);pad(0);
    CHECK(!ui.menu.open && !world.pays && world.attached==1);
    world.inShop=true;frame();pad(0x4000);pad(0);CHECK(!ui.menu.open && world.quiet());
    world.inShop=false;frame();CHECK(world.shows("Waffen verkaufen"));
    world.focusing=false;frame();CHECK(world.quiet() && world.attached==world.detached);
    world.focusing=true;frame();
    world.location=0x8CC272BAu;
    put(world.store+0x40,world.location);
    auto depart=[&](){world.inShop=false;pad(0);settle();};
    auto enter=[&](){
        pad(0x4000);pad(0);frame();
        CHECK(ui.store.visible && ui.store.focused() && ui.menu.open && blocked()==7);
        CHECK(!world.inShop);
        frame(200);frame();
    };
    // Visit this branch during a pistol special. The price must match the
    // wheel, and crossing the deadline while holding A must not sell.
    int deadline=0;
    for (int h=0;h<24*150 && !deadline;++h) {
        const int time=today-today%3600+h*3600+3599;
        if (Special::at(street,time).family==0 && Special::at(street,time+1).family!=0) deadline=time;
    }
    CHECK(deadline);
    world.clock=deadline;
    world.focusing=false;
    put(world.host+0x18,BYTE{1});world.select(1,100,Nipper);frame();
    const auto special=ui.price.offer;
    CHECK(special.price>195 && world.shows("+") && world.shows(dollars(special.price,true)));
    put(world.host+0x18,BYTE{});world.focusing=true;frame();
    CHECK(world.shows("Pistolen") && !ui.value.handle);
    enter();
    CHECK(ui.menu.items[0]==special && ui.store.rows[1].description.starts_with("+") && !ui.store.rows[1].enabled && ui.store.selected==2);
    ++world.clock;pad(0x1000);hold();
    CHECK(!world.pays && ui.menu.items[0].price==195 && ui.store.rows.size()==6 && !ui.menu.canAccept);
    pad(0);pad(0x2000);depart();
    world.clock=today;frame();frame();
    put(world.serviceList+0x299,BYTE{1});
    pad(0x4000);pad(0);frame(6200);CHECK(!ui.menu.open && !ui.store.list);settle();
    put(world.serviceList+0x299,BYTE{});
    blocked(); // Discard input locks recorded while the previous list was open.
    const auto opens=world.listOpens,lockedViews=world.viewWrites;
    world.denied=true; // stale enabled prompt, inventory changed just before X
    pad(0x4000);pad(0);
    CHECK(world.actionTitle=="Waffen verkaufen" && !world.tradeEnabled && !ui.menu.open && !ui.store.list);
    world.tradeEnabled=true;frame();CHECK(!world.tradeEnabled);
    ui.openUntil=now+240;frame();
    CHECK(!ui.openUntil && !world.tradeEnabled && !ui.menu.open && !ui.store.list);
    key('X',true);key('X',false);key('V',true);key('V',false);
    CHECK(!world.pays && !world.removals && world.listOpens==opens && world.viewWrites==lockedViews);
    world.focusing=false;frame();world.focusing=true;frame();
    CHECK(!world.tradeEnabled && world.extra && !world.buyDisabled);
    ui.inlineAction=false;ui.action.clear();frame();
    CHECK((fallback ? (!ui.entry.handle && world.shows(ui.entry.label) && !ui.entry.label.empty()) : ui.entry.handle!=0)
        && !ui.entry.enabled && ui.entry.action==n::contextX);
    world.pressed=ui.entry.handle;frame();pad(0x4000);pad(0);world.pressed=0;
    ui.inlineAction=true;world.unavailableSlot=true;frame();
    CHECK(world.shows("[V]") && !ui.entry.enabled);
    key('V',true);key('V',false);world.unavailableSlot=false;
    CHECK(world.listOpens==opens && !ui.menu.open && !blocked());
    world.denied=false;world.amount=walletCap;frame(310);
    CHECK(!world.tradeEnabled && world.shows("Nicht genug Platz für Bargeld"));
    pad(0x4000);pad(0);CHECK(!ui.menu.open && world.listOpens==opens);
    world.amount=200;frame(310);
    CHECK(world.tradeEnabled && !ui.menu.open && !world.shows("Nicht genug Platz für Bargeld"));
    enter();world.denied=true;frame(310);
    CHECK(!ui.menu.open && !ui.store.list && !world.tradeEnabled && world.actionTitle=="Waffen verkaufen");
    world.denied=false;frame(310);CHECK(world.tradeEnabled);
    enter();
    CHECK(ui.menu.items.size()==4 && ui.store.rows.size()==6 && !world.extra);
    CHECK(ui.store.rows[3].description.find("Klose K17")!=std::string::npos);
    pad(0x1002);hold();CHECK(!world.pays && ui.menu.index==1 && !ui.menu.canAccept);
    pad(0);
    key(VK_UP,true);key(VK_UP,false);
    key(VK_DOWN,true);key(VK_DOWN,false);
    CHECK(ui.menu.index==1 && ui.menu.items[1].price==shown);
    frame(200);frame();
    // An unreadable locker must retire the stale list as well. Holding
    // accept through recovery must neither reopen it nor sell anything.
    world.malformed=true;key(VK_RETURN,true);hold();
    CHECK(!world.tradeEnabled && !ui.menu.open && !ui.store.list && ui.menu.items.empty());
    world.malformed=false;hold();
    CHECK(!world.pays && !world.removals && world.tradeEnabled && !ui.menu.open);
    key(VK_RETURN,false);key(VK_ESCAPE,true);CHECK(!ui.menu.open);key(VK_ESCAPE,false);depart();
    enter();
    const auto writes=world.viewWrites;
    world.heading=-.8f;world.pitch=.8f;world.lookX=world.lookY=false;
    setPad(0x1000);world.overlay.clear();ui.tick(now+=40,false);
    CHECK(world.heading==.43f && world.pitch==-.13f && world.viewWrites==writes+1);
    CHECK(world.lookX && world.lookY && blocked()==7);
    world.otherCamera=true;frame();CHECK(world.viewWrites==writes+1);
    world.otherCamera=false;hold();
    CHECK(ui.menu.open && ui.store.focused() && !ui.menu.canAccept && !world.pays && !world.removals);
    pad(0);pad(0x4000);pad(0);CHECK(ui.store.focused() && ui.menu.open);
    pad(0x2000);depart();
    enter();pad(2);pad(0);frame(200);frame();
    CHECK(ui.menu.open && ui.menu.index==1);
    CHECK(ui.menu.items[0].pickup && ui.menu.items[1]==fitted);
    CHECK(ui.store.rows[3].description.find("$395")!=std::string::npos);
    world.amount=walletCap;pad(0x1000);hold();
    CHECK(!world.pays && !world.removals && world.shows("Nicht genug Platz für Bargeld"));
    CHECK(!ui.menu.selectable() && !ui.store.rows[3].enabled && !ui.confirm.handle);
    world.amount=200;pad(0);frame(310);settle();
    CHECK(ui.menu.index==1 && ui.menu.selectable() && ui.store.rows[3].enabled);
    ui.showcase.copy={{10002,88},K17};ui.showcase.ready=true;
    const auto deleted=world.displayDeletes;
    pad(0x1000);
    CHECK(!world.pays && world.removals==1 && ui.exchange.busy());
    CHECK(!ui.showcase.ready && !ui.showcase.copy && world.displayDeletes==deleted+1);
    CHECK(ui.store.rows.size()==1 && !ui.store.rows[0].enabled && ui.menu.items.empty());
    world.overlay.clear();ui.tick(now+=3200,false);
    CHECK(ui.exchange.busy() && !world.pays);
    pad(0);frame();frame();
    CHECK(ui.store.rows.size()==5 && ui.menu.items.size()==3 && ui.menu.index==0 && ui.menu.items[0].guid==id(100));
    settle();
    CHECK(world.pays==1 && world.removals==1 && world.lastRemoved==id(200));
    CHECK(world.amount==200+shown && world.shows("Waffe verkauft"));
    CHECK(world.exists(id(500)) && world.exists(id(600)) && ui.book.history.sales.size()==1);
    world.owned=600;
    pad(0);key(VK_RETURN,true);hold();settle();hold();key(VK_RETURN,false);
    CHECK(world.pays==2 && !world.clockOn && !world.notices);
    CHECK(ui.menu.items.size()==2 && ui.menu.index==0 && ui.menu.items[0].guid==id(300));
    pad(0x200);pad(0);pad(0x100);pad(0);frame(200);frame();
    CHECK(ui.menu.index==0 && ui.menu.items[0].guid==id(300));
    key(VK_RETURN,true);hold();settle();frame();
    CHECK(!ui.menu.open && world.clockOn && world.notices==1 && world.hintTitle=="Waffenankauf pausiert");
    depart();
    CHECK(world.shows("Waffenankauf in 24 Std.") && !world.tradeEnabled);
    CHECK(world.hintBody=="Hier kannst du in 24 Std. wieder Waffen verkaufen. Einkäufe und Umbauten bleiben möglich.");
    CHECK(world.removals==3 && world.pays==3 && world.added==1 && world.removed==0);
    key(VK_RETURN,false);key('V',true);CHECK(!ui.menu.open);key('V',false);
    world.lookX=world.lookY=false;
    blocked();frame();CHECK(!blocked() && !world.lookX && !world.lookY);
    Book reloaded;reloaded.open(id(1),today);CHECK(reloaded.ready && reloaded.history.sales.size()==3);
    frame(1100);CHECK(world.notices==1 && world.added==1);
    world.pos=other;frame();CHECK(world.tradeEnabled && world.clockOn && world.notices==1);
    world.clock+=3601;
    world.pos=street;world.focusing=false;frame(800);
    CHECK(world.notices==2 && world.hintBody.find("in 23 Std.")!=std::string::npos);
    world.focusing=true;frame();CHECK(world.shows("Waffenankauf in 23 Std.") && world.notices==2);
    world.clock=today+86399;frame(800);CHECK(world.shows("in 1 Min.") && world.clockOn);
    ++world.clock;frame();
    CHECK(!world.clockOn && world.removed==1 && world.tradeEnabled && world.shows("Waffen verkaufen"));
    enter();
    const auto selected=get<Addr>(world.serviceList+0x170)+48+24;
    put(selected,Addr{});key(VK_RETURN,true);hold();
    CHECK(!ui.menu.open && world.removals==3);
    key(VK_RETURN,false);depart();
    CHECK(get<BYTE>(world.serviceList+0x299)==1); // Do not close another menu.
    put(world.serviceList+0x299,BYTE{});
    enter();
    world.focusing=false;world.away=true;key(VK_RETURN,true);frame();hold();
    CHECK(!ui.menu.open && world.removals==3 && world.pays==3 && world.quiet());
    key(VK_RETURN,false);
    world.away=false;world.focusing=true;frame();frame();
    world.keepWeapon=true;enter();
    const auto retained=ui.menu.items[0].guid;
    pad(0x1000);pad(0);frame(550);
    CHECK(ui.exchange.busy() && !ui.menu.open && !ui.store.list && !ui.showcase.copy && world.pays==3);
    pad(0x1000);pad(0);frame(2650);
    CHECK(ui.book.ready && !ui.menu.open && !ui.store.list && world.pays==3 && world.exists(retained));
    CHECK(world.removals==4 && !ui.book.interrupted);
    world.keepWeapon=false;settle();
    ui.book.legacy={street,world.clock,retained};
    frame(310);CHECK(world.actionTitle=="Waffen verkaufen");
    enter();CHECK(ui.menu.items[0].paid && ui.store.rows[2].description.find("bereits bezahlt")!=std::string::npos);
    pad(0x1000);pad(0);frame();frame();
    CHECK(!ui.menu.open && !ui.store.list && !ui.showcase.copy && !ui.book.legacy.guid);
    CHECK(world.pays==3 && world.removals==5 && !world.exists(retained));
    CHECK(!world.tradeEnabled && world.actionTitle=="Waffen verkaufen");
    pad(0x4000);pad(0);CHECK(!ui.menu.open);
    // Exact reproduction: only the ordinary, droppable survival knife is
    // eligible. The saved receipt is from a later game time.
    world.add(800,0xA17B7528);++world.inventory[1].children;
    ui.book.legacy={street,world.clock+3600,id(800)};
    frame(310);CHECK(world.tradeEnabled && world.actionTitle=="Waffen verkaufen");
    enter();
    CHECK(ui.menu.items.size()==1 && ui.menu.items.front().guid==id(800) && !ui.menu.items.front().paid);
    CHECK(ui.store.rows[2].description=="Survivalmesser verkaufen - $110");
    const int offered=ui.menu.items.front().price, cash=world.amount;
    // A copy that is no longer droppable must fail in the confirming
    // frame, even when the previous offer is still on the screen.
    CHECK(offered==110 && ui.menu.canAccept);
    world.denied=true;
    pad(0x1000);
    CHECK(world.exists(id(800)) && world.removals==5 && world.pays==3 && !ui.exchange.busy());
    CHECK(world.amount==cash && ui.book.ready);
    pad(0);
    world.denied=false;
    frame(310);settle();enter();
    CHECK(ui.menu.canAccept && ui.menu.items.front().guid==id(800));

    // The preview and a delayed HUD update must not hold up the sale.
    // Keep the original rows on screen until after the credit request.
    const int openCount=world.listOpens,deletedBefore=world.displayDeletes;
    ui.preview=true;
    ui.showcase.copy={{10002,88},0xA17B7528};
    ui.showcase.ready=true;ui.showcase.wanted=0xA17B7528;ui.showcase.changed=now;
    world.deferList=true;
    world.wheelLocked=world.tradeLocked=false;
    pad(0x1000);
    CHECK(ui.exchange.phase==Phase::removing && ui.exchange.since==now && ui.exchange.item.guid==id(800));
    CHECK(world.removals==6 && world.lastRemoved==id(800) && !world.exists(id(800)));
    CHECK(!ui.showcase.copy && !ui.showcase.ready && !ui.showcase.wanted && world.displayDeletes==deletedBefore+1);
    CHECK(world.wheelLocked && world.tradeLocked && !ui.confirm.handle && !ui.back.handle);
    CHECK(!ui.menu.canAccept && ui.menu.items.empty() && ui.store.updating(now));
    CHECK(world.queuedRows.size()==1 && !world.queuedRows[0].enabled);
    CHECK(world.pays==3 && world.amount==cash);
    pad(0x5302); // hold A while also pressing X, a bumper and a direction
    CHECK(ui.exchange.phase==Phase::removing && ui.exchange.absent==1 && world.pays==3);
    CHECK(!ui.store.focused() && ui.store.updating(now) && blocked()==7);
    key(VK_RETURN,true);
    CHECK(ui.exchange.phase==Phase::paying && world.amount==cash+offered && world.pays==4);
    CHECK(!ui.store.focused() && world.listOpens==openCount && !world.inShop && world.removals==6);
    MockText::deliver();frame();
    CHECK(!ui.exchange.busy() && ui.book.ready && !ui.book.interrupted);
    hold();key(VK_RETURN,false);pad(0);settle();
    CHECK(world.amount==cash+offered && world.pays==4 && world.removals==6 && !world.exists(id(800)));
    CHECK(!ui.menu.open && !world.tradeEnabled && !ui.showcase.copy && ui.book.legacy.when>world.clock);
    ui.preview=false;
    const auto closedWrites=world.viewWrites;
    world.wheelLocked=world.tradeLocked=false;
    frame();frame();CHECK(world.viewWrites==closedWrites && !world.wheelLocked && !world.tradeLocked);
    // The same direct path must work without a preview. An owned knife
    // can remain in the locker while the removal request goes 1 -> 5 -> 0.
    world.owned=810;world.add(810,0xA17B7528);++world.inventory[1].children;
    const auto before=world.amount;
    frame(310);settle();enter();
    CHECK(ui.menu.items.size()==1 && ui.menu.items.front().guid==id(810) && !ui.menu.items.front().pickup);
    CHECK(ui.menu.items.front().price==110);
    world.keepWeapon=true;
    CHECK(!ui.showcase.copy && !ui.preview);
    key(VK_RETURN,true);
    CHECK(ui.exchange.phase==Phase::removing && ui.exchange.since==now && !ui.showcase.copy);
    CHECK(world.removals==7 && world.lastRemoved==id(810) && world.pays==4);
    ui.game.tracking=true;ui.game.transaction=0x000F0000;ui.game.requestSeen=false;
    world.transactionStatus=1;frame(20);
    world.transactionStatus=5;frame(20);
    world.transactionStatus=0;world.noCarry=true;
    bodyCheck=[](const Player&,U32,Guid g){return g!=id(810) && world.exists(g);};
    world.inventory.back().fitted=0;
    frame(40);frame(180);
    CHECK(world.amount==before && world.pays==4 && ui.exchange.busy());
    frame(20);frame(20);settle();frame(400);
    CHECK(ui.exchange.phase==Phase::idle && ui.book.ready && !ui.book.interrupted);
    CHECK(world.amount==before+110 && world.removals==7 && world.pays==5);
    CHECK(world.exists(id(810)) && ui.book.history.sold(id(810),world.clock));
    CHECK(!ui.menu.open && !ui.showcase.copy && !world.tradeEnabled);
    key(VK_RETURN,false);
    world.noCarry=world.keepWeapon=false;
    bodyCheck=[](const Player&,U32,Guid g){return world.exists(g);};
    frame(330);pad(0x4000);pad(0);
    CHECK(!ui.menu.open && !world.tradeEnabled && world.pays==5 && world.removals==7);
    std::puts("Direct sale OK: same-frame removal with A or Enter, delayed HUD, owned knife stowed, exact $110 paid once.");
    std::puts("Full simulation OK: selector, merchant, keyboard, controller, price parity, payout, limit, shop clock, HUD and expiry.");
}
int main(int argc,char** argv) {
    const bool fallback=argc==2 && !std::strcmp(argv[1],"--fallback");
    // All persistent fixtures live below build/test, isolated from the user.
    wchar_t current[1024]{};
    CHECK(GetCurrentDirectoryW(1024,current));
    std::wstring dir=std::wstring(current)+L"\\test-"+std::to_wstring(GetCurrentProcessId())+L"-"+std::to_wstring(GetTickCount64());
    CHECK(CreateDirectoryW(dir.c_str(),nullptr));
    CHECK(SetEnvironmentVariableW(L"LOCALAPPDATA",dir.c_str()));
    world.prepare();setupRetail();catalog();configuration(dir);history();payments();specials();
    bodyCheck=[](const Player&,U32,Guid){return true;};
    plugin();promptCompatibility();adapters();checkCard();inventory();wheelConfigurations();legendaryDisplay(dir);legendarySale();retainedSale();pickupSale();merchantScreen();clocks();flow(fallback);
    std::puts(fallback ? "Full flow with missing prompt native passed." : "Full flow with direct prompts passed.");
    CHECK(VirtualFree(reinterpret_cast<void*>(image),0,MEM_RELEASE));
    std::printf("PASS (%d checks)\n",checks);
}
