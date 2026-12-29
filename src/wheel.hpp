#pragma once
#include "showcase.hpp"

namespace trade {
// The same managed literal constructor used for weapon-store descriptions.
// Keep the original localized title alive while the quick-select widget
// displays a multiline version. No global replacement of weapon labels.
inline constexpr Signature wheelChecks[]={
    {0x17593E0,{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x38}},
    {0x3756E28,{0x48,0x85,0xFF,0x74,0x0C,0x31,0xC9,0x48,0x89,0xFA,0xE8,0x49,0xB3,0x86,0x01,0x89}}
};
// HUD::_GET_COLOR_FROM_NAME reads 20-byte rows with one RGBA per theme.
// The game's text formatter expects a palette key in ~HC_0x...~, not RGB.
inline constexpr Signature paletteChecks[]={
    {0x47E780,{0x48,0x8B,0x05,0x69,0xA3,0x07,0x07,0xC3,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC}},
    {0x22FD8A0,{0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x80,0x79,0x10,0x00,0x44,0x0F,0xB7,0x59,0x20}},
    {0x22FD951,{0x4C,0x8B,0x41,0x18,0x45,0x85,0xD2,0x45,0x89,0xD2,0x4F,0x8D,0x14,0x92,0x0F,0x99}}
};
struct WheelPalette {
    struct Color { BYTE r,g,b,a; };
    struct Row { U32 key; Color themes[4]; };
    static_assert(sizeof(Row)==20);
    U32 name{},category{},white{},gold{};
    static WheelPalette read() {
        if (!matches(paletteChecks)) return {};
        const auto hud=get<Addr>(image+0x74f8af0);
        if (!plausible(hud,0x54)) return {};
        const auto theme=get<U32>(hud+0x50);
        const auto entries=get<Addr>(hud+0x28);
        const auto count=get<WORD>(hud+0x30);
        if (theme>=4 || !count || count>8192) return {};
        std::vector<Row> colors(count);
        if (!readBytes(entries,colors.data(),count*sizeof(Row)) ||
            get<Addr>(hud+0x28)!=entries || get<WORD>(hud+0x30)!=count) return {};
        auto nearest=[&](int r,int g,int b) {
            U32 key{};
            int best=64*64;
            for (const auto& row:colors) {
                const auto c=row.themes[theme];
                if (!row.key || row.key==UINT32_MAX || c.a<240) continue;
                const int dr=c.r-r,dg=c.g-g,db=c.b-b;
                const int distance=dr*dr+dg*dg+db*db;
                if (distance<best) {best=distance;key=row.key;}
            }
            return key;
        };
        return {nearest(38,247,219),nearest(171,171,171),nearest(255,255,255),nearest(240,202,105)};
    }
    static std::string tint(U32 key,const std::string& text) {
        if (!key) return text;
        char code[20]{};
        std::snprintf(code,sizeof(code),"~HC_0x%08x~",key);
        return code+text+"~s~";
    }
};
struct WheelBridge {
    using Ref=Strong;
    static Addr context() {return VmContext::current().block;}
    static std::string label(U32 key) {return Retail::label(key);}
    static bool valid(const Heap& heap,Addr ui) {
        if (!heap.has(ui,0x1c8)) return false;
        const auto type=get<Addr>(ui)&0x00ffffffffffffffULL;
        const auto program=get<Addr>(type+80);
        return get<U32>(type+24)==0x9010666B && get<U32>(type+28)==0x62C7 &&
            get<U32>(program+16)==0x08D17348 && get<Addr>(program+48)+0x62C7*136==type;
    }
    static void literal(Addr field,const std::string& line) {
        U64 flags{};
        using Build=void(*)(Addr,U32,U32,const char*,const U64*,Addr);
        reinterpret_cast<Build>(image+0x17593E0)(field,0,0,line.c_str(),&flags,0);
    }
    static void changed(Addr field) {api.read(n::notifyWheel,0xAAE9639C,field);}
};
inline std::string wheelValue(const Offer& o,msg::Text tr) {
    auto label=tr.format(msg::WheelValue,{{"price",dollars(o.price,tr)}});
    if (o.bonus) label=tr.format(msg::WheelSpecial,{{"value",label},{"rate",std::to_string(o.bonus)}});
    return label;
}
template<class Bridge=WheelBridge>
struct WheelCaption {
    typename Bridge::Ref root{},original{};
    Addr token{};
    U32 category{},hash{},index{},legendary{};
    bool pickup{};
    std::string value;
    static bool weaponSlot(U32 key) {
        return key==0x23185C9D || key==0xCFC61056 || key==0x7690A28F || key==0x15345A58;
    }
    static Addr textToken(Addr ui) {return get<Addr>(get<Addr>(ui+0x78)+24);}
    template<class T> static void set(Addr field,T v) {
        std::memcpy(reinterpret_cast<void*>(field),&v,sizeof(v));
        Bridge::changed(field);
    }
    void clear() {
        if (!root) return;
        const auto ctx=Bridge::context(),ui=root.resolve(ctx),saved=original.resolve(ctx);
        const auto heap=Heap::current();
        // Selection changes can already have replaced both fields. Restore
        // only our own literal and never a preceding weapon's old slot.
        if (Bridge::valid(heap,ui) && token && textToken(ui)==token) {
            if (saved && heap.has(saved,32)) set(ui+0x78,saved);
            if (!get<U32>(ui+0x6c) && get<U32>(ui+0xfc)==index) set(ui+0x6c,category);
        }
        original.release();root.release();*this={};
    }
    bool show(Addr ui,const Offer& item,msg::Text tr) {
        const auto heap=Heap::current();
        const auto ctx=Bridge::context();
        if (!ctx || !Bridge::valid(heap,ui) || !item.item) {clear();return false;}
        const auto selected=get<U32>(ui+0xfc);
        const auto line=wheelValue(item,tr);
        if (root && root.resolve(ctx)==ui && selected==index && hash==item.item->hash && legendary==item.legendary && pickup==item.pickup && value==line &&
            token && textToken(ui)==token && !get<U32>(ui+0x6c)) return true;
        clear();
        const auto slot=get<U32>(ui+0x6c);
        const auto old=get<Addr>(ui+0x78);
        if (!weaponSlot(slot) || selected>=8 || !heap.has(old,32) ||
            get<U32>((get<Addr>(old)&0x00ffffffffffffffULL)+24)!=0xA37B6922) return false;
        const auto group=Bridge::label(slot);
        if (group.empty() || !root.keep(ui)) return false;
        if (!original.keep(old)) {root.release();return false;}
        category=slot;index=selected;hash=item.item->hash;legendary=item.legendary;value=line;pickup=item.pickup;
        const auto colors=WheelPalette::read();
        const auto titleColor=legendary ? colors.gold : pickup ? colors.white : colors.name;
        // Keep the wheel's own title style. The native formatter reads
        // FontSize in HUD units. ~s~ resets just the colour, ~fo~ ends
        // the size override. At 1440p the old 24-unit override rendered
        // "Nahkampfwaffe" 88 px wide vs 200 px in the original (54 units).
        const auto text=WheelPalette::tint(titleColor,Retail::name(item,tr))+
                        "\n~fo|FontSize=54~"+WheelPalette::tint(colors.category,group)+
                        "\n"+line+"~fo~";
        Bridge::literal(ui+0x78,text);
        const auto next=root.resolve(ctx);
        if (!Bridge::valid(Heap::current(),next) || get<Addr>(next+0x78)==original.resolve(ctx)) {
            clear();return false;
        }
        token=textToken(next);
        if (!token) {
            const auto saved=original.resolve(ctx);
            if (saved) set(next+0x78,saved);
            clear();return false;
        }
        set(next+0x6c,0u);
        Bridge::changed(next+0x78);
        api.report("TradeIn: wheel centre %08X, slot %08X, colours %08X/%08X, %s.",
                   hash,category,titleColor,colors.category,value.c_str());
        return true;
    }
};
} // namespace trade
