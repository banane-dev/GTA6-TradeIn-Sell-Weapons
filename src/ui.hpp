#pragma once
#include "runtime.hpp"

namespace trade {
// ViceHook 0.3.4 forwards its own keyboard events even when the game is
// blocked. Only remember controls used in the dialogue.
struct Buttons {
    bool open{},up{},down{},accept{},back{},buy{};
    bool any() const { return open || up || down || accept || back || buy; }
};
inline std::array<bool,256> keys{};
inline void keyboard(DWORD key,WORD,BYTE,BOOL,BOOL alt,BOOL repeated,BOOL released) {
    if (repeated && !released) return;
    switch (key) {
        case 'X': case 'V': case VK_UP: case VK_DOWN: case VK_RETURN: case VK_BACK: case VK_ESCAPE:
            keys[key]=!alt && !released;break;
    }
}
struct Controls {
    Buttons down{},pressed{};
    bool draining{},armed{},leftTrigger{},padOpen{};
    void update(bool focus) {
        if (!focus) {keys={};*this={};return;}
        Pad state{};
        const WORD b=api.pad(&state) ? state.buttons : 0;
        leftTrigger=state.lt>30;
        padOpen=(b&0x4000)!=0; // XInput X. 0x0040 was the left stick click.
        Buttons key{keys['X'] || keys['V'],keys[VK_UP],keys[VK_DOWN],keys[VK_RETURN],keys[VK_BACK] || keys[VK_ESCAPE]};
        const Buttons now{key.open || padOpen,key.up || (b&1) || state.ly>18000,key.down || (b&2) || state.ly<-18000,
                          key.accept || (b&0x1000),key.back || (b&0x2000),
                          (b&0x8000)!=0};
        pressed={now.open && !down.open,now.up && !down.up,now.down && !down.down,
                 now.accept && !down.accept,now.back && !down.back,now.buy && !down.buy};
        down=now;
        if (draining) {
            api.block(3);
            draining=now.any();
            pressed={};
        }
        if (!armed) {armed=!now.any();pressed={};}
    }
};
enum class Info { none, failed, fullWallet, complete, review, unavailable };
struct Menu {
    bool open{},canAccept{};
    size_t index{};
    std::vector<Offer> items;
    U64 refresh{},until{};
    int earned{},cash{};
    Info message{};
    void notify(Info info,U64 now) {message=info;until=now+3200;}
    void close(Controls& c) {
        if (open) c.draining=true;
        open=false;canAccept=false;index=0;items.clear();refresh=0;
    }
    bool selectable() const {return index<items.size() && items[index].fits(cash);}
    void move(bool up) {
        for (size_t j=0;j<items.size();++j) {
            index=(index+(up ? items.size()-1 : 1))%items.size();
            if (selectable()) break;
        }
    }
    void replace(std::vector<Offer> rows,int balance=0) {
        if (rows==items && cash==balance) return;
        cash=balance;
        const auto previous=items.empty() ? Guid{} : items[index].guid;
        items=std::move(rows);
        index=items.empty() ? 0 : std::min(index,items.size()-1);
        for (size_t j=0;j<items.size();++j) if (items[j].guid==previous) index=j;
        if (!selectable()) move(false);
        canAccept=false;
    }
    void navigate(const Controls& c) {
        if (items.empty()) return;
        if (c.pressed.up || c.pressed.down) {
            if (c.pressed.up!=c.pressed.down) {
                move(c.pressed.up);
                message=Info::none;
            }
            canAccept=false;
        }
    }
    // A press is only for the item shown in the previous frame. Do not
    // queue a press through navigation, an offer change or a focus switch.
    bool accept(const Controls& c,bool visible) {
        const bool valid=visible && selectable() && c.armed && !c.draining &&
            !c.pressed.up && !c.pressed.down &&
            !c.down.buy && !c.down.back;
        const bool sale=valid && canAccept && c.pressed.accept;
        canAccept=visible && selectable() && c.armed && !c.down.accept;
        return sale;
    }
};
inline std::string dollars(int value,msg::Text tr) {
    auto s=std::to_string(value);
    for (size_t i=s.size(); i>3; i-=3) s.insert(i-3,1,tr.thousands());
    return "$"+s;
}
inline std::string remainingTime(int wait,msg::Text tr) {
    const int minutes=(wait+59)/60;
    const auto h=std::to_string(minutes/60);
    auto m=std::to_string(minutes%60);
    if (minutes<60) return tr.format(msg::Minutes,{{"m",m}});
    if (!(minutes%60)) return tr.format(msg::Hours,{{"h",h}});
    if (m.size()==1) m.insert(0,1,'0');
    return tr.format(msg::HoursMinutes,{{"h",h},{"m",m}});
}
inline std::string duration(int wait,msg::Text tr) {
    return tr.format(msg::Wait,{{"time",remainingTime(wait,tr)}});
}
} // namespace trade
