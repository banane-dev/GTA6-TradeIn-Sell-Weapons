#pragma once
#include "fixture.hpp"
#include <map>
#include <set>
namespace fixture {
struct Cost { U32 hash; int cash; };
#include "prices.inc"

// Keep the price observations independent of the runtime reader and of
// the component allowlist. Include reward rows ahead of the actual price.
inline void setupRetail() {
    const Addr manager=world.heap+0x200000,list=manager+256;
    put(image+0xabb9aa8,manager);
    put(manager+48,list);put(manager+56,static_cast<WORD>(std::size(costs)));
    static_assert(std::size(costs)*40<0x20000);
    for (size_t j=0;j<std::size(costs);++j) {
        const auto [key,base]=costs[j];
        CHECK(!j || costs[j-1].hash<key);
        const Addr row=list+j*40,v=list+0x20000+j*128;
        put(row,key);put(row+16,key);put(row+24,v);put(row+32,WORD{2});
        put(v,0x04867D25u);put(v+16,v+96);put(v+24,WORD{1});
        put(v+96,0x7C407083u);put(v+100,1);
        put(v+48,base ? 0xC96FEC6Bu : 0x04867D25u);put(v+64,v+104);put(v+72,WORD{1});
        put(v+104,0x7C407083u);put(v+108,base);
    }
    for (auto c:costs) CHECK(Retail::cash(c.hash)==c.cash);
    CHECK(Retail::cash(0xA17B7528)==315 && Retail::cash(0xD39BACD9)==0);
    for (size_t j=0;j<std::size(costs);++j) if (costs[j].hash==Nipper) {
        const Addr row=list+j*40,v=list+0x20000+j*128;
        put(row+32,WORD{9});CHECK(Retail::cash(Nipper)==-1);put(row+32,WORD{2});
        put(v+104,0x4433u);CHECK(Retail::cash(Nipper)==-1);put(v+104,0x7C407083u);
        put(v,0xC96FEC6Bu);put(v+100,275);CHECK(Retail::cash(Nipper)==275);
        put(v+100,800);CHECK(Retail::cash(Nipper)==550);
        put(v+100,0);CHECK(Retail::cash(Nipper)==-1);
        put(v,0x04867D25u);put(v+100,1);
    }
}
inline Quote samplePrice(Offer o) {return quote(std::move(o),Retail::cash);}
inline Offer plain(const Model& m) {
    Offer sample{id(15),&m,{}};
    if (m.base) sample.parts.push_back({id(16),sample.guid,m.slot,m.base,true});
    return sample;
}
inline void allBonuses(Offer o,int before) {
    CHECK(o.validPrice() && o.price>=before);
    const auto normal=o.price;
    int last=normal;
    for (int rate=15;rate<=50;rate+=5) {
        Special deal{o.item->family,rate};
        deal.apply(o);
        CHECK(o.bonus==rate && o.price>=last && o.price<o.retail && o.price*100<=o.retail*85);
        last=o.price;
        deal.apply(o);CHECK(o.price==last);
    }
    Special{}.apply(o);CHECK(o.price==normal && o.bonus==0);
}
inline void configuration(const std::wstring& dir) {
    const auto path=dir+L"\\custom.ini";
    auto set=[&](const wchar_t* key,const wchar_t* value){
        CHECK(WritePrivateProfileStringW(L"TradeIn",key,value,path.c_str()));
    };
    auto rules=[&]{return readSettings(path.c_str()).pricing;};
    CHECK(!rules().sellLegendary && rules().legendaryPercent==300);
    set(L"SellLegendaryWeapons",L"1");
    set(L"LegendaryMultiplier",L"2,50");
    set(L"BasePercent",L"40");set(L"MaxPercent",L"90");
    set(L"PartsPercent",L"0");set(L"FinishPercent",L"0");set(L"RoundTo",L"10");
    set(L"BonusChance",L"0");set(L"BonusHours",L"6");
    set(L"BonusMinPercent",L"60");set(L"BonusMaxPercent",L"30");set(L"BonusStepPercent",L"15");
    set(L"SalesPerShop",L"4");set(L"WindowHours",L"12");
    set(L"MapMarkers",L"0");set(L"WheelPrice",L"0");
    set(L"Language",L"de");set(L"Diagnostics",L"1");
    const auto custom=readSettings(path.c_str());
    CHECK(custom.limit==4 && custom.hours==12);
    CHECK(!custom.markers && !custom.wheel && custom.debug);
    CHECK(custom.language.code=="de");
    auto cfg=custom.pricing;
    CHECK(cfg.sellLegendary && cfg.legendaryPercent==250 && cfg.base==40 && cfg.maximum==90);
    CHECK(!cfg.parts && !cfg.finishes && cfg.rounding==10 && !Special::at(street,today,cfg));
    CHECK(cfg.bonusMin==30 && cfg.bonusMax==60 && cfg.bonusStep==15 && cfg.bonusHours==6);
    auto knife=quote(plain(*model(0xA17B7528)),Retail::cash,cfg).offer;
    CHECK(knife.price==130);
    CHECK(knife.fits(walletCap-130) && !knife.fits(walletCap-129) && !knife.fits(-1));
    set(L"BonusChance",L"100");cfg=rules();
    std::set<int> rates;
    for (int i=0;i<80;i++) {
        const auto time=(today/21600+i)*21600;
        const auto deal=Special::at(street,time,cfg);
        CHECK(deal && Special::at(street,time+21599,cfg)==deal);
        rates.insert(deal.bonus);
    }
    CHECK((rates==std::set<int>{30,45,60}));
    set(L"BonusMinPercent",L"30");
    CHECK(Special::at(street,today,rules()).bonus==30);
    set(L"SellLegendaryWeapons",L"2");set(L"LegendaryMultiplier",L"20.01");
    set(L"RoundTo",L"0");set(L"BasePercent",L"-1");set(L"BonusStepPercent",L"0");
    cfg=rules();
    CHECK(!cfg.sellLegendary && cfg.legendaryPercent==300 && cfg.rounding==5 && cfg.base==35 && cfg.bonusStep==5);
    CHECK(multiplierPercent(L"0.10")==10 && multiplierPercent(L"20.00")==2000);
    CHECK(multiplierPercent(L"2.005")==300 && multiplierPercent(L"-4")==300);
}
inline void catalog() {
    CHECK(std::size(models)==90 && std::size(variants)==130 && std::size(upgrades)==1181);
    for (const auto& preset:variants) {
        const auto* weapon=model(preset.weapon);
        CHECK(variant(preset.hash)==&preset && weapon && weapon->base && weapon->slot==preset.slot);
        auto shared=plain(*weapon);
        const auto base=samplePrice(shared);
        shared.parts.push_back({id(18),shared.guid,preset.slot,preset.hash,false});
        const auto stored=samplePrice(shared);
        CHECK(base && stored && stored.offer.price==base.offer.price);
        shared.pickup=true;
        CHECK(samplePrice(shared).status==Status::special);
        shared.pickup=false;
        shared.parts.back().fitted=true;
        CHECK(samplePrice(shared).status==Status::special);
        Pricing enabled;
        enabled.sellLegendary=true;
        CHECK(!quote(shared,Retail::cash,enabled));
        shared.parts.front().fitted=false;
        CHECK(samplePrice(shared).status==Status::special);
        auto rare=quote(shared,Retail::cash,enabled);
        CHECK(rare && rare.offer.legendary==preset.hash && rare.offer.price==base.offer.price*3);
        CHECK(Retail::name(rare.offer,true)==preset.name);
        Special promotion{weapon->family,30};
        promotion.apply(rare.offer,enabled);
        const auto amount=rare.offer.price;
        CHECK(amount==Special::rounded(base.offer.price*3,130));
        const auto total=dollars(amount,true);
        CHECK(wheelValue(rare.offer,true)=="Verkaufswert: "+total+" \xc2\xb7 +30 %");
        Menu menu;menu.replace({rare.offer});
        Storefront store;store.deal=promotion;
        CHECK(store.lines(menu,true,2,2).back().description==std::string(preset.name)+" verkaufen - "+total);
        promotion.apply(rare.offer,enabled);CHECK(rare.offer.price==amount);
        enabled.legendaryPercent=250;
        CHECK(quote(shared,Retail::cash,enabled).offer.price==Special::rounded(base.offer.price,250));
        shared.parts.back().slot=0;
        CHECK(!quote(shared,Retail::cash,enabled));
    }
    CHECK(!model(0) && !model(0xdeadbeef));
    CHECK(buyValue(*model(K17),25)==25 && buyValue(*model(0xF591E1D5),20)==20);
    CHECK(buyValue(*model(0x58A6DAA2),1200)==1200 && buyValue(*model(0xF238661C),220)==220);
    auto extreme=plain(*model(K17));
    extreme.hardware=128*100000;
    extreme.paint=128*100000;
    for (int cash=0;cash<=100001;++cash) {
        extreme.retail=cash;
        Special{0,50}.apply(extreme);
        if (cash<2 || cash>100000) {CHECK(!extreme.validPrice()); continue;}
        CHECK(extreme.validPrice() && extreme.price*100<=85*cash && extreme.price<cash);
        extreme.price=cash;
        CHECK(!extreme.validPrice());
    }
    auto mismatch=plain(*model(K17));
    mismatch.parts.push_back({id(17),id(16),0x06FF21B4,0x3176642C,true});
    CHECK(samplePrice(mismatch).offer.price==365);
    mismatch.parts.front().fitted=false;
    CHECK(samplePrice(mismatch).offer.price==340);
    mismatch.parts.front().fitted=true;
    mismatch.parts.back().parent=mismatch.guid;
    CHECK(samplePrice(mismatch).offer.price==340);
    mismatch.parts.back().parent=id(16);
    mismatch.parts.back().slot=0xB580DDAB;
    CHECK(samplePrice(mismatch).offer.price==340);
    std::set<U32> hardware,paint,freePaint,internal;
    int paintMatches=0,estimates=0;
    std::ofstream audit("prices.tsv");
    audit<<"Model\tID\tRaw\tBasis\tPlain\tPlain50\tAll\tAll50\tParts\tPaint\tFamily\n";
    for (const auto& m:models) {
        const int raw=Retail::cash(m.hash);
        CHECK(raw>0 || (raw==0 && m.estimate>0));
        if (!raw) ++estimates;
        int retail=raw ? raw : m.estimate;
        if (m.hash==0xF591E1D5) {CHECK(raw==25 && m.category==0);retail=600;}
        if (m.hash==0x58A6DAA2) {CHECK(raw==2525);retail=1700;}
        if (m.hash==0xF238661C) {CHECK(raw==700);retail=350;}
        if (m.hash==0xE685E32F) {CHECK(raw==900);retail=450;}
        const int standard=(retail*35+250)/500*5;
        CHECK(model(m.hash)==&m && retail>0 && standard>0);
        Offer sample=plain(m);
        auto bare=samplePrice(sample);
        CHECK(bare && bare.offer.price==standard && bare.offer.retail==retail);
        allBonuses(bare.offer,standard);
        CHECK(!quote(sample,[](U32){return -1;}));
        if (m.base) CHECK(!samplePrice(Offer{id(15),&m,{}}));
        sample.pickup=true;
        CHECK(samplePrice(sample).offer.price==standard);
        for (auto v:variants) {
            Offer rare=sample;
            rare.parts.push_back({id(18),sample.guid,44,v.hash,false});
            CHECK(samplePrice(rare).status==Status::special);
            rare.pickup=false;
            CHECK(samplePrice(rare).status==Status::special);
        }
        std::map<U32,std::pair<int,U32>> most;
        auto checkPart=[&](U32 slot,U32 key,bool finish){
            const int amount=Retail::cash(key);
            CHECK(amount>=0 && !unique(key));
            const bool reward=key==0x60B03D92 || key==0x4C6FB916 || key==0x36122A02;
            const int worth=reward ? 325 : amount;
            if (finish) {
                ++paintMatches;
                (reward ? freePaint : amount ? paint : internal).insert(key);
            } else {CHECK(amount>0);hardware.insert(key);}
            if (worth>most[slot].first) most[slot]={worth,key};
            Offer fitted=sample;
            fitted.parts.push_back({id(17),id(16),slot,key,false});
            CHECK(samplePrice(fitted).offer.price==standard);
            fitted.parts.back().fitted=true;
            const auto q=samplePrice(fitted);
            CHECK(q && q.offer.retail==retail && q.offer.pickup);
            CHECK(q.offer.extras==(!finish) && q.offer.finishes==(finish && worth>0));
            CHECK(q.offer.hardware==(finish ? 0 : worth) && q.offer.paint==(finish ? worth : 0));
            CHECK(worth ? q.offer.price>standard : q.offer.price==standard);
            allBonuses(q.offer,standard);
            fitted.pickup=false;
            CHECK(samplePrice(fitted).offer.price==q.offer.price);
            fitted.parts.push_back({id(18),id(16),slot,key,true});
            CHECK(!samplePrice(fitted));
        };
        for (int j=m.first;j<m.first+m.count;++j) checkPart(upgrades[j].slot,upgrades[j].hash,false);
        for (int j=m.finishFirst;j<m.finishFirst+m.finishCount;++j) {
            const auto& f=finishSlots[j];
            CHECK(f.count>0 && f.first>=0 && size_t(f.first+f.count)<=std::size(finishIds));
            for (int k=f.first;k<f.first+f.count;++k) checkPart(f.slot,finishIds[k],true);
        }
        // A stress bound, even if some slots cannot be used together in-game.
        U32 guid=30;
        for (const auto& [slot,choice]:most) if (choice.first)
            sample.parts.push_back({id(guid++),id(16),slot,choice.second,true});
        auto high=samplePrice(sample);
        CHECK(high && high.offer.price>=standard);
        allBonuses(high.offer,standard);
        const auto full=high.offer.price;
        const Special best{m.family,50};
        best.apply(bare.offer);best.apply(high.offer);
        CHECK(high.offer.price>=bare.offer.price && high.offer.price<retail);
        if (raw && m.hash!=0xF591E1D5) CHECK(high.offer.price<raw*9/10);
        audit<<m.name<<'\t'<<std::hex<<m.hash<<std::dec<<'\t'<<raw<<'\t'<<retail<<'\t'<<standard
             <<'\t'<<bare.offer.price<<'\t'<<full<<'\t'<<high.offer.price
             <<'\t'<<high.offer.hardware<<'\t'<<high.offer.paint<<'\t'<<m.family<<'\n';
    }
    audit.close();CHECK(audit.good());
    CHECK(estimates==20 && hardware.size()==984 && paint.size()==1605 && freePaint.size()==3 && internal.size()==174);
    std::printf("Catalog OK: 90 models, %zu fittings, %d finish matches, 130 variants protected by default and priced when enabled, 8 bonus rates.\n",
                std::size(upgrades),paintMatches);
}
} // namespace fixture
