// ACIII Remastered: use the ordinary shooting branch for Clipper.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincrypt.h>
#include <intrin.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <cstdarg>
#include <cstdlib>
#include <cstddef>
#pragma comment(lib, "advapi32.lib")

using P = uintptr_t;
using U = unsigned;
static_assert(sizeof(P)==8);
constexpr P slot=0x28d6ee0, target=0x199dd80;
using Callback = P (__fastcall *)(P,P,P,BYTE);
using FindTrainee=P (__fastcall *)(P);
static FindTrainee findTrainee;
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

// The normal selector reads an ordered array of skill requirements, then
// delegates to a child with the original flags and actor. The child never
// receives the selector. The temporary view lives for one synchronous call.
struct Rule { Array skills; P mask; U mode,pad; P child; };
struct Selector { P table,opaque[2]; Array rules; P fallback; };
static_assert(sizeof(Selector)==0x30 && offsetof(Selector,rules)==0x18);
static_assert(sizeof(Rule)==0x28 && offsetof(Rule,child)==0x20);
static_assert(offsetof(Array,n)==10);
constexpr P charged=1ULL<<56, resistsOpen=0x400000;
enum class Kind { Other, Shoot, Special };
struct Match {
    Selector local{};
    Rule rows[7]{};
    U requirements[7][2]{};
    Kind kind=Kind::Other;
    bool identify(P self) {
        if(!readBytes(self,&local,sizeof(local)) || local.table!=base+slot-0x68 ||
           !local.fallback) return false;
        const U n=local.rules.n;
        if((n!=5 && n!=7) || n>(local.rules.cap&0x3fffu) ||
           !readBytes(local.rules.ptr,rows,n*sizeof(Rule))) return false;
        // Exact DTtrainee signatures, including rule order and flag conditions.
        constexpr U shoot[][2]={{16,42},{42,0},{22,0},{2,0},{7,0}};
        constexpr U special[][2]={{16,41},{41,0},{16,40},{40,0},{16,42},{42,0},{39,0}};
        for(U i=0;i<n;++i) {
            const U* want=n==5?shoot[i]:special[i];
            const Rule& r=rows[i];
            const U count=want[1]?2:1;
            const bool guard=want[1]==42;
            if(!r.child || r.skills.n!=count || (r.skills.cap&0x3fffu)<count ||
               r.mask!=(guard?resistsOpen:0) || r.mode!=(guard?3u:0u) ||
               !readBytes(r.skills.ptr,requirements[i],count*sizeof(U)) ||
               requirements[i][0]!=want[0] || requirements[i][1]!=want[1]) return false;
        }
        kind=n==5?Kind::Shoot:Kind::Special;
        return true;
    }
    P ordinary() {
        // Omit only the two close-range signature rules. No edits to
        // live skill arrays, ownership, ammo, equipment, weights or timers.
        const U first=kind==Kind::Shoot?0:4;
        for(U i=first;i+2<local.rules.n;++i) rows[i]=rows[i+2];
        local.rules.n-=2;
        local.rules.ptr=P(rows);
        local.rules.cap=static_cast<unsigned short>(0x8000|local.rules.n);
        return P(&local);
    }
};
static U actorKey(P tr,P progress) {
    P actor=readAt(tr+0x48);
    Array list{};
    if(!tr || !actor || !progress || !arrayAt(progress+0x500,list,256)) return 99;
    for(U i=0;i<list.n;++i) {
        P entry=readAt(list.ptr+8*i);
        if(entry && readAt(entry+0x70)==actor && readAt(entry)==base+0x2983488)
            return readAt<U>(entry+0xac,99);
    }
    return 99;
}
static bool has(const U* skills,U n,U key) {
    for(U i=0;i<n;++i) if(skills[i]==key) return true;
    return false;
}
static P route(P self,P flagsPtr,P actor,BYTE mode,P progress) {
    const DWORD saved=GetLastError();
    Match m{};
    P view=self,flags=0;
    if(actor && m.identify(self) && readBytes(flagsPtr,&flags,sizeof(flags))) {
        P tr=findTrainee(actor);
        U key=actorKey(tr,progress);
        Array bag{};
        U skills[128]{};
        if(tr && arrayAt(tr+0x28,bag,128) && bag.n &&
           readBytes(bag.ptr,skills,sizeof(U)*bag.n)) {
            const bool change=key==5 && has(skills,bag.n,42) &&
                (m.kind==Kind::Special || has(skills,bag.n,22) || has(skills,bag.n,2));
            if(change) view=m.ordinary();
        }
    }
    SetLastError(saved);
    return original(view,flagsPtr,actor,mode);
}
static P __fastcall observe(P self,P flags,P actor,BYTE mode) {
    return route(self,flags,actor,mode,readAt(base+0x3265580));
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
        readAt(base+slot-8)==base+0x1ccbca0 && readAt(base+slot)==base+target &&
        readAt(base+slot+8)==base+0x199b970 && readAt(base+target)==0x74894808245c8948ULL &&
        readAt(base+0x199c770)==0x6c894808245c8948ULL && readAt(base+0x1f60110)==0x8b4820ec83485340ULL &&
        readAt(base+0x1600921)==0x8b4c0000002a02c7ULL && readAt(base+0x1601159)==0x8b4c0000002a02c7ULL;
}
static bool attach(void** address,Callback expectedFn) {
    DWORD old=0,tmp=0;
    original=expectedFn;
    findTrainee=reinterpret_cast<FindTrainee>(base+0x1f60110);
    if(!VirtualProtect(address,sizeof(void*),PAGE_READWRITE,&old)) return false;
    void* previous=InterlockedCompareExchangePointer(address,reinterpret_cast<void*>(&observe),
                                                     reinterpret_cast<void*>(expectedFn));
    if(!VirtualProtect(address,sizeof(void*),old,&tmp)) {
        if(previous==reinterpret_cast<void*>(expectedFn))
            InterlockedCompareExchangePointer(address,previous,reinterpret_cast<void*>(&observe));
        VirtualProtect(address,sizeof(void*),old,&tmp);
        return false;
    }
    return previous==reinterpret_cast<void*>(expectedFn);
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
    attach(reinterpret_cast<void**>(base+slot),reinterpret_cast<Callback>(base+target));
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
