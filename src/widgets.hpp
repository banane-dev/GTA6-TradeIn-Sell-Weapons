#pragma once
#include "engine.hpp"
#include "ui.hpp"

namespace trade {
inline constexpr Signature actionChecks[]={
    {0x45112C0,{0x56,0x48,0x83,0xEC,0x20,0x89,0xCE,0x48,0x89,0xD1,0xE8,0x41,0x3D,0xB4,0xFD,0x89}},
    {0x20F48D0,{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x38,0x48,0x89,0xD3,0xE8,0x4F,0x03,0x8F}},
    {0x20F4930,{0x48,0x89,0xD9,0xE8,0xB8,0xBE,0xE4,0x03,0x4C,0x8D,0x74,0x24,0x20,0x48,0x89,0xDA}},
    {0x186DB90,{0x56,0x57,0x48,0x83,0xEC,0x28,0x89,0xD7,0xE8,0x93,0x96,0x77,0xFF,0x31,0xF6,0x48}},
    {0x16F7D10,{0x56,0x57,0x48,0x83,0xEC,0x28,0x89,0xD7,0xE8,0x13,0xF5,0x8E,0xFF,0x31,0xF6,0x48}}
};
inline constexpr Signature pinChecks[]={
    {0x15446D0,{0x56,0x48,0x83,0xEC,0x20,0x89,0xCE,0xE8,0x64,0x44,0x98,0x03,0xE8,0x5F,0x61,0x6D}},
};
inline constexpr Signature appendChecks[]={
    {0x2A56E30,{0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x38,0x8B,0x69,0x44,0x89}},
};
inline constexpr Signature removeChecks[]={
    {0x2A57DA0,{0x56,0x57,0x48,0x83,0xEC,0x28,0x44,0x8B,0x41,0x44,0x4D,0x85,0xC0,0x74,0x61,0x4C}}
};
inline constexpr Signature hintChecks[]={
    {0x44F2520,{0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x28,0x48,0x8D,0x41,0x08,0x48,0x8D,0x74}},
    {0x1390610,{0x48,0x8B,0x05,0x99,0x43,0xA9,0x08,0xC3,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC}},
    {0x4F97130,{0xBA,0x10,0x00,0x00,0x00,0xE9,0x36,0x50,0xE0,0xFF,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC}},
    {0x23C0400,{0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x60,0x4D,0x8B,0x48,0x20,0x48}},
    {0x58B8960,{0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x50,0xC5,0xF8,0x29,0x74,0x24,0x40}},
    {0x58E5090,{0x48,0x89,0xC8,0x48,0x8D,0x15,0xB6,0x44,0x8E,0x00,0x48,0x89,0x10,0xC7,0x40,0x08}},
    {0x0C1B970,{0x56,0x57,0x48,0x83,0xEC,0x28,0x48,0x89,0xCE,0x48,0x89,0xD1,0xBA,0xFF,0xFF,0xFF}},
    {0x1CA1CD0,{0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x38,0x4C,0x89,0xC6,0x45,0x8B,0x40,0x34,0x89}}
};
inline constexpr Signature promptChecks[]={
    {0x0004B40,{0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x28,0x8B,0x69,0x1C,0x48}},
    {0x4D9DAB0,{0x48,0x8B,0x01,0xFF,0x49,0x10,0x75,0x2A,0x49,0xB8,0x00,0x00,0x00,0x00,0xFF,0xFF}},
    {0x29E8D30,{0x56,0x48,0x83,0xEC,0x20,0xE8,0x36,0x38,0xED,0xFD,0x48,0x85,0xC0,0x74,0x1B,0x4C}},
    {0x0508D30,{0x48,0x85,0xC9,0x74,0x12,0x4D,0x85,0xC0,0x75,0x05,0xE9,0x81,0x01,0x00,0x00,0x4C}},
};
// The lock pair also guards inventory changes and the service list. Only
// the two prompt text functions and the prompt natives can be substituted.
inline bool selectPrompts() {
    api.directPrompts=true;
    for (size_t i=0;i<std::size(promptChecks);++i) {
        const auto& f=promptChecks[i];
        if (matchesOne(f)) continue;
        if (i<2) {
            api.report("TradeIn: shared game lock mismatch at +%X. Disabled before inventory access.",f.offset);
            return false;
        }
        api.report("TradeIn: prompt text unavailable at +%X.",f.offset);
        api.directPrompts=false;
    }
    for (auto id:n::prompts) if (!api.available(id)) {
        api.report("TradeIn: prompt native %016llX unavailable.",id);
        api.directPrompts=false;
    }
    if (api.directPrompts) return true;
    if (!api.draw) {
        api.log("TradeIn: no safe prompt or text renderer. Disabled.");
        return false;
    }
    api.log(api.managedPrompts() ? "TradeIn: using host HUD prompts and overlay text." :
                                  "TradeIn: using overlay text and the usual keyboard and pad controls.");
    return true;
}

// All direct interaction and help prompts use the game's own HUD manager.
struct Widgets {
    static void lock() {reinterpret_cast<void(*)(Addr)>(image+0x4b40)(image+0xaad44e0);}
    static void unlock() {reinterpret_cast<void(*)(Addr)>(image+0x4d9dab0)(image+0xaad44e0);}
    // VI_SET_INTERACT_OPTION_TEXT after its managed string conversion.
    // The game copies the literal into its own action queue under this lock.
    static void actionText(int handle,const char* text) {
        lock();
        __try {
            reinterpret_cast<void(*)(int,const char*)>(image+0x20f48d0)(handle,text);
        } __finally {unlock();}
    }
    // BLIP_ADD_MODIFIER succeeds even for an existing modifier. Only claim
    // the clock when it was demonstrably absent on this exact handle.
    static int readClock(Addr object,int id) {
        if (id<=0 || !plausible(object,0x150) || get<int>(object+0x140)!=id) return -1;
        const auto count=get<U32>(object+0x44);
        U32 styles[64];
        if (!count || count>std::size(styles) ||
            !readBytes(get<Addr>(object+0x48),styles,count*sizeof(U32))) return -1;
        return std::find(styles,styles+count,n::clockModifier)!=styles+count ? 1 : 0;
    }
    static int clockState(int id) {
        int state=-1;
        lock();
        __try {
            state=readClock(reinterpret_cast<Addr(*)(int)>(image+0x15446d0)(id),id);
        } __finally {unlock();}
        return state;
    }
    // ViceHook 0.3.4 predates hudHint. Use its type-7 message layout for
    // this build. The game owns the queued text, timing and placement.
    static int postHint(const char* title,const char* text) {
        const auto manager=reinterpret_cast<Addr(*)()>(image+0x1390610)();
        if (!plausible(manager,0x1450) || !get<Addr>(manager+0x1448)) return 0;
        const auto msg=reinterpret_cast<BYTE*(*)(size_t)>(image+0x4f97130)(0xf8);
        if (!msg) return 0;
        Addr source{};
        reinterpret_cast<void(*)(BYTE*,int,Addr*,Addr)>(image+0x58b8960)(msg,7,&source,0);
        *reinterpret_cast<Addr*>(msg)=image+0x61c9710;
        *reinterpret_cast<Addr*>(msg+0x10)=image+0x61c97c8;
        std::memset(msg+0x58,0,0x20);
        for (int i=0x78;i<0xf8;i+=16)
            reinterpret_cast<void(*)(BYTE*)>(image+0x58e5090)(msg+i);
        const auto assign=reinterpret_cast<void(*)(BYTE*,const char*)>(image+0xc1b970);
        assign(msg+0x60,title);
        assign(msg+0x70,text);
        *reinterpret_cast<U32*>(msg+0x34)=0xF77A5ECE;
        std::memset(msg+0x38,0,12);
        *reinterpret_cast<U32*>(msg+0x48)=7;
        *reinterpret_cast<float*>(msg+0x4c)=7.f;
        return reinterpret_cast<int(*)(Addr,int,BYTE*)>(image+0x1ca1cd0)(manager,7,msg);
    }
    static bool hint(const char* title,const char* text) {
        int result=0;
        lock();
        __try {result=postHint(title,text);}
        __finally {unlock();}
        return result>0;
    }
    static bool promptText(int handle,const char* text) {
        bool ok=false;
        lock();
        __try {
            const auto obj=reinterpret_cast<Addr(*)(int)>(image+0x29e8d30)(handle);
            if (plausible(obj,32)) {
                reinterpret_cast<void(*)(Addr,U32,const char*)>(image+0x508d30)(obj,0,text);
                ok=true;
            }
        } __finally {unlock();}
        return ok;
    }
};
struct Prompt {
    explicit Prompt(int line=0):row(line) {}
    int row{};
    int handle{};
    U32 action{};
    std::string label;
    bool enabled{};
    bool managed{};
    bool valid() const {return handle && (managed ? api.hudShown(handle)!=FALSE : api.yes(n::hasPrompt,handle));}
    bool pressed() const {
        return action && enabled && valid() && (managed ? api.hudPressed(handle)!=FALSE : api.yes(n::hitPrompt,handle));
    }
    void clear() {
        if (managed && handle) api.hudDelete(handle);
        else if (valid()) api.read(n::delPrompt,handle);
        *this=Prompt(row);
    }
    void drawLabel() const {
        if (handle || label.empty() || !api.draw) return;
        const char* key=!enabled ? "" : action==n::contextX ? "[X / V]  " :
                        action==n::accept ? "[A / Enter]  " : action==n::cancel ? "[B / Esc]  " : "";
        api.draw((key+label).c_str(),.955f,.88f-.033f*row,.021f,enabled ? 0xffffffffu : 0xccccccffu,2);
    }
    bool showHost(const std::string& value,U32 button,bool interactive) {
        // The script's existing input edge checks still govern the menu.
        // Only enabled buttons own a prompt. Plain text must never bind a key.
        if (action!=button || label!=value || enabled!=interactive) {
            clear();
            action=button;
            enabled=interactive;
            label=value;
            if (button && enabled && api.managedPrompts()) {
                handle=api.hudCreate(value.c_str(),button);
                managed=handle!=0;
            }
        } else if (handle && !valid()) {
            // Some bridges return a handle but cannot show it. Allow one
            // frame, then keep the text fallback until the prompt changes.
            api.hudDelete(handle);
            handle=0;
            managed=false;
        }
        drawLabel();
        return handle || api.draw;
    }
    template<class Bridge>
    bool show(Bridge& bridge,const std::string& value,U32 button=0,bool interactive=true) {
        if (value.empty() || value.size()>255) {clear();return false;}
        if (!api.directPrompts) return showHost(value,button,interactive);
        if (button!=action || !valid()) clear();
        const bool begin=!handle;
        if (begin) {
            handle=api.read<int>(n::beginPrompt);
            if (!handle) return false;
            action=button;
            api.read(n::typePrompt,handle,7);
            api.read(n::typePrompt,handle,17);
            // Informational rows have no input binding. Leave the wheel's
            // normal Drop / Stats / Modify actions completely alone.
            if (button) api.read(n::actionPrompt,handle,button);
            api.read(n::modePrompt,handle,0);
        }
        const bool ok=label==value || bridge.promptText(handle,value.c_str());
        if (begin) api.read(n::endPrompt,handle);
        if (!ok || !valid()) {clear();return false;}
        if (begin || enabled!=interactive) api.read(n::setEnabled,handle,interactive);
        label=value;
        enabled=interactive;
        return true;
    }
};
// The secondary "browse" slot uses the controller's X button. Install our
// own option on this merchant's existing interaction, without the game's
// shopping callback. Never take over an occupied slot (e.g. dual leads).
struct MerchantAction {
    int parent{},primary{},handle{};
    bool enabled{};
    std::string label;
    bool owns() const {
        return handle && api.yes(n::hasInteraction,parent) && api.yes(n::hasAction,handle) &&
            api.read<int>(n::findAction,parent,n::secondSlot)==handle &&
            api.read<int>(n::findAction,parent,n::browseSlot)==primary;
    }
    void clear() {
        if (owns()) api.read(n::deleteAction,handle);
        *this={};
    }
    enum class Mode { standard, attached, occupied };
    template<class Bridge>
    Mode sync(Bridge& bridge,const Counter& seller,const std::string& value,bool allow) {
        if (parent!=seller.prompt || primary!=seller.browse || !owns() || enabled!=allow) clear();
        if (!handle) {
            if (api.read<int>(n::findAction,seller.prompt,n::secondSlot)) return Mode::occupied;
            parent=seller.prompt;
            primary=seller.browse;
            handle=api.read<int>(n::addAction,parent,n::secondSlot);
            if (!owns()) { *this={};return Mode::standard; }
            // Same action modifiers and ordering as the dealer's 39A8D and 4F562.
            for (U32 flag:{0x60AEF3C0u,0xBF4E2F6Au,0x6FB9289Du}) api.read(n::actionFlag,handle,flag);
            // The interaction stack displays higher priorities first.
            // Keep the existing purchase action (5) above trade-in (4).
            api.read(n::actionOrder,handle,4);
            enabled=allow;
            api.report("TradeIn: merchant option %d, control %08X, enabled=%d.",handle,
                       api.read(n::actionControl,handle),enabled);
        }
        if (label!=value) {
            bridge.actionText(handle,value.c_str());
            label=value;
        }
        // The dealer may refresh its own prompt stack while LT stays down.
        if (!allow && !api.yes(n::disabledAction,handle)) api.read(n::disableAction,handle);
        return Mode::attached;
    }
};
} // namespace trade
