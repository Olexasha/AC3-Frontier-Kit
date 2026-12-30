// ACIII Remastered, ranked trainee weapons.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincrypt.h>
#include <intrin.h>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cstdarg>
#include "RankCatalog.h"
#pragma comment(lib, "advapi32.lib")

using P = uintptr_t;
using U = unsigned;
static_assert(sizeof(P)==8);
constexpr P slot=0x29834d8, target=0x1e0e8a0, manager=0x326a520;
using Callback = P (__fastcall *)(P);
static P base;
static Callback original;
// Only bounded local reads. Never catch exceptions from the game.
static bool readBytes(P p,void* out,size_t n) {
    SIZE_T got=0;
    return p>=65536 && p<0x800000000000ULL-n &&
        ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),out,n,&got) && got==n;
}
template<class T=P> static T readAt(P p,T fallback=T{}) {
    T v{};
    return readBytes(p,&v,sizeof(v))?v:fallback;
}
struct Array { P ptr; unsigned short cap,n; };
static bool arrayAt(P address,Array& a,U limit) {
    return readBytes(address,&a,12) && a.n<=limit && a.n<=(a.cap&0x3fff) &&
        (!a.n || (a.ptr>=65536 && a.ptr<0x800000000000ULL-65536));
}
static U catalog(P value) {
    for(const auto& item:known) if(value==item.uid) return item.index;
    return 0;
}
static U expected(U key,U level,U index,U count) {
    for(const auto& r:ranks)
        if(r.key==key && r.rank==level && r.count==count && index<r.count) return r.items[index];
    return 0;
}
#include "Ranked.h"
static P __fastcall observe(P self) {
    const P site=reinterpret_cast<P>(_ReturnAddress());
    const P result=original(self);
    const DWORD saved=GetLastError();
    if(ready() && site==base+0x10e77d0) applyRank(self);
    SetLastError(saved);
    return result;
}

static bool exactBuild(const wchar_t* path) {
    constexpr char expectedHash[]="450b76dea323089077a8bb8f0a9bafd3b7c02f48a46de48811f2f00b63aa13d1";
    HANDLE f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                         OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(f==INVALID_HANDLE_VALUE) return false;
    HCRYPTPROV provider=0;
    HCRYPTHASH hash=0;
    bool ok=CryptAcquireContextW(&provider,nullptr,nullptr,PROV_RSA_AES,CRYPT_VERIFYCONTEXT) &&
            CryptCreateHash(provider,CALG_SHA_256,0,0,&hash);
    BYTE buf[32768],digest[32];
    DWORD size=sizeof(digest);
    while(ok) {
        DWORD n=0;
        ok=ReadFile(f,buf,sizeof(buf),&n,nullptr)!=FALSE;
        if(!n || !ok) break;
        ok=CryptHashData(hash,buf,n,0)!=FALSE;
    }
    if(ok) ok=CryptGetHashParam(hash,HP_HASHVAL,digest,&size,0) && size==sizeof(digest);
    if(hash) CryptDestroyHash(hash);
    if(provider) CryptReleaseContext(provider,0);
    CloseHandle(f);
    if(!ok) return false;
    char hex[65]{};
    for(U i=0;i<32;++i) sprintf_s(hex+2*i,3,"%02x",U(digest[i]));
    return strcmp(hex,expectedHash)==0;
}
static bool layoutMatches() {
    auto pe=readAt<IMAGE_NT_HEADERS64>(base+readAt<U>(base+60));
    return pe.Signature==IMAGE_NT_SIGNATURE && pe.FileHeader.Machine==IMAGE_FILE_MACHINE_AMD64 &&
        pe.FileHeader.TimeDateStamp==0x5cc07243 && pe.OptionalHeader.SizeOfImage==0x38a5000 &&
        readAt(base+slot-8)==base+0x1e0ee50 && readAt(base+slot)==base+target &&
        readAt(base+slot+8)==base+0x1ccbca0 && readAt(base+0x27fbe30)==base+0x161aaf0 &&
        readAt(base+target)==0x74894808245c8948ULL &&
        readAt(base+spawnSlot)==base+spawnTarget && readAt(base+spawnSlot+0x28)==base+0x1633fa0 &&
        readAt(base+spawnSlot-0x10)==base+0x1634160 &&
        readAt(base+bagTable+0x40)==base+0x109ba00 && readAt(base+bagTable+0x48)==base+0x109ba60 &&
        readAt(base+spawnTarget)==0x0148918d48c28b4cULL &&
        readAt(base+0xd7a565)==0x33010000096a83c6ULL &&
        readAt(base+0x109b690)==0x83485708245c8948ULL &&
        readAt(base+0x109b6f0)==0x74894808245c8948ULL &&
        readAt(base+0x109ba00)==0x74894808245c8948ULL &&
        readAt(base+0xd80950)==0x6c894808245c8948ULL &&
        readAt(base+0x1f618a0)==0x83485710245c8948ULL &&
        readAt(base+0xd7cfa0)==0x4155415441575540ULL &&
        readAt(base+0x10d5570)==0x83485708245c8948ULL &&
        readAt(base+0x54e220)==0x83485708245c8948ULL &&
        readAt<U>(base+0x10e77cd)==0x4c5050ff && readAt<U>(base+0x1e0e93d)==0x2d942ee8;
}
template<class Fn> static bool exchangeSlot(void** address,Fn expectedFn,Fn hook) {
    DWORD old=0,tmp=0;
    if(!VirtualProtect(address,sizeof(void*),PAGE_READWRITE,&old)) return false;
    void* previous=InterlockedCompareExchangePointer(address,reinterpret_cast<void*>(hook),
                                                     reinterpret_cast<void*>(expectedFn));
    if(!VirtualProtect(address,sizeof(void*),old,&tmp)) {
        if(previous==reinterpret_cast<void*>(expectedFn))
            InterlockedCompareExchangePointer(address,previous,reinterpret_cast<void*>(hook));
        VirtualProtect(address,sizeof(void*),old,&tmp);
        return false;
    }
    return previous==reinterpret_cast<void*>(expectedFn);
}
static bool install() {
    original=reinterpret_cast<Callback>(base+target);
    api={reinterpret_cast<decltype(api.create)>(base+0x109b690),
         reinterpret_cast<decltype(api.destroy)>(base+0x109b6f0),
         reinterpret_cast<decltype(api.add)>(base+0x109ba00),
         reinterpret_cast<Spawn>(base+spawnTarget),
         reinterpret_cast<decltype(api.find)>(base+0xd80950),
         reinterpret_cast<decltype(api.bind)>(base+0x1f618a0),
         reinterpret_cast<decltype(api.sync)>(base+0xd7cfa0),
         reinterpret_cast<decltype(api.notify)>(base+0x10d5570),
         reinterpret_cast<decltype(api.finish)>(base+0x54e220)};
    auto second=reinterpret_cast<void**>(base+spawnSlot);
    if(!exchangeSlot(second,api.originalSpawn,&onSpawn)) return false;
    if(!exchangeSlot(reinterpret_cast<void**>(base+slot),original,&observe)) {
        exchangeSlot(second,&onSpawn,api.originalSpawn);
        return false;
    }
    InterlockedExchange(&active,1);
    return true;
}
static DWORD WINAPI start(void* module) {
    wchar_t exe[1024]{};
    DWORD len=GetModuleFileNameW(nullptr,exe,_countof(exe));
    if(!len || len>=_countof(exe)) return 0;
    auto leaf=wcsrchr(exe,L'\\');
    if(!leaf || _wcsicmp(leaf+1,L"ACIII.exe")) return 0;
    base=reinterpret_cast<P>(GetModuleHandleW(nullptr));
    HMODULE pinned=nullptr;
    if(!exactBuild(exe) || !layoutMatches()) return 0;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
            reinterpret_cast<LPCWSTR>(module),&pinned)) return 0;
    install();
    return 0;
}
#ifndef BAM_TEST
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        HANDLE worker=CreateThread(nullptr,0,start,instance,0,nullptr);
        if(worker) CloseHandle(worker);
    }
    return TRUE;
}
#endif
