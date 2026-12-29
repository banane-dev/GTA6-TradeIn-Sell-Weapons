#pragma once
#include "runtime.hpp"

namespace trade {
// Two durable ledger states. A crash between the two never retries a payment.
// Use a file separate from the game's saves and the ASI installation folder.
struct Book {
    struct Header {
        U32 magic=0x31495457, count{}, pending{}, check{};
        Guid root{};
    };
    static_assert(sizeof(Header)==32 && sizeof(Sale)==36);
    static constexpr size_t maxSales=4096;
    History history;
    Guid root{};
    // Bit 0 is the outstanding cash-first record from legacy builds. Bit 1 is
    // a removal-first operation. In an older save both can name the same
    // copy, so compare game time as well as GUID when settling a sale.
    Sale pending{},legacy{};
    bool ready{},interrupted{};
    std::wstring directory,file;
    static U32 checksum(const Header& header,const History& list) {
        U32 value=2166136261u;
        auto feed=[&](const void* block,size_t len) {
            auto bytes=static_cast<const BYTE*>(block);
            for (size_t j=0;j<len;++j) value=(value^bytes[j])*16777619u;
        };
        auto h=header;h.check=0;
        feed(&h,sizeof(h));
        feed(list.sales.data(),list.sales.size()*sizeof(Sale));
        return value;
    }
    static bool valid(const Sale& s) { return s.where.valid() && s.when>0 && s.guid; }
    void open(Guid key,int clock) {
        *this={};
        if (!key || clock<1) return;
        root=key;
        wchar_t base[1024]{},suffix[64]{};
        const auto n=GetEnvironmentVariableW(L"LOCALAPPDATA",base,static_cast<DWORD>(std::size(base)));
        if (!n || n>=std::size(base)) return;
        swprintf_s(suffix,L"\\%08X%08X%08X%08X.bin",key.w[0],key.w[1],key.w[2],key.w[3]);
        directory=std::wstring(base)+L"\\TradeIn";
        file=directory+suffix;
        HANDLE f=CreateFileW(file.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if (f==INVALID_HANDLE_VALUE) {
            const auto code=GetLastError();
            ready=code==ERROR_FILE_NOT_FOUND || code==ERROR_PATH_NOT_FOUND;
            return;
        }
        Header h{};
        LARGE_INTEGER size{};
        DWORD bytes{};
        bool ok=ReadFile(f,&h,sizeof(h),&bytes,nullptr) && bytes==sizeof(h) &&
            h.magic==Header{}.magic && h.root==root && h.pending<=3 && h.count<=maxSales &&
            h.count>=(h.pending&1)+(h.pending>>1) &&
            GetFileSizeEx(f,&size) && static_cast<U64>(size.QuadPart)==sizeof(Header)+sizeof(Sale)*h.count;
        if (ok) {
            history.sales.resize(h.count);
            const auto length=static_cast<DWORD>(sizeof(Sale)*h.count);
            ok=(!length || (ReadFile(f,history.sales.data(),length,&bytes,nullptr) && bytes==length)) &&
                checksum(h,history)==h.check && std::all_of(history.sales.begin(),history.sales.end(),valid);
        }
        CloseHandle(f);
        if (!ok) {history.sales.clear();return;}
        if (h.pending&1) {
            legacy=history.sales.back();
            history.sales.pop_back();
        }
        if (h.pending&2) {
            interrupted=true;
            pending=history.sales.back();
            history.sales.pop_back();
        }
        history.prune(clock);
        ready=!interrupted;
    }
    bool write(History rows,bool reserve,bool keepLegacy=true) const {
        Header h{};
        h.root=root;
        h.pending=reserve ? 2u : 0u;
        if (keepLegacy && legacy.guid) {rows.sales.push_back(legacy);h.pending|=1;}
        if (rows.sales.size()>maxSales) return false;
        h.count=static_cast<U32>(rows.sales.size());
        h.check=checksum(h,rows);
        const auto temp=file+L".tmp";
        if (!CreateDirectoryW(directory.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
        HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (f==INVALID_HANDLE_VALUE) return false;
        const auto length=static_cast<DWORD>(sizeof(Sale)*h.count);
        DWORD bytes{};
        bool ok=WriteFile(f,&h,sizeof(h),&bytes,nullptr) && bytes==sizeof(h) &&
            (!length || (WriteFile(f,rows.sales.data(),length,&bytes,nullptr) && bytes==length)) && FlushFileBuffers(f);
        if (!CloseHandle(f)) return false;
        return ok && MoveFileExW(temp.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH);
    }
    bool reserve(Sale sale) {
        if (!ready || !valid(sale) || !root) return false;
        sale.keepCopy(false);
        history.prune(sale.when);
        if (history.sales.size()+(legacy.guid ? 1u : 0u)>=maxSales) return false;
        if (legacy.applies(sale.guid,sale.when)) {
            // This entry is already on disk. A reload must only ever offer
            // manual hand-in, including a reload during the hand-in itself.
            pending=legacy;ready=false;interrupted=true;
            return true;
        }
        History snapshot=history;
        snapshot.sales.push_back(sale);
        ready=false;
        if (!write(snapshot,true)) return false;
        pending=sale;
        interrupted=true;
        return true;
    }
    bool cancel() {
        if (!interrupted || !pending.guid) return false;
        if (!legacy.applies(pending.guid,pending.when) && !write(history,false)) return false;
        pending={};interrupted=false;ready=true;
        return true;
    }
    bool commit(bool retained=false) {
        if (!interrupted || !pending.guid) return false;
        auto snapshot=history;
        snapshot.sales.push_back(pending);
        snapshot.sales.back().keepCopy(retained);
        const bool delivery=legacy.applies(pending.guid,pending.when);
        if (!write(snapshot,false,!delivery)) return false;
        if (delivery) legacy={};
        history=std::move(snapshot);
        pending={};
        interrupted=false;
        ready=true;
        return true;
    }
};
} // namespace trade
