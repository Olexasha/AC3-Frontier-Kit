// AC III Remastered 1.03 (Steam x64). Keyboard captions only.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincrypt.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include "KeyLabels.h"
#pragma comment(lib,"advapi32.lib")

namespace english {
using P=uintptr_t;
using U=uint32_t;
using NameFn=int(__fastcall*)(P,U,U,wchar_t*);
using InitFn=P(__fastcall*)(P);
static_assert(sizeof(P)==8 && sizeof(wchar_t)==2);
constexpr P nameSlot=0x278b3c8,nameTarget=0xa911e0;
constexpr P initSlot=0x22b96d8,initTarget=0x1973b0;
constexpr P managerSlot=0x3203cb8,managerVtable=0x22b9670,uiVtable=0x22dacb0;
static P base=0;
static NameFn originalName=nullptr;
static InitFn originalInit=nullptr;
static volatile LONG firstName=0,reported=0;

static void record(const char*,...) {}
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



// Name lookup, UIBUTTON routing, LocalizationManager and both binding caches.
struct Signature {P rva,value;};
constexpr Signature signatures[]={
    {0xa90882,0x4801cfaa67058d48ULL},{0xa90936,0x4500001730838d4cULL},
    {0xa90f25,0x4800000104144169ULL},{0xa911e0,0x5674c9854dd18b4cULL},
    {0xa911e8,0xf883411c7502fa83ULL},{0xa91209,0xf881412a7501fa83ULL},
    {0xa9121a,0x4800001730828d4dULL},{0xa91221,0x4c00000208c86948ULL},
    {0xa9122b,0xc98b4900000104baULL},{0xa91233,0x66c033001ce7ece9ULL},
    {0xa92690,0x8d48000000d890ffULL},{0xa926c0,0x8b48000000d890ffULL},
    {0xa926e0,0x8d48000000d890ffULL},{0xb0b6c0,0x48000006e0898b48ULL},
    {0xb0cc14,0x8314ebfff85a37e8ULL},{0x196940,0xc30306d371058b48ULL},
    {0x19445e,0x480212520b058d48ULL},{0x317a26,0x4801fc3283058d48ULL},
    {0x317a46,0x4500000120838d48ULL},{0x3186e3,0xbe000001209d8d48ULL},
    {0x318bc3,0x4824c18348084b8bULL},{0x318bd3,0xe81974fffe83318bULL},
    {0x3198ab,0x820d8d480c538d48ULL},{0x319a00,0x8548000000d897ffULL},
    {0x1973b0,0x8b4820ec83485340ULL},{0x1973b9,0xe80306c8f80d8948ULL},
    {0x197403,0xcccccc00002068e9ULL},{0x31989d,0x0001db850fffff83ULL},
    {0x31893a,0x8b4100000039b841ULL},{0x3197a7,0xeb00000120c68148ULL}
};
constexpr Signature pointers[]={
    {nameSlot-8,0x21c63c0},{nameSlot,nameTarget},{nameSlot+8,0x6268d0},
    {initSlot-8,0x1ccbca0},{initSlot,initTarget},{initSlot+8,0xe7d130},
    {uiVtable+0x10,0x318640}
};
static P readWord(P address){
    P value;std::memcpy(&value,reinterpret_cast<const void*>(address),sizeof(value));return value;
}
static bool compatible(P address,P relocated){
    const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(address);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<=0 || dos->e_lfanew>0x800)return false;
    const auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(address+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE || pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       pe->FileHeader.TimeDateStamp!=0x5cc07243 || pe->OptionalHeader.SizeOfImage!=0x38a5000)return false;
    for(const auto& item:signatures)if(readWord(address+item.rva)!=item.value)return false;
    for(const auto& item:pointers)if(readWord(address+item.rva)!=relocated+item.value)return false;
    return true;
}

// The localized SPACE string and other named keys take priority over device
// names. Select the same name source as E/R for the 39 known text entries.
// Mouse entries live beyond 256. Pictograms, unknown keys and custom IDs stay.
static unsigned routeNames(labels::DisplayInfo* table){
    unsigned routed=0;
    for(unsigned key=0;key<labels::names.size();key++){
        const auto& item=labels::names[key];
        if(!item.text || item.localized==labels::useDeviceName || table[key].icon)continue;
        auto& current=table[key].loc;
        if(current==item.localized)
            InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(&current),-1,LONG(item.localized));
        if(current==labels::useDeviceName)++routed;
    }
    return routed;
}
static void bindUI(P manager){
    if(!manager || manager%8 || readWord(base+managerSlot)!=manager)return;
    MEMORY_BASIC_INFORMATION region{};
    if(!VirtualQuery(reinterpret_cast<void*>(manager),&region,sizeof(region)) ||
       region.State!=MEM_COMMIT || region.Protect!=PAGE_READWRITE ||
       P(region.BaseAddress)+region.RegionSize-manager<0x970 ||
       readWord(manager)!=base+managerVtable || readWord(manager+0x10)!=base+uiVtable)return;
    auto* table=reinterpret_cast<labels::DisplayInfo*>(manager+0x130);
    if(table[DIK_E].loc!=labels::useDeviceName || table[DIK_R].loc!=labels::useDeviceName ||
       table[DIK_E].icon || table[DIK_R].icon || table[DIK_SPACE].icon ||
       (table[DIK_SPACE].loc!=labels::names[DIK_SPACE].localized &&
        table[DIK_SPACE].loc!=labels::useDeviceName))return;
    if(readWord(base+managerSlot)!=manager)return;
    const auto n=routeNames(table);
    const LONG state=n==labels::overrideCount()?2:1;
    if(InterlockedExchange(&reported,state)!=state){
        char msg[100];
        sprintf_s(msg,"UI keyboard text %u/%u SPACE=%s",n,labels::overrideCount(),
                  table[DIK_SPACE].loc==labels::useDeviceName?"device":"localized");
        record(msg);
    }
}
static P __fastcall onInit(P manager){
    const auto result=originalInit(manager);
    const auto saved=GetLastError();
    bindUI(manager);
    SetLastError(saved);return result;
}
static int __fastcall onName(P self,U type,U code,wchar_t* out){
    const int result=originalName(self,type,code,out);
    const auto label=labels::lookup(type,code);
    if(!out || !label || result!=0)return result;
    const auto saved=GetLastError();
    // The verified getter uses 260 wchar_t. Return the original status.
    std::memcpy(out,label,(std::wcslen(label)+1)*sizeof(wchar_t));
    if(!InterlockedExchange(&firstName,1))record("Keyboard caption lookup active");
    // Also cover the case where the manager was published before ASI loading.
    if(!InterlockedCompareExchange(&reported,0,0))bindUI(readWord(base+managerSlot));
    SetLastError(saved);return result;
}

static bool replace(P address,P from,P to){
    auto** entry=reinterpret_cast<void**>(address);
    DWORD previous=0,tmp=0;
    if(!VirtualProtect(entry,sizeof(P),PAGE_READWRITE,&previous))return false;
    const bool swapped=P(InterlockedCompareExchangePointer(entry,reinterpret_cast<void*>(to),
                                                          reinterpret_cast<void*>(from)))==from;
    if(VirtualProtect(entry,sizeof(P),previous,&tmp))return swapped;
    if(swapped)InterlockedCompareExchangePointer(entry,reinterpret_cast<void*>(from),
                                                reinterpret_cast<void*>(to));
    VirtualProtect(entry,sizeof(P),previous,&tmp);
    return false;
}
static bool attach(){
    originalInit=reinterpret_cast<InitFn>(base+initTarget);
    originalName=reinterpret_cast<NameFn>(base+nameTarget);
    if(!replace(base+nameSlot,base+nameTarget,P(&onName)))return false;
    if(replace(base+initSlot,base+initTarget,P(&onInit)))return true;
    replace(base+nameSlot,P(&onName),base+nameTarget);
    return false;
}
static DWORD WINAPI start(void* module){
    wchar_t path[1024]{};
    const DWORD n=GetModuleFileNameW(nullptr,path,_countof(path));
    if(!n || n>=_countof(path))return 0;
    auto* name=wcsrchr(path,L'\\');
    if(!name || _wcsicmp(name+1,L"ACIII.exe"))return 0;
    record("SESSION EnglishKeys 1.0");
    base=P(GetModuleHandleW(nullptr));
    HMODULE pinned=nullptr;
    if(!exactBuild(path))record("SKIP unsupported executable");
    else if(!base || !compatible(base,base))record("SKIP unexpected layout");
    else if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                               reinterpret_cast<LPCWSTR>(module),&pinned))record("SKIP module lifetime");
    else if(!attach())record("SKIP UI methods unavailable");
    else record(readWord(base+0x324c290)?"READY pad manager present":"READY before pad manager");
    return 0;
}
} // namespace english
#ifndef ENGLISH_TEST
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){
        HANDLE worker=CreateThread(nullptr,0,english::start,instance,0,nullptr);
        if(worker)CloseHandle(worker);
    }
    return TRUE;
}
#endif
