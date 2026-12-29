#pragma once
#include "engine.hpp"

namespace trade {
// Retail data for 1.0.2.1. These are the item cost lookup and the localized
// text resolver used by the game. The latter takes its own text lock.
inline constexpr Signature retailChecks[]={
    {0x1907320,{0x56,0x57,0x53,0x85,0xD2,0x0F,0x88,0xCE,0x00,0x00,0x00,0x48,0x8B,0x05,0x76,0x27}},
    {0x20A0680,{0x56,0x57,0x48,0x83,0xEC,0x28,0x89,0xCE,0xE8,0x83,0xE2,0x89,0xFE,0x84,0xC0,0x75}}
};
inline constexpr Signature labelChecks[]={
    {0x10FBF80,{0x48,0x83,0xEC,0x28,0x41,0x89,0xD0,0x89,0xCA,0x48,0x8D,0x4C,0x24,0x20,0x48,0xB8}},
    {0x0B85CF0,{0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x4C,0x8D,0x35,0xB6,0xE7}}
};
struct Retail {
    // Read the same sorted acquisition table as GET_ACQUIRE_COSTS_COUNT.
    // Avoid allocating script arrays. Never use a token cost as a dollar cost.
    static int cash(U32 id) {
        const auto manager=get<Addr>(image+0xabb9aa8);
        if (!plausible(manager,64)) return -1;
        const auto rows=get<Addr>(manager+48);
        const U32 count=get<WORD>(manager+56);
        if (!count || !plausible(rows,count*40)) return -1;
        U32 lo=0,hi=count;
        while (lo<hi) {
            const U32 mid=lo+(hi-lo)/2;
            U32 key{};
            if (!readBytes(rows+mid*40,&key,sizeof(key))) return -1;
            if (key<id) lo=mid+1; else hi=mid;
        }
        const auto row=rows+40*lo;
        if (get<Addr>(manager+48)!=rows || get<WORD>(manager+56)!=count) return -1;
        if (lo==count) return 0;
        U32 found{};
        if (!readBytes(row,&found,sizeof(found))) return -1;
        if (found!=id) return 0;
        if (get<U32>(row+16)!=id) return -1;
        const auto variantsAt=get<Addr>(row+24);
        const U32 size=get<WORD>(row+32);
        if (!size || size>8 || !plausible(variantsAt,size*48)) return -1;
        int amount=0;
        for (U32 j=0;j<size;++j) {
            // Ignore tokens and rewards. If more than one normal cash price
            // is available, always use the lowest, regardless of row order.
            const auto v=variantsAt+j*48;
            U32 kind{};
            if (!readBytes(v,&kind,sizeof(kind))) return -1;
            if (kind!=0xC96FEC6B) continue;
            if (get<WORD>(v+24)!=1) return -1;
            const auto costs=get<Addr>(v+16);
            U32 token{};
            if (!readBytes(costs,&token,sizeof(token))) return -1;
            if (token!=0x7C407083) continue; // CURRENCY_CASH
            const int price=get<int>(costs+4);
            if (price<1 || price>100000) return -1;
            amount=amount ? std::min(amount,price) : price;
        }
        if (get<Addr>(manager+48)!=rows || get<U32>(row)!=id ||
            get<Addr>(row+24)!=variantsAt || get<WORD>(row+32)!=size) return -1;
        // A non-cash row is distinct from a missing row. Never substitute
        // an estimate for a weapon with an incomplete/foreign currency cost.
        if (!amount && model(id)) return -1;
        return amount;
    }
    static inline bool useLabels{};
    static std::string label(U32 key) {
        if (!useLabels || !key) return {};
        const auto address=reinterpret_cast<Addr(*)(U32,bool)>(image+0x10fbf80)(key,false);
        char text[80]{};
        if (!address || !readBytes(address,text,sizeof(text)) || !text[0] ||
            !std::memchr(text,0,sizeof(text)) || std::strpbrk(text,"\n\r~<>") ||
            !std::strcmp(text,"NULL") || !std::strcmp(text,"STRING NOT FOUND")) return {};
        return text;
    }
    static std::string name(const Model& m,msg::Text tr) {
        if (useLabels) {
            const U32 key=api.read(n::itemLabel,m.hash,0x73186832,0,0);
            auto text=label(key ? key : m.hash);
            if (!text.empty()) return text;
        }
        // Generic melee names are translated even if the native label is absent.
        if (m.category==2) {
            for (size_t i=msg::ItemFillet;i<=msg::ItemMachete;++i)
                if (std::string_view(m.name)==msg::entries[i].en) return tr(i);
        }
        return m.name;
    }
    static std::string name(const Offer& o,msg::Text tr) {
        if (const auto* preset=variant(o.legendary)) {
            if (useLabels) {
                const auto key=api.read(n::itemLabel,preset->hash,0x73186832,0,0);
                auto text=label(key ? key : preset->hash);
                if (!text.empty()) return text;
            }
            return preset->name;
        }
        return name(*o.item,tr);
    }
};
} // namespace trade
