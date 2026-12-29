#pragma once
#include "app.hpp"
#include "mock.hpp"
#include <fstream>
#include <cstdlib>

namespace fixture {
using namespace trade;
inline int checks{};
inline void require(bool valid,const char* text,int line) {
    ++checks;
    if (!valid) {std::fprintf(stderr,"FAILED at L%d: %s\n",line,text);std::exit(2);}
}
#define CHECK(...) require(static_cast<bool>((__VA_ARGS__)),#__VA_ARGS__,__LINE__)

inline void log(const char* line,bool) {std::puts(line);}
inline Guid id(U32 index) {return Guid{{index,777,888,999}};}
inline const Entity hero{1234,3456},dealer{1451,1962};
inline const Point street{111.0f,999.7f,25.5f},other{320.f,1200.f,25.0f};
constexpr U32 K17=0x5875B5DC,Nipper=0xA0F6D6A7,Hind=0x01B42DD9;
constexpr U32 counterId=0x6B8CA88F;
constexpr int today=1700000000;
inline std::array<U64,4> replyBuffer{};
template<class T> U64* result(T data) {
    static_assert(sizeof(T)<=sizeof(replyBuffer));
    replyBuffer={};
    std::memcpy(replyBuffer.data(),&data,sizeof(data));return replyBuffer.data();
}
inline Record item(U32 i,U32 hash,Guid parent,U32 slot,U32 children=0) {
    Record r{};r.guid=id(i);r.hash=hash;r.parent=parent;r.slot=slot;r.count=1;r.fitted=1;
    r.children=children;return r;
}
template<class T> void put(Addr where,const T& value) {
    std::memcpy(reinterpret_cast<void*>(where),&value,sizeof(value));
}
struct World {
    bool lookX{},lookY{};
    float heading{.43f},pitch{-.13f};
    int viewWrites{};
    bool otherCamera{},keepWeapon{};
    int displayDeletes{},selected{};
    Point displayAt{};
    Point displayRotation{};
    bool noCarry{},wheelLocked{},tradeLocked{};
    U32 transactionStatus{};
    Addr serviceList{};
    bool deferList{};
    std::vector<Entry> queuedRows;
    std::array<std::string,32> prompts{};
    std::vector<std::string> overlay;
    Addr merchant{},config{},purchaseRow{};
    bool focusing{},unavailableSlot{},buyDisabled{},tradeEnabled{};
    int extra{},attached{},detached{},listOpens{};
    std::string actionTitle;
    int pressed{};
    bool quiet() const {
        return overlay.empty() && actionTitle.empty() && std::all_of(prompts.begin(),prompts.end(),[](auto& s){return s.empty();});
    }
    bool shows(const std::string& str) const {
        if (actionTitle.find(str)!=std::string::npos) return true;
        for (auto& s:overlay) if (s.find(str)!=std::string::npos) return true;
        for (auto& s:prompts) if (s.find(str)!=std::string::npos) return true;
        return false;
    }
    Addr heap{},host{},ui{},store{},program{},type{},actor{},data{};
    bool inShop{},away{},mission{},denied{},failParent{},malformed{},switching{},clockOn{};
    bool replaced{},unavailable{},strip{},rejectHint{},rejectRemoval{};
    Point pos=street,marker=street;
    int clock=today,pays{},removals{},amount=200,requests{},notices{},added{},removed{},pin=80;
    U32 category=0x5869864A,flags=1;
    std::string hintTitle,hintBody;
    U32 who=n::jason,byIndex{},tag{},location=counterId,owned=600;
    U32 wheelModel{},wheelSlot{};
    Guid lastRemoved{};
    std::vector<Record> inventory;
    bool exists(Guid g) const {
        return std::any_of(inventory.begin(),inventory.end(),[&](const Record& r){return r.guid==g;});
    }
    void add(U32 i,U32 hash,bool special=false,bool modded=false) {
        const auto m=model(hash);
        CHECK(m && m->base && (!modded || m->count));
        inventory.push_back(item(i,hash,id(3),weaponSlot,1));
        inventory.push_back(item(i+1,special ? variants[10].hash : m->base,id(i),m->slot,modded ? 1 : 0));
        if (modded) {
            const auto part=upgrades[m->first];
            inventory.push_back(item(i+2,part.hash,id(i+1),part.slot));
        }
    }
    void fill() {
        inventory.clear();
        inventory.push_back(item(2,characterItem,id(1),0xD07C7F8D,1));
        inventory.push_back(item(3,lockerItem,id(2),lockerSlot,6));
        add(100,Nipper);add(200,K17,false,true);add(300,Hind);
        add(400,0xF6F083A9);add(500,K17,true);add(600,Hind);
    }
    void select(U32 slot,U32 i,U32 hash) {
        put(ui+0xfc,slot);
        const auto c=heap+0x8000+slot*0x300;
        const auto tile=c+0x100;
        data=c+0x200;
        put(c+8,ui);put(c+0x10,data);put(c+0x18,tile);put(tile+8,slot);
        put(tile+0x18,BYTE{1});put(data+0x18,hash);put(data+0x1c,id(i));
    }
    void prepare() {
        // Read/write mock memory only. No executable pages, real game or loader.
        image=ptr(VirtualAlloc(nullptr,imageSize,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        CHECK(image);
        heap=image+0x200000;
        put(image,WORD{IMAGE_DOS_SIGNATURE});put(image+0x3c,U32{0x80});
        IMAGE_NT_HEADERS64 pe{};pe.Signature=IMAGE_NT_SIGNATURE;pe.FileHeader.TimeDateStamp=buildStamp;
        pe.FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64;pe.OptionalHeader.Magic=IMAGE_NT_OPTIONAL_HDR64_MAGIC;
        pe.OptionalHeader.SizeOfImage=imageSize;put(image+0x80,pe);
        put(image+0xabce178,heap);
        put(image+0xab3cd80,UINT32_MAX);
        store=heap+0x100;program=heap+0x1400;type=heap+0x60000;
        put(store,type);put(store+0x38,heap+0x480);
        put(store+0x40,counterId);put(store+0x44,BYTE{1});put(store+0x46,BYTE{1});put(store+0x50,dealer);
        put(type+0x1c,0x476u);put(type+0x50,program);put(program+0x10,0xE47A9882u);
        put(program+0x28,1169u);put(program+0xf8,677597u);put(program+0x30,type-0x88*0x476);
        // Focused pawn dealer before Y. Layout and action keys observed on 1.0.2.1.
        merchant=heap+0x18000;config=merchant+0x200;purchaseRow=merchant+0x400;
        const auto typed=[&](Addr obj,U32 index) {
            const auto cls=get<Addr>(program+0x30)+index*0x88;
            put(obj,cls);put(cls+0x1c,index);put(cls+0x50,program);
        };
        const auto list=config+0x80,array=list+0x80;
        typed(merchant,0x35f);typed(config,0x15f);typed(purchaseRow,0x435);
        put(merchant+0x58,config);put(merchant+0x60,98316);put(merchant+0x64,0x4907u);
        put(merchant+0x68,dealer);put(config+0x1c,0x8CC272BAu);put(config+8,list);
        put(list+8,array);put(list+0x10,1u);put(array+8,4u);put(array+0x28,purchaseRow);
        put(purchaseRow+8,133899);put(purchaseRow+0xc,0x63364687u);put(purchaseRow+0x10,0x04F9AB6Cu);
        host=heap+0x2000;actor=heap+0x2100;ui=heap+0x2400;
        const Addr channel=heap+0x2200;
        put(host+0x0c,WheelReader::quickSelect);put(host+0x10,heap+0x2280);
        put(host+0x18,BYTE{1});put(host+0x1c,4u);
        put(actor+0xb0,host);put(actor+0xc0,channel);put(actor+0xd8,ui);
        put(channel+8,WheelReader::quickSelect);put(channel+12,WheelReader::quickSelect);
        put(channel+0x10,heap+0x2300);put(ui+0x20,heap+0x3300);
        select(1,100,Nipper);fill();
    }
    U64* dispatch(U64 native,const U64* args,int argc) {
        ++requests;
        auto getKey=[&](int i){return get<Guid>(args[i]);};
        auto copyRecord=[&](int i,const Record& row) {
            put(args[i],row);return result(1);
        };
        switch(native) {
        case n::interactionTarget:
            CHECK(argc==4 && !args[2] && !args[3]);
            if (focusing) put(args[1],dealer);
            return result(focusing);
        case n::isPed:return result(args[0]==dealer.a && args[1]==dealer.b);
        case n::hasInteraction:return result(args[0]==98316);
        case n::hasAction:return result(args[0]==133899 || (extra && static_cast<int>(args[0])==extra));
        case n::findAction:
            CHECK(args[0]==98316);
            if (args[1]==0x63364687) return result(133899);
            CHECK(args[1]==0x7C4E820A);return result(unavailableSlot ? 7890 : extra);
        case n::disabledAction:
            if (args[0]==133899) return result(buyDisabled);
            CHECK(extra && static_cast<int>(args[0])==extra);
            return result(!tradeEnabled);
        case n::addAction:
            CHECK(!extra && !unavailableSlot && args[0]==98316 && args[1]==0x7C4E820A);
            extra=21234;tradeEnabled=true;++attached;return result(extra);
        case n::actionFlag:
            CHECK(args[0]==21234 && (args[1]==0x60AEF3C0 || args[1]==0xBF4E2F6A || args[1]==0x6FB9289D));
            return result(0);
        case n::actionOrder:CHECK(args[0]==21234 && args[1]==4);return result(0);
        case n::actionControl:
            if (args[0]==133899) return result(0x09A92B8Bu);
            CHECK(args[0]==21234);return result(0x26A18F47u);
        case n::openList:CHECK(argc==4 && !get<BYTE>(serviceList+0x299));++listOpens;put(serviceList+0x299,BYTE{1});return result(0);
        case n::closeList:CHECK(!argc && get<BYTE>(serviceList+0x299));put(serviceList+0x299,BYTE{});return result(0);
        case n::clearList:
            CHECK(!argc);
            if (deferList) queuedRows.clear();
            else put(serviceList+0x16c,2u);
            return result(0);
        case n::pickList:CHECK(argc==1);selected=static_cast<int>(args[0]);return result(0);
        case n::gameplayCamera:return result(!otherCamera);
        case n::relativeHeading:return result(heading);
        case n::relativePitch:return result(pitch);
        case n::setViewAngles:
            CHECK(argc==2 && !otherCamera);
            heading=std::bit_cast<float>(static_cast<U32>(args[0]));
            pitch=std::bit_cast<float>(static_cast<U32>(args[1]));
            ++viewWrites;return result(0);
        case n::blockControl:
            CHECK(argc==3 && !args[0] && args[2]==1);
            if (args[1]==n::lookHorizontal) lookX=true;
            if (args[1]==n::lookVertical) lookY=true;
            if (args[1]==0xAC4BD4F1) wheelLocked=true;
            if (args[1]==0x26A18F47) tradeLocked=true;
            return result(0);
        case n::disableAction:CHECK(args[0]==21234);tradeEnabled=false;return result(0);
        case n::deleteAction:
            CHECK(args[0]==21234 && extra==21234 && !unavailableSlot);
            actionTitle.clear();extra=0;tradeEnabled=false;++detached;return result(0);
        case n::beginPrompt:
            for (int i=1;i<32;++i) if (prompts[i].empty()) {prompts[i]="opening";return result(i);}
            CHECK(false);return nullptr;
        case n::actionPrompt:case n::modePrompt:case n::setEnabled:case n::typePrompt:
            CHECK(argc==2 && args[0]>0 && args[0]<32);return result(1);
        case n::endPrompt:case n::hasPrompt:return result(!prompts.at(args[0]).empty());
        case n::delPrompt:prompts.at(args[0]).clear();return result(0);
        case n::hitPrompt:return result(static_cast<int>(args[0])==pressed);
        case n::ped: return result(hero);
        case n::playerIndex:return result(0);
        case n::inv:return result(7);
        case n::language:return result(0x64cb58da);
        case n::persistent:return result(Entity{898,2});
        case n::identity:return result(who);
        case n::character:return result(byIndex);
        case n::epoch:return result(clock);
        case n::loading:case n::dead:case n::wanted:case n::cutscene:return result(0);
        case n::missionInventory:return result(mission);
        case n::switching:return result(switching);
        case n::visible:case n::exists:return result(1);
        case n::shop:CHECK(argc==3 && args[2]==0x669F81FA);return result(inShop);
        case n::shopKey:CHECK(argc==3 && args[2]==0x6F330D45);return result(location);
        case n::wheelLabel:
            CHECK(argc==3 && (args[2]==0x865DAADF || args[2]==0x0FF8DB28));
            return result(args[2]==0x865DAADF ? wheelModel : wheelSlot);
        case n::position:return result(args[0]==hero.a && away ? other : pos);
        case n::cam:case n::offset:return result(street);
        case n::angles:return result(Point{});
        case n::project: {
            const auto v=get<Point>(ptr(args));
            const auto depth=v.y-street.y;
            if (depth<=0.f) return result(0);
            put(args[2],.5f+(9.f/16.f)*(v.x-street.x)/depth);
            put(args[3],.5f-(v.z-street.z)/depth);return result(1);
        }
        case n::modelId:return result(0u);
        case n::showEntity:case n::missionProp:case n::gravity:case n::visibleProp:
        case n::freeze:case n::collision:CHECK(args[0]==10002);return result(1);
        case n::pose:
            CHECK(argc==8 && args[0]==10002 && args[7]==0xbf800000);
            displayAt=get<Point>(ptr(args+2));return result(0);
        case n::rotate:
            CHECK(argc==6 && args[0]==10002 && args[4]==2);
            displayRotation=get<Point>(ptr(args+2));return result(0);
        case n::dispose:CHECK(argc==1 && get<Entity>(args[0]).a==10002);++displayDeletes;return result(0);
        case n::owned:return result(getKey(1)==id(owned));
        case n::tagged:return result(args[0]==tag);
        case n::carrying:return result(!noCarry);
        case n::transactionState:return result(transactionStatus);
        case n::canDrop:return result(!denied && getKey(2)!=id(600));
        case n::record:
            for (const auto& r:inventory) if (r.guid==getKey(1)) {
                if (failParent && r.guid==id(3)) return result(0);
                return copyRecord(2,r);
            }
            return result(0);
        case n::lookup:
            for (const auto& r:inventory) if (r.hash==args[2] && r.slot==args[3] &&
                    (!getKey(1) || getKey(1)==r.parent)) {
                put(args[4],r.guid);return result(1);
            }
            return result(0);
        case n::child: {
            U64 k=0;
            for (const auto& r:inventory)
                if (r.parent==getKey(1) && k++==args[2]) {
                    if (malformed) return result(0);
                    return copyRecord(3,r);
                }
            return result(0);
        }
        case n::closestGroup: {
            CHECK(argc==4 && args[2]==std::bit_cast<U32>(40.f) && args[3]==0x3BCF3E4C);
            Point query{};
            std::memcpy(&query,args,16);
            if (!query.within(street,40.f)) return result(0);
            return result(strip && query.x<=street.x ? 440 : 441);
        }
        case n::attribute:CHECK(args[1]==0x0F22D5C9);return result(args[0]==441 ? category : 0xDEADBEEF);
        case n::groupFlags:CHECK(args[0]==441);return result(flags);
        case n::groupPos:CHECK(args[0]==441);return result(street);
        case n::groupPin:CHECK(args[0]==441 && static_cast<int>(args[1])==-1);return result(pin);
        case n::pinGroup:return result(replaced || static_cast<int>(args[0])!=pin ? 901 : 441);
        case n::pinPos:return result(marker);
        case n::addModifier:case n::removeModifier:
            CHECK(argc==2 && static_cast<int>(args[0])==pin && args[1]==0x282F621F);
            CHECK(!replaced && flags==1 && marker.within(street,40.f));
            if (native==n::addModifier) {
                CHECK(!clockOn);clockOn=true;++added;
            } else {
                if (rejectRemoval) return result(0);
                CHECK(clockOn);clockOn=false;++removed;
            }
            return result(1);
        default:CHECK(false);return nullptr;
        }
    }
};
inline World world;
inline U64* dispatch(U64 native,const U64* args,int argc) {return world.dispatch(native,args,argc);}
struct Sim:Game {
    static bool promptText(int handle,const char* text) {
        CHECK(!world.prompts.at(handle).empty());
        world.prompts[handle]=text;return true;
    }
    static void actionText(int handle,const char* text) {
        CHECK(handle==world.extra && handle==21234);
        world.actionTitle=text;
    }
    static Balance balance(const Player&) {return {9876,world.amount,123};}
    static bool remove(const Player& p,const Offer& offer,Addr purse) {
        CHECK(p.ped==hero && purse==9876 && offer.item && offer.guid);
        world.lastRemoved=offer.guid;
        ++world.removals;
        CHECK(world.exists(offer.guid) && offer.guid!=id(500) && offer.guid!=id(600));
        if (world.keepWeapon) return true;
        --world.inventory[1].children;
        std::erase_if(world.inventory,[&](const Record& r){
            return r.guid==offer.guid || std::any_of(offer.parts.begin(),offer.parts.end(),
                [&](const Part& part){return r.guid==part.guid;});
        });
        return true;
    }
    static bool credit(const Player&,Addr purse,int oldAmount,int price) {
        CHECK(purse==9876 && oldAmount==world.amount);
        ++world.pays;world.amount+=price;return true;
    }
    static int clockState(int id) {
        CHECK(id==world.pin);
        return world.unavailable ? -1 : (world.clockOn ? 1 : 0);
    }
    static bool hint(const char* title,const char* text) {
        ++world.notices;
        world.hintTitle=title;
        world.hintBody=text;
        return !world.rejectHint;
    }
};
} // namespace fixture
