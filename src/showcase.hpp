#pragma once
#include "inventory.hpp"
#include <intrin.h>

namespace trade {
// Retail 1.0.2.1, the two VM strong-handle functions and the shop's
// asynchronous world-item constructor. None of these take a player GUID.
inline constexpr Signature displayChecks[]={
    {0x381A110,{0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xEC,0x38,0x48,0x89,0xD7}},
    {0x205D410,{0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x83,0xEC,0x28,0x83,0x39,0x00}},
    {0x4A803B0,{0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xEC,0xB0,0x00,0x00,0x00,0x83,0x79}}
};

// Match the shop's display recipes (Shared 1A3D0B) and known extra presets.
// Improvised weapons with no verified preset must never use another prop.
inline U32 displayRecipe(U32 weapon) {
    switch (weapon) {
        case 0x1F1A340Cu: return 0x712AC488u;
        case 0x25DCBACCu: return 0x523C8DC6u;
        case 0x8A545EC9u: return 0x656E540Bu;
        case 0x98E79C22u: return 0x4F7B3770u;
        case 0x9C7767FEu: return 0x85E99ABEu;
        case 0xD39BACD9u: return 0xF49EE9D4u;
        case 0xD5B28DE0u: return 0xCFCA330Bu;
        case 0xED6E6008u: return 0x75828886u;
        case 0xF591E1D5u: return 0xA8DD9075u;
        case 0x01B42DD9u: return 0xDB9665D3u;
        case 0x13A8DC79u: return 0x41614431u;
        case 0x1CDD313Eu: return 0x98AE91C3u;
        case 0x1FEF3CBDu: return 0x48F1A820u;
        case 0x218CBD7Du: return 0x2BCFB20Au;
        case 0x241C85A2u: return 0x09C23E69u;
        case 0x298D4E30u: return 0xAE11DBA5u;
        case 0x29E48687u: return 0xFE3A3574u;
        case 0x29EB8AE0u: return 0x120DD084u;
        case 0x2E40179Cu: return 0x09BAC92Du;
        case 0x2F824957u: return 0x85C04711u;
        case 0x304358EDu: return 0xCC57D712u;
        case 0x362C337Eu: return 0x56942DEDu;
        case 0x3A7F4DE1u: return 0xE6FF6BE3u;
        case 0x3B209582u: return 0xB457DDECu;
        case 0x3DB03763u: return 0xAE75AEDBu;
        case 0x3DEF9F33u: return 0x1229C973u;
        case 0x40C2BFB8u: return 0xEE6E6E53u;
        case 0x42A2194Au: return 0xEFCA4C63u;
        case 0x4969611Cu: return 0x213D04F1u;
        case 0x5694B416u: return 0xF454B5BAu;
        case 0x5875B5DCu: return 0x25DF60B3u;
        case 0x58A6DAA2u: return 0xCC9303CCu;
        case 0x5DD5E66Du: return 0xBA1880BAu;
        case 0x5EA6E528u: return 0x974CE4E8u;
        case 0x62315124u: return 0xA99DEB62u;
        case 0x63701876u: return 0x6AD6A697u;
        case 0x63900E61u: return 0x0B5A2363u;
        case 0x6B992EEEu: return 0xD3B62165u;
        case 0x6EE185ACu: return 0x3E1D1CF3u;
        case 0x7115D13Au: return 0x087C514Fu;
        case 0x73C0E6BDu: return 0xDE2EDBBDu;
        case 0x77080F3Eu: return 0x43A642C7u;
        case 0x78F78BADu: return 0x24DE69E6u;
        case 0x796A1F2Au: return 0x2E6B942Du;
        case 0x817F229Bu: return 0x742AB553u;
        case 0x8A47693Cu: return 0xA50658FCu;
        case 0x8D6185FCu: return 0x60B1DEFEu;
        case 0x9A605B86u: return 0xE079F2A8u;
        case 0x9B877501u: return 0x10A512DCu;
        case 0x9FCAD864u: return 0xF54DC2EAu;
        case 0xA0F6D6A7u: return 0xF98C69FCu;
        case 0xA17B7528u: return 0x2E6B55B2u;
        case 0xA4C51AAEu: return 0x43530BB0u;
        case 0xA856495Au: return 0x820E9921u;
        case 0xA96D4140u: return 0x985D9D85u;
        case 0xACBF3E81u: return 0x57F5ACD1u;
        case 0xB0942FB7u: return 0x4D962BB7u;
        case 0xB371B958u: return 0xC8F6B31Du;
        case 0xB46F4EFEu: return 0x80C910BEu;
        case 0xBB98E9A9u: return 0xE374E2B9u;
        case 0xC4E9D4EDu: return 0xD5ED826Du;
        case 0xCECD88ABu: return 0xA6DC2F7Fu;
        case 0xCF339C0Du: return 0xEC59ED87u;
        case 0xD1882243u: return 0x636719B7u;
        case 0xD20C3144u: return 0xB5717120u;
        case 0xDD26FA33u: return 0xF00DD5F0u;
        case 0xE685E32Fu: return 0x5F99671Cu;
        case 0xE9578D10u: return 0xAD58B854u;
        case 0xEC26DA4Au: return 0xD30911F6u;
        case 0xEDDA1BF8u: return 0x7599E894u;
        case 0xF238661Cu: return 0x097F53ADu;
        case 0xF2FB85F4u: return 0xBE776F6Au;
        case 0xF6A49C8Cu: return 0xEC2190DDu;
        case 0xF6F083A9u: return 0xB5F1F0BFu;
        default:return 0;
    }
}

struct VmContext {
    Addr block{},program{};
    static VmContext current() {
        // VODKA redirects the game's TLS access. Decode its slot displacement
        // only after checking both the instruction and the TLS read stub.
        const auto call=image+0x381A126;
        if (get<BYTE>(call)!=0xE8) return {};
        const auto stub=call+5+get<int>(call+1);
        constexpr BYTE op[]={0x65,0x48,0x8B,0x14,0x25,0x58,0,0,0,0x48,0x8D,0x92};
        BYTE start[sizeof(op)]{};
        if (!readBytes(stub,start,sizeof(start)) || std::memcmp(start,op,sizeof(op)) ||
            get<BYTE>(stub+16)!=0xc3) return {};
        const auto offset=get<U32>(stub+12);
        if (offset>1024 || (offset&7)) return {};
        const auto block=get<Addr>(__readgsqword(0x58)+offset);
        const auto context=get<Addr>(block+0x1478),vt=get<Addr>(context);
        if (vt-image>=imageSize) return {};
        auto fn=get<Addr>(vt+0x20);
        if (fn-image>=imageSize) return {};
        auto program=reinterpret_cast<Addr(*)(Addr)>(fn)(context);
        if (!plausible(program,0x278)) return {};
        return {block,program};
    }
    static U32 tokenIn(Addr program) {
        if (!program) return 0;
        const auto table=get<Addr>(program+0x148);
        const auto count=get<U32>(program+0x144);
        if (!count || count>256 || !plausible(table,count*24)) return 0;
        for (U32 j=0;j<count;++j) {
            const auto row=table+24*j, library=get<Addr>(row);
            if (get<U32>(library+16)!=0x48391B87) continue;
            const auto first=get<U32>(row+16),end=get<U32>(row+20);
            constexpr U32 index=0x436;
            if (first>=end || end-first<=index || end>0x100000 || get<U32>(library+40)<=index) continue;
            const auto type=get<Addr>(library+48)+index*136;
            if (get<Addr>(type+80)==library && get<U32>(type+28)==index &&
                get<U64>(type+16)==0x425FEA071C340970 && get<U32>(type+24)==0xC52FDC78)
                return first+index;
        }
        return 0;
    }
    U32 token() const {
        const auto local=tokenIn(program);
        return (local || !program) ? local : tokenIn(get<Addr>(program+0x270));
    }
};

// A task can move while the shop streams a model. Only release its handle
// after completion, including when the shopper has already left the screen.
struct Strong {
    U64 cells[4]{};
    explicit operator bool() const { return static_cast<U32>(cells[0])!=0; }
    bool keep(Addr managed) {
        // The script runtime has a separate allocator for async tasks.
        // A completed task is not necessarily in a UI generation.
        if (*this || !managed || (managed&7)) return false;
        std::array<U64,8> record{};
        if (!readBytes(managed,&record,sizeof(record)) || !record[0]) return false;
        reinterpret_cast<void(*)(U64*,Addr)>(image+0x381A110)(cells,managed);
        return bool(*this);
    }
    Addr resolve(Addr block) const {
        if (!block || !*this) return 0;
        const auto pool=get<Addr>(block+0x1470);
        const auto slots=get<Addr>(pool+0x1610);
        const auto stride=get<U32>(pool+0x161c);
        if (stride<8 || stride>1024 || !slots) return 0;
        const auto ref=get<Addr>(slots+((cells[0]>>4)&0xffffff)*stride)&0x00ffffffffffffffULL;
        return plausible(ref,0x40) && !(ref&7) && get<Addr>(ref) ? ref : 0;
    }
    void release() {
        if (*this) reinterpret_cast<void(*)(U64*)>(image+0x205D410)(cells);
        *this={};
    }
};

struct Display {
    Entity entity{};
    U32 weapon{};
    explicit operator bool() const {return entity && weapon;}
    bool operator==(const Display&) const = default;
};
struct DisplayTask {
    Strong handle{};
    U32 requested{};
    static std::array<U64,18> settings(U32 recipe,Point at) {
        std::array<U64,18> data{};
        data[2]=static_cast<U64>(recipe)<<32; // +14, preassembled store display
        at.unused=0;
        std::memcpy(&data[8],&at,sizeof(at));
        data[12]=1ULL<<32; // +64, display mode. No actor, grant, inventory or pickup action.
        return data;
    }
    bool launch(U32 hash,Point at) {
        const auto recipe=displayRecipe(hash);
        if (!at.valid() || !recipe || handle) return false;
        const auto token=VmContext::current().token();
        if (!token) { api.log("TradeIn: no matching shop display task type.");return false; }
        api.init(n::makeDisplay);
        for (auto v:settings(recipe,at)) api.push(v);
        api.push(0);api.push(token);
        auto result=api.call();
        const auto task=result ? result[0] : 0;
        if (!task || !handle.keep(task)) {
            api.report("TradeIn: display task rejected, returned=%d alignment=%u status=%u.",
                       task!=0,static_cast<U32>(task&7),get<BYTE>(task+0x12));
            return false;
        }
        requested=hash;
        api.report("TradeIn: display requested %08X recipe=%08X type=%u.",hash,recipe,token);
        return true;
    }
    Display poll() {
        if (!handle) return {};
        const auto task=handle.resolve(VmContext::current().block);
        if (!task || get<BYTE>(task+0x12)!=5) return {};
        const auto value=get<Addr>(task+0x20) ? Entity{} : get<Entity>(task+0x28);
        handle.release();
        return {value,requested};
    }
};

// A display is a temporary prop without a pickup, collision or inventory
// owner. Never move an existing shop or player entity. The selection can
// change while the engine is preparing a previous prop.
struct Framing {
    Point centre{};
    float span{},height{},yaw{},tilt{};
    static Framing measure(U32 weapon,Point lo,Point hi) {
        const auto m=model(weapon);
        const float x=hi.x-lo.x,y=hi.y-lo.y,z=hi.z-lo.z;
        if (!(x>0 && y>0 && z>0 && x<3 && y<3 && z<3)) {
            const bool knife=m && m->category==2;
            return {{},m && m->category==1 ? .85f : .26f,.13f,0.f,knife ? 1.12f : -.08f};
        }
        Framing f{{(lo.x+hi.x)*.5f,(lo.y+hi.y)*.5f,(lo.z+hi.z)*.5f}};
        if (z>std::max(x,y)*1.12f) {
            f.tilt=1.15f;f.span=z;f.height=.41f*z+x;
            f.yaw=x>y ? .16f : -.33f;
        } else {
            f.tilt=-.09f;
            f.span=std::max(x,y);
            f.height=z+.1f*f.span;
            f.yaw=y>x ? -1.57f : 0.f;
        }
        return f;
    }
};
struct Lens {
    Point eye{},right{},up{},forward{},rot{};
    float scaleX{},scaleY{};
    static std::array<U64,2> pack(Point point) {
        point.unused=0;
        return std::bit_cast<std::array<U64,2>>(point);
    }
    Point point(float depth,float u,float v) const {
        return {eye.x+depth*(forward.x+u*right.x+v*up.x),
                eye.y+depth*(forward.y+u*right.y+v*up.y),
                eye.z+depth*(forward.z+u*right.z+v*up.z)};
    }
    static bool project(Point at,float& x,float& y) {
        alignas(16) float sx[4]{},sy[4]{};
        const auto pos=pack(at);
        if (!api.yes(n::project,pos[0],pos[1],ptr(sx),ptr(sy))) return false;
        x=sx[0];y=sy[0];
        return std::isfinite(x+y);
    }
    bool read() {
        eye=api.read<Point>(n::cam);
        rot=api.read<Point>(n::angles,2);
        if (!eye.valid() || !(std::abs(rot.z)<7.f && std::abs(rot.x)<1.58f)) return false;
        const float s=std::sin(rot.z),c=std::cos(rot.z),p=std::sin(rot.x),v=std::cos(rot.x);
        right={c,s,0};up={s*p,-c*p,v};forward={-s*v,c*v,p};
        // Measure the actual projection. No hardcoded aspect ratio or FOV.
        float x{},y{};
        if (!project(point(1.f,.12f,.12f),x,y)) return false;
        scaleX=(x-.5f)/.12f; scaleY=(.5f-y)/.12f;
        return scaleX>.1f && scaleX<3.f && scaleY>.1f && scaleY<3.f;
    }
    Point placement(const Framing& f,size_t rows) const {
        // The native counter list is anchored to the centre of the HUD. Use
        // screen height for both axes so the preview follows the text on wide screens.
        constexpr float headerY=483.f/1440.f, rowPitch=1.f/27.f;
        const auto lastY=headerY+rowPitch*static_cast<float>(std::max<size_t>(rows,1)-1);
        const auto depth=std::clamp(scaleY*std::max(f.span/.267f,f.height/.165f),.32f,2.10f);
        const auto halfWidth=.5f*f.span*scaleX/depth;
        const auto halfHeight=.5f*f.height*scaleY/depth;
        // Centre compact models under the price line. At the depth limit a
        // long gun can be wider, so keep its stock to the right of the selector.
        const auto x=.5f+std::max(.252f*scaleX/scaleY,.095f*scaleX/scaleY+halfWidth);
        const auto y=lastY+.033f+std::max(.0825f,halfHeight);
        return point(depth,(std::min(x,.96f-halfWidth)-.5f)/scaleX,
                     (.5f-std::min(y,.91f-halfHeight))/scaleY);
    }
    Point previewRotation(const Framing& f) const {
        // Tip the visible face up into the permanent shop lighting. Script
        // ticks and rendered frames need not match, so never pulse a frame light.
        // Convert camera-space pitch * model yaw * tilt to the native ZXY
        // order. Some models run along Y, so changing X alone tips the muzzle.
        const float pitch=std::clamp(rot.x-.48f,-.79f,-.21f);
        const float s=std::sin(pitch),c=std::cos(pitch);
        const float sy=std::sin(f.yaw),cy=std::cos(f.yaw);
        return {std::asin(s*cy),f.tilt-std::atan2(s*sy,c),
                rot.z-.12f+std::atan2(sy,c*cy)};
    }
};
template<class Loader=DisplayTask>
struct Showcase {
    Loader job{};
    Display copy{};
    Framing frame{};
    U32 wanted{},failed{};
    bool ready{};
    U64 changed{},sample{};
    static bool exists(Entity e) {return e && api.yes(n::exists,e.a,e.b);}
    void discard() {
        Entity e=copy.entity;
        if (exists(e)) {
            api.read(n::showEntity,e.a,e.b,0);
            api.read(n::dispose,ptr(&e));
        }
        copy={};ready=false;sample=0;
    }
    void reset() {discard();wanted=failed=0;changed=0;}
    void collect() {
        const auto result=job.poll();
        if (!result.weapon) return;
        const auto e=result.entity;
        if (!exists(e)) {
            failed=result.weapon;
            api.report("TradeIn: no display object for %08X.",result.weapon);
            return;
        }
        copy=result;
        if (wanted!=copy.weapon) {discard();return;}
        api.read(n::missionProp,e.a,e.b,1,0);
        api.read(n::collision,e.a,e.b,0,0,0);
        api.read(n::gravity,e.a,e.b,0);
        api.read(n::freeze,e.a,e.b,1);
        alignas(16) Point lo{},hi{};
        const auto key=api.read<U64>(n::modelId,e.a,e.b);
        if (key) api.read(n::dimensions,key,ptr(&lo),ptr(&hi));
        frame=Framing::measure(wanted,lo,hi);
        api.report("TradeIn: model %08X size=%.3f %.3f %.3f.",wanted,hi.x-lo.x,hi.y-lo.y,hi.z-lo.z);
    }
    // Keep off-centre models aligned with the selected offer.
    void place(Point at,Point rotation) {
        const auto e=copy.entity;
        const auto angles=Lens::pack(rotation);
        api.read(n::rotate,e.a,e.b,angles[0],angles[1],2,0);
        const auto shift=Lens::pack(frame.centre);
        const auto origin=api.read<Point>(n::position,e.a,e.b,0);
        const auto pivot=api.read<Point>(n::offset,e.a,e.b,shift[0],shift[1]);
        if (origin.within(pivot,1.35f)) {
            at.x-=pivot.x-origin.x;at.y-=pivot.y-origin.y;at.z-=pivot.z-origin.z;
        }
        const auto pos=Lens::pack(at);
        api.read(n::pose,e.a,e.b,pos[0],pos[1],0,0,1,std::bit_cast<U32>(-1.f));
        if (!ready) {
            api.read(n::showEntity,e.a,e.b,1);
            ready=true;
        }
    }
    void update(U32 weapon,U64 now,size_t rows) {
        if (weapon && !displayRecipe(weapon)) {reset();return;}
        if (weapon!=wanted) {
            discard();wanted=weapon;failed=0;changed=now;
        }
        if (!wanted || failed==wanted || job.handle || now-changed<90) return;
        Lens lens;
        if (!lens.read()) {
            if (ready) {api.read(n::showEntity,copy.entity.a,copy.entity.b,0);ready=false;}
            if (now>sample) {api.log("TradeIn: awaiting gameplay camera.");sample=now+4000;}
            return;
        }
        if (!copy) {
            auto staging=lens.eye;
            staging.z-=80.f;
            if (!job.launch(wanted,staging)) failed=wanted;
            return;
        }
        if (copy.weapon!=wanted || !exists(copy.entity)) {discard();failed=wanted;return;}
        const auto e=copy.entity;
        if (!ready) sample=now+250;
        const auto centre=lens.placement(frame,rows);
        place(centre,lens.previewRotation(frame));
        if (sample && now>=sample) {
            float x{},y{};
            const auto shift=Lens::pack(frame.centre);
            const auto actual=api.read<Point>(n::offset,e.a,e.b,shift[0],shift[1]);
            const bool projected=Lens::project(actual,x,y);
            const bool visible=api.yes(n::visibleProp,e.a,e.b);
            api.report("TradeIn: display %08X visible=%d projected=%d centre=%.3f/%.3f ambient.",wanted,visible,projected,x,y);
            sample=0;
        }
    }
};
} // namespace trade
