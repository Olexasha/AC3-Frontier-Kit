// Manual crouch using the single-player locomotion controller. ACIII Steam x64.
// All offsets verified in Layout.h and for the exact executable hash below.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincrypt.h>
#include <intrin.h>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <cstdarg>
#include <cmath>
#include <climits>
#include "Mode.h"
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"user32.lib")
#pragma intrinsic(_ReturnAddress)

namespace stealth {
using namespace stance;
using P=uintptr_t;
using U=uint32_t;
using Query=bool(__fastcall*)(P);
using Event=void(__fastcall*)(P,P);
static_assert(sizeof(P)==8 && sizeof(float)==4);
constexpr P enter=0x1f97cc6, area=0x1fa2a15, keep=0x1fa2b25, isLow=0x1fa2a01;
static P base=0;
static volatile LONG enabled=0, observations[4]{}, scales[2]{}, misses[2]{};
static Query zone,crouched,canStand,stand;
static Event original[2]{};
static Mode mode;
static SRWLOCK stateLock=SRWLOCK_INIT;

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




#include "Layout.h"
template<class T=P> static T read(P p,T fallback={}){
    T v{};SIZE_T n=0;
    if(p>=65536 && p<0x800000000000ULL-sizeof(v) &&
       ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),&v,sizeof(v),&n) &&
       n==sizeof(v))return v;
    return fallback;
}
static P resolve(P handle){
    return (read<U>(handle+12)&0x80000000u)?read(handle):0;
}
// Equivalent to 110090 -> 20F6A0. Verify the currently controlled avatar,
// rather than relying on a class tag shared by several actors.
static bool local(P user,P world){
    const P input=read(base+0x324c290);
    const U index=read<U>(input+8,UINT_MAX);
    const P users=read(read(world+0xcb8)+8);
    return user && world && index<8 && users && read(users+8*index)==user;
}
// World-specific SpawnedPlayerInfo, with no fallback to another world/slot.
// The AC3_Default_Main_Connor progression enum in Bootstrap record 45 is 0.
static U character(P world){
    const P mgr=read(base+0x3265580);
    if(read(mgr)!=base+0x27de8e0)return 101;
    const P rows=read(mgr+0x6d8);
    const U n=read<WORD>(mgr+0x6e2);
    if(!rows || n>128)return 102;
    for(U i=0;i<n;++i){
        const P r=rows+0x48*i;
        if(resolve(read(r))!=world)continue;
        const P data=read(r+8);
        const U count=read<WORD>(r+0x12);
        if(!data || count>512)return 103;
        for(U j=0;j<count;++j){
            const P info=read(data+j*8);
            if(read(info)!=base+0x27de9f0)continue;
            const P kind=resolve(read(info+8));
            if(read(kind)!=base+0x27e2148)return 104;
            return read<U>(kind+0x10,105);
        }
        return 106;
    }
    return 107;
}
static bool playing(){
    const P pause=read(read(base+0x3269ec0)+0x880);
    return pause && !read<BYTE>(pause+0x680,1);
}
static bool down(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
// Bind by physical position, including on non-Latin layouts.
static constexpr UINT physicalKey(wchar_t key){
    constexpr UINT scan[]={30,48,46,32,18,33,34,35,23,36,37,38,50,49,24,25,16,19,31,20,22,47,17,45,21,44};
    if(key>=L'a' && key<=L'z') key-=32;
    return key>=L'A' && key<=L'Z' ? scan[key-L'A'] : 45;
}
static UINT toggleKey=45;
static void configure(HMODULE self){
    wchar_t file[1024]{},key[16]{};
    DWORD n=GetModuleFileNameW(self,file,_countof(file));
    if(!n || n>=_countof(file)-40)return;
    auto leaf=wcsrchr(file,L'\\');
    if(!leaf)return;
    leaf[1]=0;wcscat_s(file,L"AC3_Stealth.ini");
    if(GetPrivateProfileStringW(L"Stealth",L"Toggle",L"X",key,_countof(key),file)==1)
        toggleKey=physicalKey(key[0]);
}
static Input buttons(){
    const HWND w=GetForegroundWindow();DWORD pid=0;
    const bool live=w && GetWindowThreadProcessId(w,&pid) && pid==GetCurrentProcessId() &&
        !IsIconic(w) && playing() && !down(VK_MENU) && !down(VK_CONTROL) &&
        !down(VK_ESCAPE) && !down(VK_TAB) && !down('Q') && !down('F');
    const UINT vk=MapVirtualKeyW(toggleKey,MAPVK_VSC_TO_VK_EX);
    return {vk && vk<256 && down(int(vk)),down(VK_SHIFT),live};
}
constexpr const char* stageName(Stage s){
    return s==Stage::Low?"CROUCHED":s==Stage::Request?"REQUEST":s==Stage::Rise?"RELEASE":"OFF";
}
static void change(Stage last,const Mode& m,bool native,P caller){
    if(last!=m.stage)record("%s -> %s return=%zx natural=%u",stageName(last),stageName(m.stage),caller,U(native));
}
static bool controlling(P self,P caller,bool natural,Time now,Input keys){
    if(caller!=enter && caller!=area && caller!=keep)return natural;
    const P user=read(read(self-8)+8), world=read(user+0x70);
    if(read(self)!=base+0x2812ef8 || !local(user,world)){
        if(InterlockedIncrement(&observations[3])==1)record("SKIP player mismatch return=%zx",caller);
        return natural;
    }
    const U slot=caller==enter?0u:caller==area?1u:2u;
    if(InterlockedIncrement(&observations[slot])==1)
        record("CONTROL return=%zx natural=%u type=%u live=%u",caller,U(natural),read<U>(user+0xc0)&7,U(keys.live));
    AcquireSRWLockExclusive(&stateLock);
    const Stage last=mode.stage;
    mode.bind(self,user,world,now,keys.key);
    const bool need=mode.canStart(now,keys,natural) && caller==enter;
    const U kind=need?character(world):UINT_MAX;
    if(need)record("toggle character=%u movement=%x natural=%u",kind,read<U>(self-0x1f0+0x7c4),U(natural));
    // While inactive, only the entry probe can consume a manual press.
    if(caller==enter || mode.stage!=Stage::Off || natural)
        mode.step(now,keys,natural,need && kind==0);
    // 'area' and 'keep' are reached only after the actual IsCrouched test.
    if(caller!=enter)mode.posture(now,true);
    const bool wanted=mode.want();
    change(last,mode,natural,caller);
    ReleaseSRWLockExclusive(&stateLock);
    // Do not simulate cover, hiding, blending or the separate +548 predicate.
    return natural || (caller!=area && wanted);
}
static bool __fastcall onZone(P self){
    const P caller=P(_ReturnAddress())-base;
    const bool natural=zone(self);
    if(!enabled || (caller!=enter && caller!=area && caller!=keep))return natural;
    const DWORD saved=GetLastError();
    const bool result=controlling(self,caller,natural,GetTickCount64(),buttons());
    SetLastError(saved);return result;
}

// The normal leave-area timer can wait until the first walking step. On an
// explicit release at rest use the same permission+stand pair as 1FA2B94.
// No forced transitions in actual cover or when clearance is insufficient.
static bool posture(P action,bool low,Time now){
    const P owner=action-0x60;
    const P fsm=read(owner+0x100),data=read(fsm+0x10),ctx=read(data);
    static volatile LONG geometry=0,denied=0;
    if(!ctx || !fsm || read(data+0x18)!=fsm || read(owner)!=base+0x28158a8 ||
       read(action)!=base+0x2817920 || read(ctx+0x1f0)!=base+0x2812ef8){
        if(!InterlockedExchange(&geometry,1))record("POSTURE owner mismatch; use native transitions only");
        return low;
    }
    const P user=read(read(ctx+0x1e8)+8), world=read(user+0x70);
    AcquireSRWLockExclusive(&stateLock);
    const bool match=!mode.expired(ctx+0x1f0,user,world,now);
    bool exit=false;
    if(match){
        const Stage last=mode.stage;
        mode.posture(now,low);
        change(last,mode,false,isLow);
        exit=low && mode.stage==Stage::Rise;
    }
    ReleaseSRWLockExclusive(&stateLock);
    if(!exit || !playing() || !local(user,world) || zone(ctx+0x1f0))return low;
    const P ids=read(fsm+0x2b0);
    if(!ids || read<WORD>(fsm+0x2ba)<6 || read<WORD>(ids+0x40)!=0x3e ||
       read<WORD>(ids+0x50)!=0x3f)return low;
    const bool clear=canStand(action);
    if(!clear || !stand(action)){
        if(InterlockedIncrement(&denied)<=3)record("RELEASE wait clearance=%u",U(clear));
        return low;
    }
    const bool stillLow=crouched(action);
    if(!stillLow){
        AcquireSRWLockExclusive(&stateLock);
        if(mode.owner==ctx+0x1f0 && mode.stage==Stage::Rise)mode.posture(now,false);
        ReleaseSRWLockExclusive(&stateLock);
        record("RELEASE -> OFF native stand at rest");
    }
    return stillLow;
}
static bool __fastcall onPosture(P action){
    const P caller=P(_ReturnAddress())-base;
    const bool low=crouched(action);
    if(!enabled || caller!=isLow)return low;
    AcquireSRWLockShared(&stateLock);
    const bool active=mode.stage!=Stage::Off;
    ReleaseSRWLockShared(&stateLock);
    if(!active)return low;
    const DWORD saved=GetLastError();
    const bool result=posture(action,low,GetTickCount64());
    SetLastError(saved);return result;
}
// The dispatcher defers threshold changes until after the handler returns.
// Temporarily scale its private duration, then restore exactly the same bits.
// Keep instant events, decay, accumulated levels, NPC targets and settings.
static LONG bits(float value){LONG v;std::memcpy(&v,&value,sizeof(v));return v;}
struct Duration {
    volatile LONG* slot;
    LONG initial,scaled;
    bool swap(){return InterlockedCompareExchange(slot,scaled,initial)==initial;}
    bool restore(){return InterlockedCompareExchange(slot,initial,scaled)==scaled;}
};
static void meter(U index,P state,P event,Time now){
    const auto fn=original[index];
    AcquireSRWLockShared(&stateLock);
    const Mode current=mode;
    ReleaseSRWLockShared(&stateLock);
    if(!current.bonus(now))return fn(state,event);
    const P crl=read(state+0x18);
    const P user=resolve(read(crl+0xe0));
    const P observer=resolve(read(crl+0xb8));
    if(read(state)!=base+(index?0x28a8c90:0x28a8ce0) || read(crl)!=base+0x28a9780 ||
       !user || user!=current.user || !observer || read(observer+0x70)!=current.world ||
       read(user+0x70)!=current.world || !local(user,current.world) || !playing()){
        if(InterlockedIncrement(&misses[index])==1)
            record("METER%u skip state=%zx type=%zx userMatch=%u observerWorld=%u",index,
                read(state)-base,read(crl)-base,U(user==current.user),U(read(observer+0x70)==current.world));
        return fn(state,event);
    }
    const P field=crl+(index?0x1fc:0x1f8);
    const float prior=read<float>(field);
    if((field&3) || !std::isfinite(prior) || prior<=0.0005f || prior>100000.f)return fn(state,event);
    Duration d{reinterpret_cast<volatile LONG*>(field),bits(prior),bits(prior*3.0f)};
    const bool capture=scales[index]<4 || scales[index]%300>=298;
    const P bar=crl+(index?0x1f4:0x1f0);
    const float before=capture?read<float>(bar):0;
    if(!d.swap())return fn(state,event);
    bool restored=false;
    __try {fn(state,event);}
    __finally {restored=d.restore();}
    if(!restored)record("METER%u field changed in original handler, kept engine value",index);
    const LONG count=InterlockedIncrement(&scales[index]);
    if(capture && (count<=3 || count%300==0))record("%s x3 ticks=%ld duration=%.4f bar=%.5f->%.5f restored=%u",
        index?"INVESTIGATE":"DETECT",count,prior,before,read<float>(bar),U(restored));
}
static void __fastcall onDetect(P s,P e){
    if(!enabled)return original[0](s,e);
    meter(0,s,e,GetTickCount64());
}
static void __fastcall onInvestigate(P s,P e){
    if(!enabled)return original[1](s,e);
    meter(1,s,e,GetTickCount64());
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
    zone=Query(base+0x123e860);crouched=Query(base+0xe6b800);
    canStand=Query(base+0xe0cf80);stand=Query(base+0xe22a30);
    original[0]=Event(base+0x188f340);original[1]=Event(base+0x1891e40);
    struct Hook {P slot,stock,replacement;};
    const Hook hooks[]={{0x301e138,P(original[0]),P(onDetect)},
                        {0x301e5e8,P(original[1]),P(onInvestigate)},
                        {0x2817940,P(crouched),P(onPosture)},
                        {0x2813438,P(zone),P(onZone)}};
    unsigned done=0;
    for(const auto& item:hooks){
        if(!replace(base+item.slot,item.stock,item.replacement)){
            while(done){
                const auto& old=hooks[--done];
                if(!replace(base+old.slot,old.replacement,old.stock))record("WARN restore %zx",old.slot);
            }
            return false;
        }
        ++done;
    }
    InterlockedExchange(&enabled,1);
    return true;
}
static DWORD WINAPI start(void* module){
    wchar_t path[1024]{};
    const DWORD n=GetModuleFileNameW(nullptr,path,_countof(path));
    if(!n || n>=_countof(path))return 0;
    auto* name=wcsrchr(path,L'\\');
    if(!name || _wcsicmp(name+1,L"ACIII.exe"))return 0;
    configure(static_cast<HMODULE>(module));
    record("SESSION AC3_Stealth 1.0");
    base=P(GetModuleHandleW(nullptr));
    HMODULE pinned=nullptr;
    if(!exactBuild(path))record("SKIP unsupported executable");
    else if(!base || !compatible(base,base))record("SKIP unexpected layout or slot conflict");
    else if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                               reinterpret_cast<LPCWSTR>(module),&pinned))record("SKIP module lifetime");
    else if(!attach())record("SKIP callbacks unavailable");
    else record("READY Connor toggle Shift cancel Detection/Investigation duration x3");
    return 0;
}
} // namespace stealth
#ifndef STEALTH_TEST
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){
        HANDLE worker=CreateThread(nullptr,0,stealth::start,instance,0,nullptr);
        if(worker)CloseHandle(worker);
    }
    return TRUE;
}
#endif
