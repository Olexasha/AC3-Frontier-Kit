// Standalone MSVC test. No calls into ACIII.exe or the live plugin.
#if __has_include("Cycle.h")
#include "Cycle.h"
#else
#include "../Cycle.h"
#endif
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>
using namespace qs;
using P=uintptr_t;
using BYTE=unsigned char;
using FromPtr=P(__fastcall*)(P);
using Gate=U(__fastcall*)(P*,P*);
using Allowed=bool(__fastcall*)(P,P);
static constexpr P base=0x140000000,view=0x10000,subject=0x20000,arena=0x30000;
static constexpr P sys=0x40000,ctrl=0x50000,testVessel=0x60000,ownerId=0x70000;
static constexpr P refId=0x80000,managerId=0x90000,pauseId=0xa0000;
static std::unordered_map<P,P> memory;
template<class T=P> static T readAt(P p,T fallback=T{}){
    return memory.count(p)?T(memory.at(p)):fallback;
}
static qs::Input wheel;
static int pulses;
static bool side,controls=true,menu;
static struct {bool waiting;} rider{};
static const char* protection(){return menu?"menu":nullptr;}
static void discard(Time){wheel={};pulses=0;side=false;}
static bool pendingSide(){return side;}
static void record(const char*,...){}
struct Player {
    P actor=42,user=subject;
    const char* find(P hud){return hud==view?nullptr:"HUD";}
};
static U enabled=0x87,disabled=0,calls,last,previousId,currentId,nextId,applied;
static void navalApplied(U a,U b,U c,Time) {previousId=a;currentId=b;nextId=c;applied++;}
static P getWorld(P who){assert(who==ownerId);return arena;}
static U getGate(P* who,P* result){assert(*who==42);*result=3;return 0;}
static bool allowed(P who,P kind){assert(who==3 && kind==base+0x1fbd6d0);return controls;}
static P lookup(P where,P kind){assert(where==arena && kind==5);return sys;}
static P controller(P who,bool flag){assert(who==testVessel && !flag);return ctrl;}
static bool owns(P where,U id){assert(where==arena && id<8);return (enabled&(1u<<id))!=0;}
static bool blocked(P who,U id){
    assert(who==subject && owns(arena,id));return (disabled&(1u<<id))!=0;
}
static void selectAmmo(P hud,U id){
    assert(hud==view && !menu && controls && !blocked(subject,id));
    calls++;last=id;
}
static P mock(P address) {
    switch(address){
        case 0x5742e0:return P(&getWorld);
        case 0x10d8660:return P(&getGate);
        case 0x1476fc0:return P(&allowed);
        case 0x110370:return P(&lookup);
        case 0xda1320:return P(&controller);
        case 0x10efd70:return P(&owns);
        case 0xdaa1a0:return P(&blocked);
        case 0x1d1ac40:return P(&selectAmmo);
        default:abort();
    }
}
template<class T>static T game(P address){return reinterpret_cast<T>(mock(address));}
#include "Naval.h"
static bool tick(Time at,int detents=0){
    if(detents)wheel.push(120*detents,1,at);
    pulses=wheel.steps;
    return naval::handle(view,at);
}
int main(){
    assert(!naval::matches());
    for(auto s:naval::signatures)memory[base+s.address]=s.bytes;
    assert(naval::matches());
    memory[view+0x88]=2;
    assert(!tick(100,1) && pulses==1);
    discard(100);
    memory[view+0x88]=1;
    memory[base+0x3269ec0]=managerId;
    memory[managerId+0x880]=pauseId;
    memory[pauseId+0x680]=0;
    memory[view+0x50]=ownerId;
    memory[ownerId+0x30]=1;
    memory[base+0x2f178d8]=5;
    memory[subject+0x70]=arena;
    memory[sys+0x950]=refId;
    memory[refId+12]=0x80000000;
    memory[refId]=testVessel;
    memory[testVessel+0x100]=1;
    memory[base+0x3202048]=1;
    memory[ctrl+0x108]=testVessel;
    memory[testVessel+0x70]=arena;
    memory[ctrl+0xed8]=0;
    memory[sys+0x41c]=0;
    side=true;
    assert(tick(200) && !side);
    menu=true;
    assert(tick(300,1) && !pulses);
    menu=false;
    memory[pauseId+0x680]=1;
    assert(tick(400,-1) && !pulses);
    memory[pauseId+0x680]=0;
    controls=false;
    assert(tick(500,1) && !pulses);
    controls=true;
    memory[ctrl+0xed8]=1;
    assert(tick(600,1) && !pulses);
    memory[ctrl+0xed8]=0;
    memory[refId+12]=0;
    assert(tick(700,1) && !pulses);
    memory[refId+12]=0x80000000;
    memory[sys+0x41c]=4;
    assert(tick(800,1) && !pulses);
    memory[sys+0x41c]=0;
    enabled=1;
    assert(tick(900,-1) && !pulses && !calls && !applied);
    enabled=0x87;
    assert(tick(1000,-1) && calls==1 && last==7 && !applied);
    assert(tick(1010) && !applied && calls==1);
    memory[sys+0x41c]=7;
    assert(tick(1020) && applied==1 && previousId==2 && currentId==7 && nextId==0);
    enabled=0x83;disabled=0x80;
    assert(tick(1100,2) && last==0 && calls==2 && pulses==1);
    memory[sys+0x41c]=0;
    assert(tick(1110) && applied==2 && previousId==1 && nextId==1);
    assert(tick(1140) && last==1 && calls==3 && !pulses);
    memory[sys+0x41c]=1;
    assert(tick(1150) && applied==3 && previousId==0 && nextId==0);
    assert(tick(1200,1) && last==0 && calls==4);
    assert(tick(2900) && applied==3 && naval::request.wanted==255);
    assert(tick(3000,2) && calls==5);
    memory[view+0x88]=2;
    assert(tick(3040) && !pulses && naval::request.wanted==255);
    assert(!tick(3100,1));
    discard(3100);
    memory[view+0x88]=1;
    memory[ctrl+0x170]=0;
    assert(tick(3200,1) && naval::request.wanted==0 && calls==5);
    memory[sys+0x41c]=2;
    assert(tick(3240) && applied==3 && naval::request.wanted==255);
    memory[subject+0x70]=0;
    assert(tick(3300,-1) && calls==5 && !pulses);
    puts("Naval OK: land passthrough, helm, side keys, controls, menu, ownership, upgrades, forward/reverse, readback, timeout, mode transition, duplicate request and override");
}
