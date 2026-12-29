#pragma once
#include "fixture.hpp"
namespace fixture {
inline void checkTextProvider() {
    // All bytes are inert fixture data in the test host's read/write arena.
    using P=MapCard::Provider;
    for (const auto& check:cardChecks) put(image+check.offset,check.bytes);
    const auto& original=textResolverChecks[0];
    const auto entry=image+original.offset;
    put(entry,original.bytes);
    CHECK(MapCard::provider()==P::game);
    const auto relay=world.heap+0x153000;
    const auto ours=+[](Addr address,const wchar_t* plugin) {
        return (address==world.heap+0x154000 && std::wstring_view(plugin)==L"Switchboard.asi") ||
               (address==world.heap+0x154800 && std::wstring_view(plugin)==L"SaddleGear.asi");
    };
    put(entry,BYTE{0xe9});
    put(entry+1,static_cast<std::int32_t>(relay-entry-5));
    const BYTE indirect[]={0xff,0x25,0,0,0,0};
    put(relay,indirect);
    put(relay+6,world.heap+0x154000);
    CHECK(MapCard::provider(ours)==P::switchboard);
    CHECK(MapCard::provider()==P::none);
    // Both plugins present on reload. Independently degrade each map path.
    auto install=[](const auto& checks) {
        for (const auto& check:checks) put(image+check.offset,check.bytes);
    };
    install(pinChecks);install(appendChecks);install(removeChecks);
    install(mapIndexChecks);install(mapNameChecks);
    const auto append=image+appendChecks[0].offset;
    const auto otherRelay=relay+64;
    put(append,BYTE{0xe9});
    put(append+1,static_cast<std::int32_t>(otherRelay-append-5));
    put(otherRelay,indirect);
    put(otherRelay+6,world.heap+0x154800);
    auto support=MapSupport::detect(ours);
    CHECK(support.clocks && support.index && support.names && support.text==P::switchboard);
    put(otherRelay+6,world.heap+0x154000); // wrong plugin for this entry
    support=MapSupport::detect(ours);
    CHECK(!support.clocks && support.names && support.text==P::switchboard);
    put(image+pinChecks[0].offset,BYTE{0});
    support=MapSupport::detect(ours);
    CHECK(!support.clocks && !support.names && support.text==P::switchboard);
    install(pinChecks);install(appendChecks);
    put(image+mapNameChecks[0].offset,BYTE{0});
    support=MapSupport::detect(ours);
    CHECK(support.clocks && !support.names && support.text==P::switchboard);
    install(mapNameChecks);
    put(image+mapIndexChecks[0].offset,BYTE{0});
    support=MapSupport::detect(ours);
    CHECK(support.clocks && !support.index && !support.names && support.text==P::none);
    install(mapIndexChecks);
    put(relay+6,world.heap+0x154800);
    support=MapSupport::detect(ours);
    CHECK(support.clocks && support.names && support.text==P::none);
    put(relay+6,world.heap+0x154100);CHECK(MapCard::provider(ours)==P::none);
    put(relay+6,world.heap+0x154000);
    put(relay+2,BYTE{1});CHECK(MapCard::provider(ours)==P::none);
    put(relay,indirect);
    put(entry+6,BYTE{0});CHECK(MapCard::provider(ours)==P::none);
    put(entry,original.bytes);
    put(image+cardChecks[0].offset,BYTE{0});CHECK(MapCard::provider()==P::none);
    put(image+cardChecks[0].offset,cardChecks[0].bytes);
}
inline void checkCard() {
    checkTextProvider();
    // No UI script tick is available during the pause. The game itself reads
    // this per-location dictionary entry on selection.
    using R=MapCard::Result;
    const auto jackson=world.heap+0x150000,vice=jackson+32;
    const char* text="Dieser fiktive Laden bietet in der Simulation Ausrüstung und Zubehör an.";
    for (auto object:{jackson,vice}) {
        put(object,image+0x6501A20);
        put(object+8,ptr(text));
    }
    const auto alloc=+[](size_t size) {
        CHECK(size==sizeof(MapCard::Text));
        return world.heap+0x151000;
    };
    const auto reject=+[](size_t)->Addr {return 0;};
    const auto key=MapCard::description(0x249CCB7Fu);
    CHECK(key==0x3071C4D9 && key!=MapCard::description(0x1AE9B45Bu));
    char name[192]{};
    const char* deal="+30 % auf Schrotflinten";
    CHECK(MapCard::write(jackson,key,false,deal,name,reject)==R::skip && get<Addr>(jackson+8)==ptr(text));
    CHECK(MapCard::write(jackson,key,false,deal,name,alloc)==R::updated);
    const auto first=get<const char*>(jackson+8);
    CHECK(std::string(first)==std::string(deal)+"\n"+text);
    CHECK(get<Addr>(vice+8)==ptr(text) && !name[0]);
    CHECK(MapCard::write(jackson,key,false,deal,name,reject)==R::same);
    CHECK(MapCard::write(jackson,key,false,"+20 % auf Klingen",name,reject)==R::updated);
    CHECK(first==get<const char*>(jackson+8) && std::string(first)==std::string("+20 % auf Klingen\n")+text);
    CHECK(MapCard::write(jackson,key,false,"",name,reject)==R::restored && !std::strcmp(first,text));
    CHECK(MapCard::write(jackson,key,false,"",name,reject)==R::same);
    CHECK(MapCard::write(jackson,key,false,std::string(790,'X').c_str(),name,reject)==R::skip);
    CHECK(!std::strcmp(first,text));
    put(vice,Addr{});CHECK(MapCard::write(vice,key,false,deal,name,alloc)==R::skip);
    const char* title="Bayshore Test Counter";
    put(vice,image+0x6501A20);put(vice+8,ptr(title));
    CHECK(MapCard::write(vice,MapCard::noDescription,true,deal,name,
        +[](size_t){return world.heap+0x152000;})==R::updated);
    CHECK(std::string(name)==title && std::string(get<const char*>(vice+8))==std::string(title)+"\n"+deal);
    CHECK(MapCard::write(vice,MapCard::noDescription,true,"",name,reject)==R::restored);
    CHECK(std::string(get<const char*>(vice+8))==title);
    // Auto language, same branch and same time. The newly loaded game
    // entry must get its own bonus and restore its own original description.
    msg::Pack pack;
    l10n::Selection config;
    ShopLabels labels;
    const auto de=l10n::languageId("de"),en=l10n::languageId("en");
    CHECK(labels.languageChanged(de));
    labels.cursor=5;labels.refresh=2000;
    CHECK(!labels.languageChanged(de) && labels.cursor==5 && labels.refresh==2000);
    const Special promo{5,30};
    const auto german=promotion(promo,pack.select(config,de));
    CHECK(MapCard::write(jackson,key,false,german.c_str(),name,reject)==R::updated);
    CHECK(std::string(first)==german+"\n"+text);
    CHECK(labels.languageChanged(en) && !labels.cursor && !labels.refresh);
    const char* english="This simulated shop offers equipment and accessories for testing.";
    put(jackson+8,ptr(english));
    const auto englishDeal=promotion(promo,pack.select(config,en));
    CHECK(englishDeal=="+30% on Shotguns");
    CHECK(MapCard::write(jackson,key,false,englishDeal.c_str(),name,
        +[](size_t){return world.heap+0x155000;})==R::updated);
    const auto visible=get<const char*>(jackson+8);
    CHECK(std::string(visible)==englishDeal+"\n"+english);
    CHECK(MapCard::write(jackson,key,false,englishDeal.c_str(),name,reject)==R::same);
    CHECK(MapCard::write(jackson,key,false,"",name,reject)==R::restored && !std::strcmp(visible,english));
    CHECK(labels.languageChanged(de));
    put(jackson+8,ptr(first));
    CHECK(MapCard::write(jackson,key,false,german.c_str(),name,reject)==R::same);
    CHECK(std::string(first)==german+"\n"+text);
    Book book;book.ready=true;
    Settings cfg;
    const auto saved=world.flags;
    world.flags=1;
    auto quote=[&](int clock=today){return ShopLabels::offer({441,street},clock,book,cfg,true);};
    CHECK(quote()==promotion(Special::at(street,today),true));
    CHECK(quote(today+86400)!=quote());
    cfg.pricing.bonusChance=0;CHECK(quote().empty());
    cfg.pricing.bonusChance=100;cfg.pricing.bonusHours=3;
    cfg.pricing.bonusMin=cfg.pricing.bonusMax=45;
    CHECK(quote()==promotion(Counter{counterId,dealer,street}.special(today,cfg.pricing),true));
    CHECK(quote().starts_with("+45 %") && quote()!=quote(today+10800));
    cfg.pricing={};
    book.history.sales={{street,today,id(1)},{street,today,id(2)}};
    CHECK(quote().empty() && !quote(today+86400).empty());
    cfg.markers=false;CHECK(quote(today+86400).empty());
    cfg.markers=true;world.flags=5;CHECK(quote(today+86400).empty());
    world.flags=saved;
    std::puts("Map card OK: game, Switchboard and SaddleGear, independent clock, pin and description, DE/EN/DE refresh, separate branches, rotation, limit and restoration.");
}
} // namespace fixture
