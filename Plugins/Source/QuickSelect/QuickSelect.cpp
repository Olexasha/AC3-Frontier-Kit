// ACIII Remastered 1.03, local quick selection on the stock QuickSelect HUD tick.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <wincrypt.h>
#include <cstdint>
#include <cwchar>
#include <cstdio>
#include <cstdlib>
#include <climits>
#include <cstdarg>
#include <cstring>
#include "Cycle.h"
#include "HudFrame.h"
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"user32.lib")
using namespace qs;
using P=uintptr_t;
static_assert(sizeof(P)==8);
constexpr P slot=0x2853e40, target=0x167aaa0;
using Callback=void (__fastcall *)(P,P);
static Callback original;
static P base;
static volatile LONG busy,started;
static int pulses,observed;
static Order order;
static bool reverseWheel;
static Input wheel;
// DirectInput DIMOUSESTATE2 buttons 3/4 are Mouse4/Mouse5. A pending
// selection has a short lifetime and never survives a menu or lost device.
static bool sideButtons=true,swapButtons=false;
static Item direct=none;
static Time directTime=0;
static bool pendingSide(){return !(direct==none);}
static Time blockedUntil=0;
static void record(const char*,...) {}
template<class T=P> static T readAt(P p,T fallback=T{}){
    T v{};SIZE_T n=0;
    if(p>=65536 && p<0x800000000000ULL-sizeof(v) &&
        ReadProcessMemory(GetCurrentProcess(),reinterpret_cast<const void*>(p),&v,sizeof(v),&n) && n==sizeof(v))return v;
    return fallback;
}
#include "HeavyHud.h"
#include "SelectorAudio.h"
static bool down(int key){return (GetAsyncKeyState(key)&0x8000)!=0;}
static const char* protection() {
    HWND h=GetForegroundWindow();DWORD pid=0;
    if(!h || !GetWindowThreadProcessId(h,&pid) || pid!=GetCurrentProcessId() || IsIconic(h))return "foreground";
    if(down('F') || down('Q') || down(VK_RBUTTON) || down(VK_TAB) || down(VK_ESCAPE) ||
       down(VK_MENU) || down(VK_CONTROL))return "menu or aim";
    if(down('1')||down('2')||down('3')||down('4'))return "quick slot";
    return nullptr;
}
static void discard(Time now,Time hold=0) {
    direct=none;directTime=0;
    wheel={};blockedUntil=now+hold;pulses=0;
}
// ACIII's mouse emulator caches DIMOUSESTATE2.lZ. Only read the wheel
// copies, never get device state again or touch the other input channels.
struct NativeWheel {
    P owner=0;
    int last=0,prior=0;
    U latch=3;
    bool buttons(P mouse,Time now){
        if(!sideButtons)return false;
        U current=readAt<unsigned short>(mouse+0x21f57,0xffff);
        U bits=((current>>7)&1u)|((current>>14)&2u);
        U edge=bits&~latch;
        latch=bits;
        if(!edge)return false;
        U prev=readAt<unsigned short>(mouse+0x21f6b,0xffff);
        edge&=~(((prev>>7)&1u)|((prev>>14)&2u));
        if(!edge)return false;
        if(edge==3 || current==0xffff){
            record("SIDE simultaneous buttons ignored");discard(now);return true;
        }
        if(const char* reason=protection()){
            record("SIDE blocked %s",reason);discard(now,100);return true;
        }
        if(now<blockedUntil){record("SIDE release guard");return true;}
        discard(now);
        const bool front=(edge==2)!=swapButtons;
        direct=Item{true,front?1u:5u};directTime=now;
        record("SIDE Mouse%u request=T%u",edge==2?5u:4u,direct.id);
        return true;
    }
    U state=99,transitions=0,events=0;
    void report(U value){
        if(state==value)return;
        state=value;
        if(++transitions<=24)record("DEVICE %s stage=%u",value?"not ready":"ready",value);
    }
    void unavailable(U reason,Time now) {
        owner=0;last=prior=0;latch=3;
        report(reason);discard(now);
    }
    void poll(Time now) {
        const P input=readAt(base+0x324c290);
        if(!input || readAt(input)!=base+0x278a490)return unavailable(1,now);
        const P core=readAt(input+0x10);
        if(!core)return unavailable(2,now);
        const P pad=readAt(core+8);
        if(!pad || readAt(pad)!=base+0x2791170)return unavailable(3,now);
        const P mouse=readAt(pad+0x6e0);
        if(!mouse || readAt(mouse)!=base+0x278b2f0)return unavailable(4,now);
        if(!readAt<BYTE>(mouse+0x22198))return unavailable(5,now);
        const int dz=readAt<int>(mouse+0x21f30,INT_MAX);
        if(dz>32767 || dz< -32768)return unavailable(6,now);
        if(owner!=mouse){owner=mouse;last=prior=0;latch=3;discard(now);}
        report(0);
        const bool consumed=buttons(mouse,now);
        if(!dz){last=prior=0;return;}
        const int raw=readAt<int>(mouse+0x21f50,INT_MAX);
        const int prev=readAt<int>(mouse+0x21f64,INT_MAX);
        if(raw!=dz || prev==INT_MAX) {
            if(++events<=60)record("SKIP inconsistent mouse frame dz=%d raw=%d",dz,raw);
            return;
        }
        // A rendered HUD can see the same game sample more than once.
        if(last==dz && prior==prev)return;
        last=dz;prior=prev;
        if(consumed || pendingSide())return;
        if(++events<=60)record("DELTA native dz=%d previous=%d",dz,prev);
        if(const char* reason=protection()){
            if(events<=60)record("BLOCK %s",reason);
            discard(now,100);return;
        }
        if(now<blockedUntil) {
            if(events<=60)record("BLOCK release guard");
            return;
        }
        const bool changed=wheel.push(reverseWheel?-dz:dz,3,now);
        pulses=wheel.steps;
        if(changed){
            if(++observed<=100)record("INPUT native delta=%d steps=%d",dz,wheel.steps);
        } else if(events<=60)record("PARTIAL pending=%d",wheel.part);
    }
};
static NativeWheel native;

#ifdef QUICK_TEST
static __declspec(noinline) P fixtureRva(P rva);
template<class T> static T game(P rva){return reinterpret_cast<T>(fixtureRva(rva));}
#else
template<class T> static T game(P rva) {return reinterpret_cast<T>(base+rva);}
#endif
using FromPtr=P(__fastcall*)(P);
using ReadSlot=U(__fastcall*)(P*,bool);
using Pending=U(__fastcall*)(P*,U*);
using Submit=U(__fastcall*)(P*,U);
using IsBlocked=bool(__fastcall*)(P*,U);
using HasTool=bool(__fastcall*)(P*,U,P);
using HasWeapon=bool(__fastcall*)(P,U);
using Gate=U(__fastcall*)(P*,P*);
using Allowed=bool(__fastcall*)(P,P);


// The render add-on only sees a copy of the three positions, never game pointers.
static SRWLOCK viewLock=SRWLOCK_INIT;
static qhud::Frame view{};
static bool showHud=true,useInventory=true;
static void hide() {
    AcquireSRWLockExclusive(&viewLock);view.stamp=0;ReleaseSRWLockExclusive(&viewLock);
}
static void display(Item item,Available items,Time now) {
    if(!showHud)return;
    const auto prev=Cycle::neighbor(order,items,item,-1), next=Cycle::neighbor(order,items,item,1);
    qhud::Frame f{qhud::version,indexOf(prev),indexOf(item),indexOf(next),now};
    AcquireSRWLockExclusive(&viewLock);view=f;ReleaseSRWLockExclusive(&viewLock);
    record("HUD %c%u < %c%u > %c%u",prev.tag(),prev.id,item.tag(),item.id,next.tag(),next.id);
}
extern "C" __declspec(dllexport) bool QuickSelectView(qhud::Frame* result,U abi,U) {
    if(!result || abi!=qhud::version || !InterlockedCompareExchange(&started,0,0))return false;
    AcquireSRWLockShared(&viewLock);*result=view;ReleaseSRWLockShared(&viewLock);
    return result->stamp && GetTickCount64()-result->stamp<1700;
}
static U physical(U ui){return ui==9?4:ui;}
static U modelGroup(U type,P uid) {
    // Only known production models, after validation against the character's
    // Gained list. Never equip BAM, placeholder or NPC-only models.
    constexpr struct {U type,slot;P uid[11];} groups[]={
        {3,3,{0x1d59d0e80,0x1d59d0e0c,0x1d59d0e78,0x1d59d0e84,0x2aabd7388}},
        {6,8,{0x13a247985,0x2aabd7358,0x1d59d0de4,0x1d59d0de0,0x1d59d0ddc}},
        {2,4,{0x100014590,0x2c95b1062,0x1d59d0da8,0x2aabd7354,0x61403ce6f}},
        {2,9,{0x784ec41f,0x1d59d0db4,0x1d59d0db0,0x1d59d0dac,0x2aabd735c}},
        {1,2,{0x1d59d0dd4,0x1d59d0dcc,0x1d59d0dc0,0x1d59d0dc8,0x1d59d0dc4,0x1d59d0dd0,0x1d59d0dd8,0x1d59d0dbc,0x2aabd737c,0x2aabd7384}}
    };
    if(uid) for(const auto& row:groups) if(row.type==type)
        for(P x:row.uid)if(x==uid)return row.slot;
    return 0;
}
static U inspectModel(P h,P& uid) {
    if(!h || !(readAt<U>(h+0xc)&0x80000000u))return 0;
    const P obj=readAt(h);
    if(!obj || readAt<U>(obj+0x20)!=2 || readAt<BYTE>(obj+0x40,1) ||
       readAt<BYTE>(obj+0x42,1) || !readAt<BYTE>(obj+0x43))return 0;
    uid=readAt(h+0x10);
    return modelGroup(readAt<U>(obj+0x24),uid);
}
struct Preference {
    P owner=0,bySlot[10]{};
    void focus(P p){if(owner!=p){*this={};owner=p;}}
};
static Preference memory;
using Progress=bool(__fastcall*)(P,P*);
using Worn=U(__fastcall*)(P*,P*,BYTE*);
using Fits=U(__fastcall*)(P*,U,P*,BYTE*);
using Equip=U(__fastcall*)(P*,U,P*,BYTE,BYTE);
struct Model {
    P handle=0,uid=0;
    bool equipped=false;
};


struct Player {
    P user=0,actor=0;
    const char* find(P hud) {
        if(!hud || readAt(hud)!=base+slot-0x88 || !readAt(base+0x3207098)) return "HUD";
        if(readAt<BYTE>(hud+0xa8,1) || readAt<BYTE>(hud+0xc8,1))return "hotkey";
        user=game<FromPtr>(0x574470)(hud);
        if(!user || !readAt(user+0x128))return "no player";
        actor=game<FromPtr>(0x5327d0)(user);
        if(!actor || !readAt(actor+0x40) || !readAt(base+0x326a010) ||
           !readAt(base+0x3269f70) || !readAt(base+0x3265580) ||
           game<FromPtr>(0x532880)(actor)!=user)return "player context";
        return nullptr;
    }
    const char* permit(){
        P gate=0;
        game<Gate>(0x10d8660)(&actor,&gate);
        auto allow=game<Allowed>(0x1476fc0);
        if(!gate || !allow(gate,base+0x167a5d0) || !allow(gate,base+0x167a5b0) ||
           allow(gate,base+0xe62110))return "controls";
        P manager=readAt(base+0x3269ec0), pause=manager?readAt(manager+0x880):0;
        if(!pause || readAt<BYTE>(pause+0x680,1)) return "menu";
        P opts=readAt(base+0x3202000);
        if(!opts || !readAt(opts+0x170) || !readAt(base+0x2c4c258) ||
           !game<bool(__fastcall*)(P)>(0x1191a0)(opts)) return "wheel locked";
        U pw=9,pt=16;
        if(game<Pending>(0x10a3190)(&actor,&pw)!=0 ||
           game<Pending>(0x10a3050)(&actor,&pt)!=0)return "queue unknown";
        return pw!=9 || pt!=16?"stock request":nullptr;
    }
    Pair live() {
        U weapon=game<ReadSlot>(0x10efaa0)(&actor,false);
        if(weapon==9)weapon=none.id;
        else if(weapon==4 && !game<HasWeapon>(0x10f0780)(user,4))weapon=9;
        return {weapon,game<ReadSlot>(0x10efa40)(&actor,false)};
    }
    // Handles belong to the game and are only borrowed during this HUD tick.
    Model candidate[10]{};
    U ready=0,blocked=0,owned=0,fit=0,unavailable=0;
    // With these mutually exclusive classes, F looks up a stowed model
    // when the slot itself is empty. Never replace a blocked worn item.
    static bool stowable(U id){return id==2 || id==3 || id==8;}
    bool wearing(P h,BYTE& result) {
        result=0;
        return game<Worn>(0x1095590)(&actor,&h,&result)==0;
    }
    bool fits(P h) {
        BYTE ok=0;
        return game<Fits>(0x1094d40)(&actor,1,&h,&ok)==0 && ok;
    }
    void inventory() {
        if(!useInventory || !readAt(base+0x326a560))return;
        P prog=0;
        if(!game<Progress>(0x10ef860)(user,&prog) || !prog)return;
        P data=readAt(prog+0x40);
        U n=readAt<unsigned short>(prog+0x4a);
        if(!data || !n || n>4096)return;
        memory.focus(actor);
        for(U i=0;i<n;++i){
            P h=readAt(data+8*i),uid=0;
            U ui=inspectModel(h,uid);
            if(!ui)continue;
            const U bit=1u<<ui;
            owned|=bit;
            const bool stowed=(blocked&bit)!=0;
            if(stowed && (!stowable(ui) || (unavailable&bit)))continue;
            BYTE already=0;
            if(!wearing(h,already))continue;
            if(already)memory.bySlot[ui]=uid;
            if(stowed && already){
                unavailable|=bit;fit&=~bit;candidate[ui]={};continue;
            }
            if(ready&bit)continue;
            auto& m=candidate[ui];
            if(!already && (m.equipped || (m.handle && uid!=memory.bySlot[ui]) || !fits(h)))continue;
            m={h,uid,already!=0};
            fit|=bit;
        }
    }
    Available allowed(bool tools) {
        Available available{};
        for(int i=0;i<order.n;i++) {
            Item s=order.items[i];
            if(s.tool!=tools)continue;
            if(s.tool) {
                if(game<HasTool>(0x10eff40)(&actor,s.id,user) && !game<IsBlocked>(0x10f0120)(&actor,s.id))
                    available.include(s);
            } else if(game<IsBlocked>(0x10f0750)(&actor,physical(s.id))){
                blocked|=1u<<s.id;
                if(stowable(s.id) && game<HasWeapon>(0x10f05d0)(user,s.id))unavailable|=1u<<s.id;
            }
            else if(game<HasWeapon>(0x10f05d0)(user,s.id))ready|=1u<<s.id;
        }
        if(tools)return available;
        inventory();
        available.w=ready|fit;
        record("SLOTS ready=%x owned=%x fit=%x barred=%x heldBlocked=%x",ready,owned,fit,blocked,unavailable);
        return available;
    }
    U request(Item s) {
        if(s.tool)return game<Submit>(0x10f08e0)(&actor,s.id);
        const U slotId=physical(s.id);
        if(s.id>=10 || slotId>=9)return 101;
        const U bit=1u<<s.id;
        const bool stowed=game<IsBlocked>(0x10f0750)(&actor,slotId);
        if(stowed && (!useInventory || !stowable(s.id) || !(bit&blocked&owned&fit) ||
            ((ready|unavailable)&bit) || game<HasWeapon>(0x10f05d0)(user,s.id)))return 101;
        if(!(ready&(1u<<s.id))){
            P h=candidate[s.id].handle,uid=0;
            BYTE already=0;
            if(!h || inspectModel(h,uid)!=s.id || uid!=candidate[s.id].uid || !wearing(h,already))return 102;
            if(stowed && already)return 104;
            if(!already) {
                if(!fits(h))return 103;
                // Same checker and request as SelectWeapon. No direct bag edits.
                const U status=game<Equip>(0x1094b80)(&actor,1,&h,1,0);
                record("MODEL W%u uid=%llx status=%u",s.id,static_cast<unsigned long long>(uid),status);
                if(status)return status;
            }
        }
        return game<Submit>(0x10f0900)(&actor,slotId);
    }
};

struct Rider {
    Available menu{};
    P owner=0;
    Item requested=none;
    Time submitted=0;
    bool waiting=false,withTick=false;
    template<class Actor> void run(Actor& player,Time now) {
        if(owner!=player.actor){*this={};owner=player.actor;}
        Pair live=player.live();
        if(waiting) {
            if(live.wearing(requested)) {
                record("APPLIED %c%u live=W%u,T%u delay=%llums",requested.tag(),requested.id,
                       live.weapon,live.tool,now-submitted);
                sfx::play(indexOf(requested),withTick,now);
                display(requested,menu,now);waiting=false;
            } else if(now-submitted<350)return;
            else{
                record("NOT_CONFIRMED %c%u live=W%u,T%u",requested.tag(),requested.id,live.weapon,live.tool);
                waiting=false;discard(now);return;
            }
        }
        if(pendingSide() && now-directTime>240){
            record("SIDE expired");discard(now);return;
        }
        if((!pulses && !pendingSide()) || now-submitted<32)return;
        const Item button=direct;
        const bool side=pendingSide();
        direct=none;
        const int step=side?0:wheel.pop(now);
        pulses=wheel.steps;
        if(!side && !step)return;
        if(const char* reason=player.permit()){
            record("SKIP %s",reason);discard(now);return;
        }
        Available can=player.allowed(side || step<0);
        menu=can;
        Item choice=side?button:Cycle::choose(order,can,live,step);
        if(side){
            if(!can.has(choice)){
                record("SIDE unavailable T%u available=%x",choice.id,can.t);
                hide();return;
            }
            if(live.wearing(choice)){
                record("SIDE already selected T%u",choice.id);
                display(choice,can,now);return;
            }
        }
        if(choice==none) {
            record("NO_CHANGE live=W%u,T%u available=%x/%x",live.weapon,live.tool,can.w,can.t);
            discard(now);return;
        }
        U status=player.request(choice);
        record("STEP %+d live=W%u,T%u available=%x/%x request=%c%u status=%u",
               step,live.weapon,live.tool,can.w,can.t,choice.tag(),choice.id,status);
        if(!status){submitted=now;requested=choice;waiting=true;withTick=!side;}
        else discard(now);
    }
};
static Rider rider;
static int shellTile(U id){
    switch(id){case 0:return 25;case 1:return 26;case 2:return 27;case 7:return 28;default:return -1;}
}
static void navalApplied(U previous,U current,U next,Time now){
    const int active=shellTile(current);
    if(active<0)return;
    sfx::play(active,true,now);
    if(!showHud)return;
    qhud::Frame f{qhud::version,shellTile(previous),active,shellTile(next),now};
    AcquireSRWLockExclusive(&viewLock);view=f;ReleaseSRWLockExclusive(&viewLock);
    record("HUD N%u < N%u > N%u",previous,current,next);
}
#include "Naval.h"
static void handle(P hud) {
    if(!started) {
        InterlockedExchange(&started,1);
        record("HUD quick slots active");
    }
    const Time now=GetTickCount64();
    native.poll(now);
    if(down('F')||down('Q')||down(VK_TAB)||down(VK_ESCAPE))hide();
    if(naval::handle(hud,now)){
        rider={};return;
    }
    const bool active=pulses || rider.waiting || pendingSide();
    if(!active)return;
    if(const char* reason=protection()) {
        record("BLOCK %s",reason);rider={};discard(now,100);return;
    }
    Player player;
    if(const char* reason=player.find(hud)){
        record("SKIP %s",reason);rider={};discard(now);return;
    }
    if(active)rider.run(player,now);
}
static void __fastcall observe(P hud,P frame) {
    original(hud,frame);
    if(InterlockedCompareExchange(&busy,1,0))return;
    DWORD last=GetLastError();
    handle(hud);
    SetLastError(last);
    InterlockedExchange(&busy,0);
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
    if(pe.Signature!=IMAGE_NT_SIGNATURE || pe.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       pe.FileHeader.TimeDateStamp!=0x5cc07243 || pe.OptionalHeader.SizeOfImage!=0x38a5000 ||
       readAt(base+slot-8)!=base+0x1679e30 || readAt(base+slot)!=base+target ||
       readAt(base+slot+8)!=base+0x57efc0)return false;
    constexpr struct {P address,bytes;} sig[]={
        {0xa91380,0x00021f6812bc8041ULL},
        {0xa9138f,0x00021f5412bc8042ULL},
        {0xa92990,0x83485520245c8948ULL},
        {0xa912e0,0x4c000006e0898b48ULL},
        {0xa92ca3,0x838900021f50838bULL},
        {0xa91360,0xccc300021f30818bULL},
        {0xb0b720,0x48000006e0898b48ULL},
        {0x1095590,0x74894808245c8948ULL},
        {0x1094d40,0x6c894808245c8948ULL},
        {0x1094b80,0x6c894810245c8948ULL},
        {0x10ef860,0x8b4820ec83485740ULL},
        {0x10f0780,0x83485710245c8948ULL},
        {0x10f05d0,0x83485708245c8948ULL},
        {0x167aaa0,0x8b4820ec83485340ULL},
        {0x167ab50,0x8b4830ec83485740ULL},
        {0x574470,0x1d058b4828ec8348ULL},
        {0x5327d0,0xc3c0330375c98548ULL},
        {0x532880,0x854820ec83485340ULL},
        {0x10d8660,0x81485708245c8948ULL},
        {0x1476fc0,0x1279836628ec8348ULL},
        {0x10f05a0,0xda8b20ec83485340ULL},
        {0x10f0750,0xc6c28b4428ec8348ULL},
        {0x10eff40,0x44f9428d28ec8348ULL},
        {0x10f0120,0xc6c28b4428ec8348ULL},
        {0x10efaa0,0x44c720ec83485340ULL},
        {0x10efa40,0x44c720ec83485340ULL},
        {0x10a3190,0x81485708245c8948ULL},
        {0x10a3050,0x81485708245c8948ULL},
        {0x10f0900,0xccccccfffb316be9ULL},
        {0x10f08e0,0x0001ba0a750ffa83ULL},
        {0x1191a0,0x0f02b330b1058b48ULL}
    };
    for(const auto& s:sig)if(readAt(base+s.address)!=s.bytes)return false;
    return true;
}
static bool attach(void** address,Callback expectedFn) {
    DWORD old=0,tmp=0;
    original=expectedFn;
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

static void settings(const wchar_t* config) {
    char text[320]{};
    wchar_t value[320]{};
    auto n=GetPrivateProfileStringW(L"QuickSelect",L"Order",L"",value,_countof(value),config);
    if(n && n<_countof(value)-1)
        for(DWORD j=0;j<n;++j)text[j]=value[j]<128?static_cast<char>(value[j]):'?';
    if(!order.parse(text)){order.defaults();record("Using default order");}
    showHud=GetPrivateProfileIntW(L"QuickSelect",L"HUD",1,config)==1;
    useInventory=GetPrivateProfileIntW(L"QuickSelect",L"Inventory",1,config)==1;
    sideButtons=GetPrivateProfileIntW(L"QuickSelect",L"SideButtons",1,config)==1;
    swapButtons=GetPrivateProfileIntW(L"QuickSelect",L"SwapButtons",0,config)==1;
    reverseWheel=GetPrivateProfileIntW(L"QuickSelect",L"Reverse",0,config)==1;
}
static DWORD WINAPI start(void* module) {
    wchar_t exe[1024]{},path[1024]{},config[1024]{};
    DWORD len=GetModuleFileNameW(nullptr,exe,_countof(exe));
    if(!len || len>=_countof(exe))return 0;
    auto leaf=wcsrchr(exe,L'\\');
    if(!leaf || _wcsicmp(leaf+1,L"ACIII.exe"))return 0;
    len=GetModuleFileNameW(static_cast<HMODULE>(module),path,_countof(path));
    if(!len || len>=_countof(path)-40)return 0;
    leaf=wcsrchr(path,L'\\');
    if(!leaf)return 0;
    leaf[1]=0;
    wcscpy_s(config,path);wcscat_s(config,L"AC3_QuickSelect.ini");
    base=P(GetModuleHandleW(nullptr));
    HMODULE pinned=nullptr;
    if(!exactBuild(exe))record("SKIP unsupported executable");
    else if(!layoutMatches())record("SKIP unexpected layout");
    else if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN|GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
            reinterpret_cast<LPCWSTR>(module),&pinned))record("SKIP cannot pin");
    else {
        settings(config);
        if(!attach(reinterpret_cast<void**>(base+slot),game<Callback>(target))) {
            record("SKIP HUD slot not available");return 0;
        }
        heavyhud::install(config);
        sfx::setup(config);
        return 0;
    }
    
    return 0;
}
#ifndef QUICK_TEST
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        HANDLE worker=CreateThread(nullptr,0,start,instance,0,nullptr);
        if(worker)CloseHandle(worker);
    }
    return TRUE;
}
#endif
