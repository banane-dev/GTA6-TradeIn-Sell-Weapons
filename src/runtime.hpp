#pragma once
#include "image.hpp"
#include <cstdio>
#include <cwchar>
#include <cstring>
#include <string>

namespace trade {
namespace n {
constexpr U64 ped=0x6471F11FF69D8A77, exists=0xD1F0E9882BD42914, dead=0x7736AFC7CCE82124;
constexpr U64 loading=0x6F9A64F38E2B40A7, visible=0x0430B50DC8065BD9, switching=0xAD6886E212DF34E0,
              cutscene=0x5729033625EDA6F2, missionInventory=0xFDF92E7C584EED5A;
constexpr U64 playerIndex=0x26A8372BB81C7A4F, character=0x6BB683FC651CCE47, inv=0x5C09919CEC2DCB5D,
              persistent=0xC2AFEF69CD5E1C47, identity=0xE14D40F7F7B2B95D,
              position=0x6C660BB25792A0F9, shop=0x67D296BAB670D188, shopKey=0x6816C417B7191100,
              wanted=0xF6740262543ACD06, epoch=0xED1BC94D87027417, language=0x397CA033246E825A;
constexpr U64 lookup=0xE7A37576779202C1, record=0x3B546F7668FF1710, child=0xD4C7C4BB3265B7A0,
              owned=0xDF7F8024FCA558F1, tagged=0xA52A97A900A04A9F, carrying=0x2BD74AAD0D65E791,
              canDrop=0xC19A80D20BE2AE9D, transactionState=0x370F26D5ED02CF31;
constexpr U64 pinPos=0x684259FCDFE3CE68,
              addModifier=0x40E921D099D2C9B5, removeModifier=0xC2873E904FA62842,
              closestGroup=0x19AE747E17A5C889, attribute=0xD4D69ABE605E6C2A,
              groupPin=0x8292BC7DDD7DFB5C, pinGroup=0xF57F32D06A5B1F7F,
              groupFlags=0x9F423A432B425A7F, groupPos=0x46672075B8E14E2E;
constexpr U32 clockModifier=0x282F621F; // BLIP_MODIFIER_CLOCK
constexpr U64 required[]={ped,exists,dead,loading,visible,switching,cutscene,missionInventory,playerIndex,
    character,persistent,identity,inv,position,shop,shopKey,wanted,epoch,language,lookup,record,child,owned,tagged,carrying,
    canDrop,transactionState};
constexpr U64 mapModifiers[]={addModifier,removeModifier};
constexpr U64 mapping[]={pinPos,closestGroup,attribute,
    groupPin,pinGroup,groupFlags,groupPos};
constexpr U64 beginPrompt=0xA5AE6BE6FB06821B, typePrompt=0x6406DC4E0B5A3BAF,
    actionPrompt=0x6B5F7DA74ACAD48B, modePrompt=0x66888BE43399A986, endPrompt=0x5DD527460855D969,
    hitPrompt=0xE2C0533AD878339E, delPrompt=0xB2EC30A6FF121772, hasPrompt=0x22EA7656CB8B9604,
    setEnabled=0xC59CF2DE75F04B2F;
constexpr U64 prompts[]={beginPrompt,typePrompt,actionPrompt,modePrompt,endPrompt,hitPrompt,delPrompt,hasPrompt,setEnabled};
constexpr U64 interactionTarget=0x3CD0DB1EC11E0857, isPed=0xD225B15A307E896E,
              hasInteraction=0x930F936E10AE013E, findAction=0xE6BEECFBD2FD1986,
              hasAction=0xBF3072E0CFFAE89E, disabledAction=0x8BA5CC8DCA89ED52,
              addAction=0xA484B343073ABC02, deleteAction=0x00F6E2618E1D85F7,
              actionFlag=0x48226A6B6C29437C, actionOrder=0xD4F9C2B334B25C21,
              disableAction=0xE269CCAD7058F5EE, actionControl=0x53D9A003883D029E;
constexpr U64 counterUi[]={interactionTarget,isPed,hasInteraction,findAction,hasAction,disabledAction};
constexpr U64 actionUi[]={addAction,deleteAction,actionFlag,actionOrder,disableAction,actionControl};
constexpr U64 blockControl=0xF863094301664992, openList=0x99E3B31A96BBCDB7,
              clearList=0x868B9264EC2C9BAA, pickList=0x2C6E0E183E98C78F, closeList=0x147BAA06E0592E15;
constexpr U64 storefront[]={blockControl,openList,clearList,pickList,closeList};
constexpr U64 gameplayCamera=0xB7CB1BED799F158E, relativeHeading=0xFB7667553B540AC9,
              relativePitch=0x57FC07D866552144, setViewAngles=0x19A22EB794602C16;
constexpr U64 viewLock[]={gameplayCamera,relativeHeading,relativePitch,setViewAngles};
constexpr U64 itemLabel=0x23129158651A9EF0;
constexpr U64 wheelLabel=0x4406F5C340A186E4,notifyWheel=0x329EE9EE5730DA8C;
constexpr U32 lookHorizontal=0xA987235F,lookVertical=0xD2047988;
constexpr U64 makeDisplay=0x369B62E9F091CA37, pose=0x53E25C7ADC65CCAE, rotate=0x0121BBE16337CEB2,
              showEntity=0x37B27ED0E86B4B03, dispose=0x78DD3D9C6CE6EBD9,
              collision=0xF6BAC47309907DF6, freeze=0x294E68AB82610485,
              cam=0x13D4BE90ACAD1FDA, angles=0x7A22D9359FD97A42, project=0x3374F13934AF2850,
              modelId=0x6DEF2C9A2589560C, dimensions=0x2FAB58182347222A, offset=0x4F1ED7B7E7660CD7,
              gravity=0x5EF7C058F31248D7, missionProp=0xF7D1A79123E63D77, visibleProp=0x805BFB3500369134;
constexpr U64 showcase[]={makeDisplay,pose,rotate,showEntity,dispose,collision,freeze,cam,angles,
    project,modelId,dimensions,offset,gravity,missionProp,visibleProp};
constexpr U32 browseSlot=0x63364687, secondSlot=0x7C4E820A;
constexpr U32 contextX=0xE3BF959B, accept=0xC7B5340A, cancel=0x156F7119;
constexpr U32 jason=0x072B3FF4,lucia=0xD058819F;
}
struct Pad {
    WORD buttons;
    BYTE lt,rt;
    SHORT lx,ly,rx,ry;
};
static_assert(sizeof(Pad)==12);
struct Hook {
    using Keyboard=void(*)(DWORD,WORD,BYTE,BOOL,BOOL,BOOL,BOOL);
    void (*listen)(Keyboard){};
    void (*unlisten)(Keyboard){};
    void (*reg)(HMODULE,void(*)()){};
    void (*unreg)(HMODULE){};
    void (*wait)(DWORD){};
    void (*log)(const char*){};
    U32 (*build)(){};
    void* (*image)(){};
    BOOL (*available)(U64){};
    void (*init)(U64){};
    void (*push)(U64){};
    U64* (*call)(){};
    BOOL (*inView)(){};
    BOOL (*pad)(Pad*){};
    void (*block)(U32){};
    int (*hudCreate)(const char*,U32){};
    BOOL (*hudShown)(int){};
    BOOL (*hudPressed)(int){};
    void (*hudDelete)(int){};
    void (*draw)(const char*,float,float,float,U32,int){};
    bool directPrompts=true;
    bool managedPrompts() const {return hudCreate && hudShown && hudPressed && hudDelete;}

    template<class T> static bool load(HMODULE dll,const char* name,T& fn) {
        auto address=GetProcAddress(dll,name);
        static_assert(sizeof(address)==sizeof(fn));
        std::memcpy(&fn,&address,sizeof(fn));
        return fn!=nullptr;
    }
    bool bind() {
        auto dll=GetModuleHandleW(L"ViceHook.dll");
        if (!dll) return false;
        load(dll,"hudPromptFor",hudCreate);
        load(dll,"hudPromptShown",hudShown);
        load(dll,"hudPromptPressed",hudPressed);
        load(dll,"hudPromptDelete",hudDelete);
        load(dll,"drawText",draw);
        return load(dll,"scriptRegister",reg) && load(dll,"scriptUnregister",unreg) &&
            load(dll,"keyboardHandlerRegister",listen) && load(dll,"keyboardHandlerUnregister",unlisten) &&
            load(dll,"scriptWait",wait) && load(dll,"logLine",log) &&
            load(dll,"getGameVersion",build) && load(dll,"getGameBase",image) &&
            load(dll,"nativeExists",available) && load(dll,"nativeInit",init) &&
            load(dll,"nativePush64",push) && load(dll,"nativeCall",call) &&
            load(dll,"gameInView",inView) && load(dll,"blockGameInput",block) &&
            load(dll,"getPadState",pad);
    }
    template<size_t N> bool supports(const U64 (&ids)[N]) const {
        for (auto v:ids) if (!available(v)) return false;
        return true;
    }
    template<class T=U32,class... A> T read(U64 id,A... args) const {
        init(id);
        (push(static_cast<U64>(args)),...);
        const auto cells=call();
        if (!cells) throw id;
        T value{};
        std::memcpy(&value,cells,sizeof(T));
        return value;
    }
    template<class... A> bool yes(U64 id,A... args) const {return (read(id,args...)&255)!=0;}
    template<class... A> void report(const char* fmt,A... args) const {
        char buf[230]{};
        std::snprintf(buf,sizeof(buf),fmt,args...);
        log(buf);
    }
};
inline Hook api;
inline HMODULE module;
inline Addr image;
template<class T> Addr ptr(T* data) {return reinterpret_cast<Addr>(data);}
inline int multiplierPercent(const wchar_t* text) {
    // Decimal point and comma work regardless of Windows' regional settings.
    if (*text<L'0' || *text>L'9') return 300;
    int units=0;
    while (*text>=L'0' && *text<=L'9') {
        units=units*10+(*text++-L'0');
        if (units>20) return 300;
    }
    int percent=units*100;
    if (*text==L'.' || *text==L',') {
        ++text;
        if (*text<L'0' || *text>L'9') return 300;
        percent+=10*(*text++-L'0');
        if (*text>=L'0' && *text<=L'9') percent+=*text++-L'0';
    }
    return !*text && percent>=10 && percent<=2000 ? percent : 300;
}
inline Settings readSettings(const wchar_t* file) {
    Settings cfg;
    auto number=[&](const wchar_t* name,int fallback,int low,int high) {
        wchar_t value[32]{};
        GetPrivateProfileStringW(L"TradeIn",name,L"",value,32,file);
        wchar_t* end{};
        const long v=std::wcstol(value,&end,10);
        return *value && end && !*end && v>=low && v<=high ? static_cast<int>(v) : fallback;
    };
    cfg.limit=number(L"SalesPerShop",2,1,10);
    cfg.hours=number(L"WindowHours",24,1,72);
    cfg.wheel=number(L"WheelPrice",1,0,1)!=0;
    cfg.markers=number(L"MapMarkers",1,0,1)!=0;
    cfg.debug=number(L"Diagnostics",0,0,1)!=0;
    auto& p=cfg.pricing;
    p.sellLegendary=number(L"SellLegendaryWeapons",0,0,1)!=0;
    wchar_t factor[32]{};
    const auto len=GetPrivateProfileStringW(L"TradeIn",L"LegendaryMultiplier",L"3.0",factor,32,file);
    if (len<31) p.legendaryPercent=multiplierPercent(factor);
    p.base=number(L"BasePercent",p.base,1,99);
    p.parts=number(L"PartsPercent",p.parts,0,100);
    p.finishes=number(L"FinishPercent",p.finishes,0,100);
    p.maximum=number(L"MaxPercent",p.maximum,1,99);
    p.rounding=number(L"RoundTo",p.rounding,1,100);
    p.bonusHours=number(L"BonusHours",p.bonusHours,1,168);
    p.bonusChance=number(L"BonusChance",p.bonusChance,0,100);
    p.bonusMin=number(L"BonusMinPercent",p.bonusMin,1,200);
    p.bonusMax=number(L"BonusMaxPercent",p.bonusMax,1,200);
    if (p.bonusMin>p.bonusMax) std::swap(p.bonusMin,p.bonusMax);
    p.bonusStep=number(L"BonusStepPercent",p.bonusStep,1,200);
    cfg.language.read(file,L"TradeIn");
    return cfg;
}
inline Settings settings() {
    const auto path=modhost::ini(L"TradeIn");
    return path.empty() ? Settings{} : readSettings(path.c_str());
}
inline bool paused() {
    return get<BYTE>(image+0xabbe2e0) || get<BYTE>(image+0xabbe2e1) || get<BYTE>(image+0x7446278);
}
inline bool playable(Entity ped) {
    return ped && !api.yes(n::loading) && !api.yes(n::switching) && api.yes(n::visible) &&
        !api.yes(n::cutscene) && !api.yes(n::missionInventory) &&
        api.yes(n::exists,ped.a,ped.b) && !api.yes(n::dead,ped.a,ped.b,1);
}
} // namespace trade
