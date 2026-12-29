#pragma once
#include "engine.hpp"
#include <string_view>

namespace trade {
// 1.0.2.1: the same lock, lookup, flat UTF-8 entry and allocator as the
// native text resolver. Resolve the visible card *before* opening the map.
// ViceHook's story script stops running while the map is open.
inline constexpr Signature cardChecks[]={
    {0x4B40,{0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x28,0x8B,0x69,0x1C,0x48}},
    {0x4D9DAB0,{0x48,0x8B,0x01,0xFF,0x49,0x10,0x75,0x2A,0x49,0xB8,0x00,0x00,0x00,0x00,0xFF,0xFF}},
    {0x375D281,{0x57,0x53,0x48,0x83,0xEC,0x40,0x45,0x31,0xC9,0x31,0xF6,0xE8,0x3F,0xAE,0xFF,0xFF}},
    {0x3756770,{0x48,0x8B,0x41,0x08,0xC5,0xF8,0x57,0xC0,0x49,0x89,0x40,0x18,0xC4,0xC1,0x78,0x11}},
    {0x4D9C140,{0x48,0x89,0xC8,0x48,0x89,0xD1,0x48,0x89,0xC2,0xE9,0x12,0x00,0x00,0x00,0xCC,0xCC}},
    {0x3756740,{0x56,0x57,0x48,0x83,0xEC,0x28,0x48,0x89,0xCE,0x48,0x8B,0x49,0x08,0x89,0xD7,0xE8}}
};
inline constexpr Signature textResolverChecks[]={
    {0x37580D0,{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x78}},
};
// Two map functions also serve other plugins. Only recognise a forwarding
// entry for the specific plugin that shares this function. Calls stay on
// the game's public entry points. Never invoke or change the relay.
using MapOwner=bool(*)(Addr,const wchar_t*);
inline bool mapModuleOwns(Addr target,const wchar_t* name) {
    const auto mod=GetModuleHandleW(name);
    MEMORY_BASIC_INFORMATION area{};
    return mod && VirtualQuery(reinterpret_cast<const void*>(target),&area,sizeof(area)) &&
           area.AllocationBase==mod && area.Type==MEM_IMAGE && area.State==MEM_COMMIT &&
           (area.Protect==PAGE_EXECUTE_READ || area.Protect==PAGE_EXECUTE_WRITECOPY);
}
inline bool mapForwarder(const Signature& check,const wchar_t* plugin,MapOwner owns) {
    const auto entry=image+check.offset;
    BYTE actual[sizeof(check.bytes)]{};
    if (!readBytes(entry,actual,sizeof(actual)) || actual[0]!=0xe9 ||
        std::memcmp(actual+5,check.bytes+5,sizeof(actual)-5)) return false;
    std::int32_t displacement{};
    std::memcpy(&displacement,actual+1,sizeof(displacement));
    const auto relay=entry+5+displacement;
    constexpr BYTE indirect[]={0xff,0x25,0,0,0,0};
    BYTE code[sizeof(indirect)]{};
    if (!readBytes(relay,code,sizeof(code)) || std::memcmp(code,indirect,sizeof(code)))
        return false;
    const auto target=get<Addr>(relay+sizeof(code));
    return target && owns(target,plugin);
}
struct MapCard {
    enum class Provider { none, game, switchboard };
    // Switchboard WhatUp forwards all regular dictionary lookups.
    static Provider provider(MapOwner owns=mapModuleOwns) {
        if (!matches(cardChecks)) return Provider::none;
        if (matches(textResolverChecks)) return Provider::game;
        return mapForwarder(textResolverChecks[0],L"Switchboard.asi",owns) ? Provider::switchboard : Provider::none;
    }
    // The title uses the location ID. Append "_desc" to that same game
    // name using the engine's incremental Jenkins label convention.
    static constexpr U32 description(U32 group) {
        U32 h=group*0x3FFF8001u;
        h=(h^(h>>11)^(h>>22))*0x38E38E39u;
        for (char c:std::string_view("_desc")) {
            h=(h+static_cast<U32>(c))*1025u;
            h^=h>>6;
        }
        h*=9u;
        return (h^(h>>11))*32769u;
    }
    // The resource owns its UTF-8 text. Its virtual destructor releases it
    // with the game's allocator. Never give it a pointer into this ASI.
    // Keep an unmodified copy with the game string, so hot reload and daily
    // changes reuse the same storage and never append a second bonus.
    struct Text {
        char displayed[768];
        U64 tag;
        Addr owner;
        U32 key;
        char original[512];
    };
    static_assert(offsetof(Text,displayed)==0);
    static constexpr U64 marker=0x3150414D4E494454ULL;
    static constexpr U32 noDescription=0x55342BE3; // Rusty Willis Jr. Hunting Supplies
    enum class Result { skip, same, updated, restored };
    static bool writable(Addr address,size_t bytes) {
        MEMORY_BASIC_INFORMATION area{};
        return plausible(address,bytes) && VirtualQuery(reinterpret_cast<void*>(address),&area,sizeof(area)) &&
               area.State==MEM_COMMIT && area.Protect==PAGE_READWRITE &&
               ptr(area.BaseAddress)+area.RegionSize>=address+bytes;
    }
    static Addr lookup(U32 key) {
        U64 dictionary=0xFFFFFFFF00000000ULL;
        using Resolve=Addr(*)(U64*,U32,bool,Addr);
        return reinterpret_cast<Resolve>(image+textResolverChecks[0].offset)(&dictionary,key,false,0);
    }
    static Addr allocate(size_t size) {
        return reinterpret_cast<Addr(*)(size_t,size_t)>(image+0x4D9C140)(alignof(Text),size);
    }
    using Allocator=Addr(*)(size_t);
    static Result write(Addr object,U32 key,bool title,const char* offer,char (&name)[192],Allocator alloc) {
        if (!object || (object&7) || get<Addr>(object)!=image+0x6501A20 || !writable(object,16))
            return Result::skip;
        const auto address=get<Addr>(object+8);
        if (!address || !plausible(address,1)) return Result::skip;
        const bool ours=!(address&7) && get<U64>(address+offsetof(Text,tag))==marker &&
                        get<Addr>(address+offsetof(Text,owner))==object &&
                        get<U32>(address+offsetof(Text,key))==key;
        Text data{};
        if (ours) {
            if (!writable(address,sizeof(data)) || !readBytes(address,&data,sizeof(data)) ||
                !std::memchr(data.original,0,sizeof(data.original)) || !data.original[0]) return Result::skip;
        } else {
            if (!offer[0]) return Result::same;
            size_t i=0;
            for (;i<sizeof(data.original);++i) {
                if (!readBytes(address+i,data.original+i,1)) return Result::skip;
                if (!data.original[i]) break;
            }
            if (!i || i==sizeof(data.original) || std::strpbrk(data.original,"\r\n")) return Result::skip;
            data.tag=marker;data.owner=object;data.key=key;
        }
        if (title) {
            if (std::strlen(data.original)>=sizeof(name)) return Result::skip;
            std::memcpy(name,data.original,std::strlen(data.original)+1);
        }
        char next[sizeof(data.displayed)]{};
        const int n=offer[0] ? std::snprintf(next,sizeof(next),"%s\n%s",
                title ? data.original : offer,title ? offer : data.original)
            : std::snprintf(next,sizeof(next),"%s",data.original);
        if (n<0 || static_cast<size_t>(n)>=sizeof(next)) return Result::skip;
        if (ours && !std::memcmp(data.displayed,next,sizeof(next))) return Result::same;
        if (get<Addr>(object+8)!=address) return Result::skip;
        if (ours) {
            std::memcpy(reinterpret_cast<void*>(address),next,sizeof(next));
        } else {
            const auto buffer=alloc(sizeof(data));
            if (!buffer) return Result::skip;
            std::memcpy(data.displayed,next,sizeof(next));
            std::memcpy(reinterpret_cast<void*>(buffer),&data,sizeof(data));
            std::memcpy(reinterpret_cast<void*>(object+8),&buffer,sizeof(buffer));
        }
        return offer[0] ? Result::updated : Result::restored;
    }
    static Result update(U32 group,const char* offer,char (&name)[192]) {
        const auto key=description(group);
        const auto mutex=image+0xAB444B8;
        Result result=Result::skip;
        using Lock=void(*)(Addr);
        reinterpret_cast<Lock>(image+0x4B40)(mutex);
        __try {
            const auto body=lookup(key);
            // This one location has no description in the retail dictionary.
            // Use a second line of its own title, never a shared chain label.
            if (!body && group==noDescription)
                result=write(lookup(group),group,true,offer,name,allocate);
            else result=write(body,key,false,offer,name,allocate);
        } __finally {reinterpret_cast<Lock>(image+0x4D9DAB0)(mutex);}
        return result;
    }
};
static_assert(MapCard::description(0x1AE9B45B)==0x942B1DCF);
static_assert(MapCard::description(0x249CCB7F)==0x3071C4D9);
} // namespace trade
