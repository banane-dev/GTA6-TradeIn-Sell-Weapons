#pragma once
#include "fixture.hpp"
namespace fixture {
struct FakeCaption {
    struct Ref {
        Addr address{};
        bool keep(Addr p) {address=p;return p!=0;}
        explicit operator bool() const {return address!=0;}
        Addr resolve(Addr) const {return address;}
        void release() {address=0;}
    };
    static inline std::string text;
    static inline int updates{};
    static Addr context() {return 1;}
    static std::string label(U32 key) {
        return key==0x23185C9D ? "Nahkampfwaffe" : key==0xCFC61056 ? "Sidearm" : "";
    }
    static bool valid(const Heap& heap,Addr ui) {return heap.has(ui,0x1c8) && ui==world.ui;}
    static void literal(Addr field,const std::string& line) {
        text=line;
        const auto next=world.heap+0x100000;
        put(next+24,Addr{8600});
        put(field,next);
    }
    static void changed(Addr) {++updates;}
};
inline void checkCaption() {
    const auto ui=world.ui,previous=world.heap+0x110000;
    put(ui+0x78,previous);put(previous,previous+96);put(previous+96+24,0xA37B6922u);
    put(ui+0x6c,0x23185C9Du);put(ui+0xfc,5u);
    WheelCaption<FakeCaption> label;
    Offer knife{id(9),model(0xA17B7528),{},0,110,315};
    CHECK(label.show(ui,knife,true));
    CHECK(FakeCaption::text=="Survivalmesser\n~fo|FontSize=54~Nahkampfwaffe\nVerkaufswert: $110~fo~");
    CHECK(wheelValue(knife,true)=="Verkaufswert: $110"); // HUD fallback stays plain
    CHECK(label.show(ui,knife,true) && FakeCaption::updates==2);
    Special{11,30}.apply(knife);
    CHECK(label.show(ui,knife,true) &&
          FakeCaption::text=="Survivalmesser\n~fo|FontSize=54~Nahkampfwaffe\nVerkaufswert: $145 · +30 %~fo~");
    label.clear();
    CHECK(get<Addr>(ui+0x78)==previous && get<U32>(ui+0x6c)==0x23185C9D);
    for (const auto& check:paletteChecks) put(image+check.offset,check.bytes);
    const auto palette=world.heap+0x120000;
    put(image+0x74f8af0,palette);put(palette+0x28,palette+256);
    put(palette+0x30,WORD{5});put(palette+0x50,1u);
    const WheelPalette::Row samples[]={
        {0x1111,{{},{38,247,219,0}}}, // transparent colours must never win
        {0x2222,{{},{37,247,218,255}}},
        {0x3333,{{},{172,172,172,255}}},
        {0x4444,{{},{255,255,255,255}}},
        {0x5555,{{},{240,202,105,255}}}};
    put(palette+256,samples);
    CHECK(label.show(ui,knife,true));
    CHECK(FakeCaption::text=="~HC_0x00002222~Survivalmesser~s~\n~fo|FontSize=54~"
                             "~HC_0x00003333~Nahkampfwaffe~s~\nVerkaufswert: $145 · +30 %~fo~");
    knife.pickup=true;
    CHECK(label.show(ui,knife,true) && FakeCaption::text.starts_with("~HC_0x00004444~Survivalmesser"));
    knife.pickup=false;
    CHECK(label.show(ui,knife,true) && FakeCaption::text.starts_with("~HC_0x00002222~Survivalmesser"));
    // The game changes both fields while the wheel stays open.
    const auto pistolLabel=previous+0x200;
    put(pistolLabel,previous+96);put(pistolLabel+24,Addr{8601});
    put(ui+0x78,pistolLabel);put(ui+0x6c,0xCFC61056u);put(ui+0xfc,1u);
    Offer pistol{id(10),model(0x5875B5DC),{},0,341,975};
    CHECK(label.show(ui,pistol,false));
    CHECK(FakeCaption::text=="~HC_0x00002222~Klose K17~s~\n~fo|FontSize=54~"
                             "~HC_0x00003333~Sidearm~s~\nValue: $341~fo~");
    // Switching to a golden preset at the same slot must replace both
    // the title colour and the final amount. Repainting cannot stack bonuses.
    Pricing enabled;enabled.sellLegendary=true;
    Offer gold{id(11),model(0x29EB8AE0),{}};
    gold.parts.push_back({id(12),gold.guid,gold.item->slot,0x64572C77,true});
    auto priced=quote(gold,Retail::cash,enabled);
    CHECK(priced && label.show(ui,priced.offer,true));
    CHECK(FakeCaption::text.starts_with("~HC_0x00005555~Gil's Kalinga .50~s~\n"));
    CHECK(FakeCaption::text.ends_with("\nVerkaufswert: $3.255~fo~"));
    Special{0,30}.apply(priced.offer,enabled);
    CHECK(label.show(ui,priced.offer,true) && label.show(ui,priced.offer,true));
    CHECK(FakeCaption::text.ends_with("\nVerkaufswert: $4.230 \xc2\xb7 +30 %~fo~"));
    label.clear();
    CHECK(get<Addr>(ui+0x78)==pistolLabel && get<U32>(ui+0x6c)==0xCFC61056);
    put(ui+0x78,previous);put(ui+0x6c,0x23185C9Du);put(ui+0xfc,5u);
    put(palette+0x50,4u);
    CHECK(!WheelPalette::read().name && !WheelPalette::read().category);
    put(image+0x74f8af0,Addr{});
    CHECK(label.show(ui,knife,true));
    put(ui+0x78,previous+0x30);put(ui+0x6c,0x15345A58u);
    label.clear();
    CHECK(get<Addr>(ui+0x78)==previous+0x30 && get<U32>(ui+0x6c)==0x15345A58);
    put(ui+0x78,Addr{});put(ui+0x6c,0u);
    CHECK(!label.show(ui,knife,true));
}
struct MockText {
    static bool insert(Addr list,const Entry& entry) {
        if (world.deferList) {world.queuedRows.push_back(entry);return true;}
        const auto count=get<U32>(list+0x16c);
        CHECK(count>=2 && count<30 && !entry.description.empty());
        const auto row=get<Addr>(list+0x170)+count*24;
        const auto strings=list+0x1000+count*256;
        put(row,strings);put(row+8,Addr{});put(row+17,BYTE(entry.enabled));
        std::memcpy(reinterpret_cast<void*>(strings),entry.description.c_str(),entry.description.size()+1);
        put(list+0x16c,count+1);
        return true;
    }
    static void deliver() {
        CHECK(world.deferList);
        world.deferList=false;
        put(world.serviceList+0x16c,2u);
        for (const auto& entry:world.queuedRows) CHECK(insert(world.serviceList,entry));
        world.queuedRows.clear();
    }
};
struct FakeDisplay {
    bool handle{};
    U32 requested{};
    bool launch(U32 hash,Point p) {
        CHECK(!handle && p.valid());
        requested=hash;handle=true;return true;
    }
    Display poll() {
        CHECK(handle);handle=false;return {{10002,88},requested};
    }
};
inline void displays() {
    constexpr U32 knife=0xA17B7528;
    constexpr U32 withoutPreset[]={
        0x3BB4EDF6,0x573FE73A,0xF59F9D17,0x92B24A47,0x72E7B75C,0x2EDAFB4B,0x2ADA4BA0,0xDC972F17,
        0xFB1F3128,0x57DF654F,0xCD41EFD4,0x027DF103,0x44B3E022,0xC64CC482,0x535741A4,0x6531E559
    };
    for (const auto& m:models) {
        const bool tool=std::find(std::begin(withoutPreset),std::end(withoutPreset),m.hash)!=std::end(withoutPreset);
        CHECK(tool ? m.family==12 && !displayRecipe(m.hash) : displayRecipe(m.hash)!=0);
    }
    CHECK(displayRecipe(knife)==0x2e6b55b2 && !displayRecipe(0xdeadbeef));
    const auto data=DisplayTask::settings(displayRecipe(knife),street);
    CHECK(data[2]==0x2e6b55b200000000 && !data[0] && data[12]==0x100000000);
    CHECK(get<Point>(ptr(&data[8])).within(street));
    Lens lens;CHECK(lens.read());
    // Survival knife dimensions from the in-game display. The native list
    // starts at y=483 on a 1440p HUD, then adds about 53 px per row.
    const auto frame=Framing::measure(knife,{0,0,0},{.075f,.075f,.357f});
    CHECK(frame.tilt>1 && frame.span>.35f);
    const auto centre=lens.placement(frame,2);
    float x{},y{};
    CHECK(Lens::project(centre,x,y));
    CHECK(std::abs(x-.642f)<.001f && std::abs(y-.488f)<.001f);
    const auto width=frame.span*lens.scaleX/(centre.y-street.y);
    CHECK(width>.145f && width<.155f);
    const auto pistol=Framing::measure(K17,{0,0,0},{.20f,.04f,.14f});
    const auto rifle=Framing::measure(0xA4C51AAE,{0,0,0},{.08f,1.08f,.28f});
    // Both model conventions must present an upward-facing side at the
    // counter. The barrel should still be close to horizontal.
    const auto a=lens.previewRotation(pistol),b=lens.previewRotation(rifle);
    CHECK(-std::sin(a.x)>.40f && std::abs(std::cos(a.x)*std::sin(a.y))<.10f);
    CHECK(-std::cos(b.x)*std::sin(b.y)>.40f && std::abs(std::sin(b.x))<.10f);
    for (auto aspect:{4.f/3,16.f/9,21.f/9}) {
        auto view=lens;
        view.scaleX=view.scaleY/aspect;
        for (auto bounds:{frame,pistol,rifle}) {
            for (size_t rows:{2u,3u,5u,9u}) {
                const auto at=view.placement(bounds,rows);
                const auto depth=at.y-street.y;
                CHECK(depth>.31f && depth<2.11f);
                const auto lastLine=(483.f+53.33f*static_cast<float>(rows-1))/1440.f;
                CHECK(view.scaleX*(at.x-street.x-.5f*bounds.span)/depth>.09f/aspect);
                CHECK(.5f+view.scaleX*(at.x-street.x+.5f*bounds.span)/depth<.97f);
                CHECK(.5f-view.scaleY*(at.z-street.z+.5f*bounds.height)/depth>lastLine+.03f);
                CHECK(.5f-view.scaleY*(at.z-street.z-.5f*bounds.height)/depth<.92f);
            }
        }
    }
    Showcase<FakeDisplay> scene;
    scene.update(knife,100,2);scene.update(knife,202,2);
    CHECK(scene.job.handle && !scene.ready);
    scene.update(K17,220,2);scene.collect();
    CHECK(!scene.ready && !scene.copy && world.displayDeletes==1);
    scene.update(K17,400,2);scene.collect();scene.update(K17,411,2);
    CHECK(scene.ready && scene.copy.weapon==K17);
    const auto first=world.displayAt,angles=world.displayRotation;
    CHECK(angles.x<-.40f && angles.x>-.55f);
    // Holding a selection over uneven ticks must keep the display steady.
    for (U64 t:{412,471,504,518,699}) {
        scene.update(K17,t,2);
        CHECK(scene.ready && world.displayDeletes==1 && !scene.job.handle);
        CHECK(world.displayAt.within(first,.0001f) && world.displayRotation.within(angles,.0001f));
    }
    CHECK(Lens::project(world.displayAt,x,y));
    const auto before=y;
    scene.update(K17,702,3); // Promotion appears with the same gun selected.
    CHECK(Lens::project(world.displayAt,x,y) && std::abs(y-before-1.f/27)<.001f);
    CHECK(scene.ready && !scene.job.handle && world.displayDeletes==1);
    scene.update(knife,705,2);scene.update(knife,810,2);scene.reset();
    CHECK(!scene.ready && world.displayDeletes==2);
    scene.collect();
    CHECK(!scene.copy && world.displayDeletes==3);
    scene.update(knife,820,2);scene.update(knife,930,2);
    CHECK(scene.job.handle);
    scene.update(withoutPreset[0],950,2);scene.collect();
    CHECK(!scene.wanted && !scene.copy && !scene.job.handle && world.displayDeletes==4);
    for (auto tool:withoutPreset) {
        scene.update(tool,1000,2);scene.update(tool,1100,2);
        CHECK(!scene.job.handle && !scene.copy && !scene.ready);
    }
}
inline void merchantScreen() {
    checkCaption();
    displays();
    Storefront store;
    world.serviceList=world.heap+0x90000;
    const auto base=world.serviceList;
    put(image+0x74f8ae8,base);put(base+0x170,base+0x500);
    Counter trader{0x8cc272ba,dealer,street,98316,133899};
    put(base+0x299,BYTE{1}); CHECK(!store.request(trader));
    put(base+0x299,BYTE{}); CHECK(store.request(trader));
    Controls keysNow{};Menu menu;
    Offer knife{id(9),model(0xA17B7528),{},0,40},gun{id(10),model(0xA4C51AAE),{},2,585};
    Offer duke{id(11),model(0x63701876),{},0,515},bushcraft{id(12),model(0x8D6185FC),{},0,80},
          shocker{id(13),model(0xF591E1D5),{},0,210};
    knife.retail=315;gun.retail=2825;duke.retail=1050;bushcraft.retail=225;shocker.retail=600;
    menu.replace({duke,bushcraft,shocker},walletCap-210);
    const auto partial=store.lines(menu,true,2,2);
    CHECK(!partial[1].enabled && partial[2].enabled && partial[3].enabled && menu.index==1);
    keysNow.pressed.down=true;
    menu.navigate(keysNow);CHECK(menu.index==2);
    menu.navigate(keysNow);CHECK(menu.index==1);
    keysNow.pressed={};
    menu.replace({duke,bushcraft,shocker},walletCap-79);
    CHECK(!menu.selectable() && !menu.accept(keysNow,true));
    menu.close(keysNow);keysNow={};
    // Two sales left, three offers in native inventory order. Both the
    // knife and the shocker must be reachable without switching groups.
    menu.replace({duke,bushcraft,shocker});
    store.deal={5,30};
    CHECK(store.render<MockText>(menu,true,2,2,1000) && store.focused());
    CHECK(store.rows.size()==5 && store.rows[0].description=="Waffen verkaufen · 2/2");
    CHECK(!store.rows[0].enabled && !store.rows[1].enabled && store.rows[1].description=="+30 % auf Schrotflinten");
    CHECK(store.rows[2].description=="Duke 1922 verkaufen - $515" && store.rows[2].enabled);
    CHECK(store.rows[3].description.ends_with("verkaufen - $80") && store.rows[3].enabled);
    CHECK(store.rows[4].description.ends_with("verkaufen - $210") && store.rows[4].enabled);
    CHECK(world.lookX && world.lookY);
    keysNow.pressed.down=true;
    for (size_t j:{1u,2u,0u}) {
        menu.navigate(keysNow);
        CHECK(store.render<MockText>(menu,true,2,2,1100) && store.focused() && !menu.canAccept);
        CHECK(menu.index==j && store.selected==static_cast<int>(j)+2);
    }
    keysNow.pressed.down=false;keysNow.pressed.up=true;menu.navigate(keysNow);
    CHECK(menu.items[menu.index]==shocker);
    menu.replace({knife,gun,shocker,duke});
    store.deal={};
    CHECK(store.render<MockText>(menu,true,1,2,1200) && store.focused());
    CHECK(menu.items[menu.index]==shocker && store.selected==3 && store.rows.size()==5);
    CHECK(store.rows[2].description=="Girardi Super400 verkaufen - $585");
    menu.replace({knife});
    CHECK(store.render<MockText>(menu,true,2,3,1300) && store.focused());
    CHECK(store.rows[0].description=="Waffen verkaufen · 2/3" && !store.rows[0].enabled);
    CHECK(store.rows[1].description=="Survivalmesser verkaufen - $40");
    CHECK(store.lines(menu,false,2,3)[1].description=="Sell Survival Knife - $40");
    menu.items[0].paid=true;
    CHECK(store.lines(menu,true,2,3)[1].description=="Survivalmesser abgeben - bereits bezahlt");
    menu.items[0].paid=false;
    store.deal={11,30};
    CHECK(store.lines(menu,true,2,3)[1].description=="+30 % auf Klingen");
    store.deal={};
    menu.replace({});
    CHECK(menu.items.empty());
    CHECK(store.render<MockText>(menu,true,3,3,1400) && store.focused());
    CHECK(!store.rows[1].enabled && store.rows[1].description.find("Keine")!=std::string::npos);
    put(base+0x299,BYTE{});CHECK(!store.focused());
    put(base+0x299,BYTE{1});
    store.restore();CHECK(!get<BYTE>(base+0x299) && blocked()==7);
    world.lookX=world.lookY=false;
    std::puts("Retail UI OK: one vertical list, no purchase, prices, preview lights and display lifetime.");
}
}
