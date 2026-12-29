#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstring>
#include "trade.hpp"

namespace trade {
static_assert(sizeof(Addr)==8);
constexpr U32 buildStamp=1794606036;
constexpr U32 imageSize=0x0b06d000;
inline bool plausible(Addr address,size_t size) {
    constexpr Addr ceiling=0x800000000000ULL;
    return address>=0x10000 && address<ceiling && size<=ceiling-address;
}
inline bool readBytes(Addr from,void* into,size_t size) {
    if (!plausible(from,size)) return false;
    __try {std::memcpy(into,reinterpret_cast<const void*>(from),size);return true;}
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
template<class T> T get(Addr from) {
    T value{};
    return readBytes(from,&value,sizeof(value)) ? value : T{};
}
inline bool gameImage(Addr address) {
    if (!plausible(address,imageSize) || get<WORD>(address)!=IMAGE_DOS_SIGNATURE) return false;
    const auto offset=get<U32>(address+0x3c);
    if (offset<64 || offset>4096) return false;
    const auto pe=get<IMAGE_NT_HEADERS64>(address+offset);
    return pe.Signature==IMAGE_NT_SIGNATURE && pe.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
        pe.FileHeader.TimeDateStamp==buildStamp && pe.OptionalHeader.Magic==IMAGE_NT_OPTIONAL_HDR64_MAGIC &&
        pe.OptionalHeader.SizeOfImage==imageSize;
}
} // namespace trade
