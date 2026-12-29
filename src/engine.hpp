#pragma once
#include "runtime.hpp"

namespace trade {
// Isolate the small, version-specific part of the adapter from the policy.
// Never change a wallet field, program or type directly.
struct Signature { U32 offset; unsigned char bytes[16]; };
inline constexpr Signature moneyChecks[]={
    {0x526E340,{0x56,0x48,0x83,0xEC,0x20,0xE8,0x86,0x8F,0x1C,0xFB,0x48,0x85,0xC0,0x74,0x1E,0x48}},
    {0x1AEEA60,{0xE9,0x0B,0x00,0x00,0x00,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC}},
    {0x1AEEA70,{0x56,0x57,0x48,0x83,0xEC,0x38,0x8B,0x89,0x9C,0x00,0x00,0x00,0x89,0xD6,0xE8,0x4D}},
    {0x2EC6231,{0x49,0x8B,0x4E,0x08,0x48,0x8D,0x57,0x20,0xE8,0xD2,0x11,0xDF,0xFD,0x84,0xC0,0x74}},
    {0x50AB0D0,{0x48,0x83,0xEC,0x28,0xE8,0x17,0x00,0x00,0x00,0x48,0x85,0xC0,0x74,0x09,0x48,0x8B}},
    {0x0129270,{0x48,0x89,0xD0,0x48,0x85,0xD2,0x74,0x0A,0x89,0xCA,0x48,0x89,0xC1,0xE9,0x0E,0x00}},
    {0x0B7CA10,{0x48,0x85,0xC9,0x74,0x10,0xBA,0x83,0x70,0x40,0x7C,0x41,0xB8,0x61,0xDE,0xF2,0x96}},
    {0x11FC930,{0x4D,0x85,0xC9,0x0F,0x8F,0xA7,0x7E,0xCC,0x01,0x8B,0x05,0x41,0x04,0x94,0x09,0x89}}
};
// The game's single carried-item operation, after the body lookup in
// 2EE6AD0. We supply the exact validated item instead of the first of a type.
inline constexpr Signature carryChecks[]={
    {0x2EE6C88,{0x4C,0x89,0xE1,0x4D,0x89,0xF8,0x48,0x89,0xF2,0x41,0xB9,0x4F,0xDE,0x86,0x8F,0x48}},
    {0x2EC0D10,{0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x28,0x49,0x8B,0x00,0x48,0x89,0xD6,0x48,0x89}},
    {0x1794D60,{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x58}},
    {0x04DD470,{0x48,0x83,0xEC,0x28,0xE8,0x17,0x00,0x00,0x00,0x48,0x85,0xC0,0x74,0x09,0x48,0x8B}},
    {0x4FA9510,{0x48,0x85,0xC9,0x74,0x06,0x8A,0x41,0x18,0x24,0x01,0xC3,0x31,0xC0,0xC3,0xCC,0xCC}},
    {0x2EC1020,{0x41,0x57,0x41,0x56,0x41,0x55,0x41,0x54,0x56,0x57,0x55,0x53,0x48,0x81,0xEC,0x88}}
};
inline bool matchesOne(const Signature& f) {
    BYTE bytes[16]{};
    return readBytes(image+f.offset,bytes,sizeof(bytes)) && !std::memcmp(bytes,f.bytes,sizeof(bytes));
}
template<size_t N> bool matches(const Signature (&table)[N]) {
    for (auto& f:table) if (!matchesOne(f)) return false;
    return true;
}
struct Balance { Addr purse{}; int amount{}; Addr query{}; };
struct Engine {
    // Same carried-set query as IS_PED_CARRYING_WEAPON (4AA7F90).
    // Its result at +20 is a pair of 64-bit inventory keys. The script
    // ABI passes the high half first for each word (1079700/10FF7B0).
    static Guid scriptGuid(Guid native) {
        return {{native.w[1],native.w[0],native.w[3],native.w[2]}};
    }
    static Addr actor(const Player& p) {
        alignas(16) Entity ped=p.ped;
        const auto ent=reinterpret_cast<Addr(*)(const Entity*)>(image+0x526E340)(&ped);
        return plausible(ent,0xa0) && get<U32>(ent+0x9c) ? ent : 0;
    }
    static Addr carried(Addr ent,U32 hash) {
        return ent ? reinterpret_cast<Addr(*)(Addr,U32)>(image+0x1AEEA60)(ent,hash) : 0;
    }
    static bool sameCopy(Addr item,U32 hash,Guid guid) {
        if (!guid || !hash || !plausible(item,0x40)) return false;
        const auto def=get<Addr>(item+0x38);
        return plausible(def,0x19) && get<U32>(def+8)==hash && scriptGuid(get<Guid>(item+0x20))==guid;
    }
    static bool worn(const Player& p,U32 hash,Guid guid) {
        return matches(moneyChecks) && sameCopy(carried(actor(p),hash),hash,guid);
    }
    using Release=void(*)(Addr,U32*,Addr,U32);
    static bool canRelease(Addr inventory,Addr item,U32 hash,Guid id) {
        // The carried set points back to its inventory. Recheck both the
        // item key and the non-removable bit immediately before dispatch.
        BYTE flags{};
        return plausible(inventory,0x1a0) && get<Addr>(inventory+0x198)==inventory &&
               sameCopy(item,hash,id) && get<Addr>(item+0x78) && get<Addr>(item) &&
               readBytes(get<Addr>(item+0x38)+0x18,&flags,1) && !(flags&1);
    }
    static bool releaseCopy(Addr inventory,Addr item,U32 hash,Guid id,U32& tx,Release release) {
        if (!canRelease(inventory,item,hash,id)) return false;
        const auto invalid=tx;
        release(inventory+0x190,&tx,item,0x8F86DE4Fu);
        return tx!=invalid;
    }
    static void reportCopy(const Player& p,const Offer& offer) {
        if (!matches(moneyChecks) || !matches(carryChecks)) return;
        const auto ent=actor(p);
        if (!ent) return;
        const auto inv=reinterpret_cast<Addr(*)(U32)>(image+0x4DD470)(get<U32>(ent+0x9c));
        const auto hash=offer.item->hash;
        const auto item=carried(ent,hash);
        if (!inv || !sameCopy(item,hash,offer.guid)) return;
        api.report("TradeIn: carried check %08X ready=%d wallet=%d owner=%d link=%d fixed=%d.",
                   hash,canRelease(inv,item,hash,offer.guid),inv==balance(p).purse,
                   get<Addr>(inv+0x198)==inv,get<Addr>(item+0x78)!=0,
                   get<BYTE>(get<Addr>(item+0x38)+0x18)&1);
    }
    static bool releaseCarried(const Player& p,const Offer& offer,Addr purse,U32& tx) {
        if (!offer.item || !matches(moneyChecks) || !matches(carryChecks) ||
            !readBytes(image+0xab3cd80,&tx,sizeof(tx))) return false;
        const auto ent=actor(p);
        if (!ent || !purse) return false;
        const auto inv=reinterpret_cast<Addr(*)(U32)>(image+0x4DD470)(get<U32>(ent+0x9c));
        if (inv!=purse) return false;
        const auto hash=offer.item->hash;
        return releaseCopy(inv,carried(ent,hash),hash,offer.guid,tx,reinterpret_cast<Release>(image+0x2EC0D10));
    }
    static Balance balance(const Player& p) {
        alignas(16) const Entity ped=p.ped;
        const auto ent=reinterpret_cast<Addr(*)(const Entity*)>(image+0x526E340)(&ped);
        if (!plausible(ent,0xa0)) return {};
        const auto handle=get<U32>(ent+0x9c);
        if (!handle) return {};
        const auto inventory=reinterpret_cast<Addr(*)(U32)>(image+0x50AB0D0)(handle);
        if (!plausible(inventory,0x1a0)) return {};
        const auto query=get<Addr>(inventory+0x198),storage=get<Addr>(inventory+0x10);
        if (!plausible(query,0x18) || !storage ||
            !reinterpret_cast<U32(*)(U32,Addr)>(image+0x129270)(get<U32>(inventory+0xc),storage)) return {};
        const auto amount=reinterpret_cast<std::int64_t(*)(Addr)>(image+0xb7ca10)(inventory);
        if (amount<0 || amount>walletCap) return {};
        return {inventory,static_cast<int>(amount),query};
    }
    static bool credit(const Player& p,Addr wallet,int oldAmount,int price) {
        const auto b=balance(p);
        if (!b.purse || b.purse!=wallet || b.amount!=oldAmount || price<1 ||
            price>walletCap-oldAmount || !matches(moneyChecks)) return false;
        U32 invalid{};
        if (!readBytes(image+0xab3cd80,&invalid,sizeof(invalid))) return false;
        U32 tx=invalid;
        BYTE flags=0;
        using Pay=void(*)(Addr,U32*,U32,std::int64_t,U32,const BYTE*);
        reinterpret_cast<Pay>(image+0x11fc930)(b.query,&tx,0x7c407083,price,0xbc9403c8,&flags);
        api.report("TradeIn: cash request %08X for $%d.",tx,price);
        return tx!=invalid;
    }
};
} // namespace trade
