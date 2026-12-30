#pragma once
// ACIII Remastered 450b76de...  Include in QuickSelect.cpp before handle().
// The native quick-slot view uses HUD+88 == 1 for the ship bank (+E4 vs +C4).
// SelectCannonAmmo (1D1AC40) accesses only its +50 owner, shared by both views.
// Use the game's command 7. Never write slot data or alter the +420 swivel slot.
namespace naval {
struct Signature {P address,bytes;};
constexpr Signature signatures[]={
    {0x167a900,0x4c0100000088be83ULL},
    {0x167a941,0x74c98548504e8b48ULL},
    {0x1679c00,0x000088813910428bULL},
    {0x167a959,0x49c084ffa75412e8ULL},
    {0x167a96d,0x0095e9ff72f82ee8ULL},
    {0x1fc1034,0x49ffffc695158d48ULL},
    {0x1fc1055,0x08bf80ffffd206e8ULL},
    {0x1fbd6d0,0x2406e8c02e41b60fULL},
    {0x1fbe36c,0x8d480000041c808bULL},
    {0x1d1ac40,0x8b4830ec83485540ULL},
    {0x1d1ac46,0x8548ea8b50498b48ULL},
    {0x1d1ac70,0xd08b48ff488e4be8ULL},
    {0x1d1ad33,0xc6000000074047c7ULL},
    {0x1d1ad60,0x7c8b48fe40869be8ULL},
    {0x1d1af91,0x8b480000041cb88bULL},
    {0x10efd70,0x83485708245c8948ULL},
    {0x10efde8,0x02fb83387601fb83ULL},
    {0x10efdf9,0x448b480d7507fb83ULL},
    {0x0daa1a0,0x83485708245c8948ULL},
    {0x0110370,0x74894808245c8948ULL},
    {0x05742e0,0x74c0854830418b48ULL},
    {0x11a3ac0,0xc301d73e11058b48ULL},
    {0x11a3840,0x4800000950918b48ULL},
    {0x0da1320,0x83485520245c8948ULL},
    {0x1fc0d93,0x7500000ed8a03844ULL},
    {0x119bad0,0x8d4830ec83485340ULL},
    {0x10d8660,0x81485708245c8948ULL},
    {0x1476fc0,0x1279836628ec8348ULL},
    {0x1fbe50c,0x7400000170863941ULL},
};
static bool matches() {
    for(auto s:signatures)if(readAt(base+s.address)!=s.bytes)return false;
    return true;
}
constexpr U invalid=255;
constexpr U shells[]={0,1,2,7}; // round, chain, grape, heated
static U adjacent(U mask,U current,int direction) {
    for(int i=0;i<4;i++)if(shells[i]==current){
        for(int distance=1;distance<4;distance++){
            const U id=shells[(i+4+direction*distance)%4];
            if(mask&(1u<<id))return id;
        }
    }
    return invalid;
}

struct Snapshot {
    P world=0,vessel=0,controller=0,user=0;
    U current=invalid;
    const char* inspect(P hud) {
        Player local{};
        if(const char* issue=local.find(hud))return issue;
        P manager=readAt(base+0x3269ec0), pause=manager?readAt(manager+0x880):0;
        if(!pause || readAt<BYTE>(pause+0x680,1))return "menu";
        P gate=0;
        game<Gate>(0x10d8660)(&local.actor,&gate);
        // Same input permission as naval shortcuts at 1FC1034.
        if(!gate || !game<Allowed>(0x1476fc0)(gate,base+0x1fbd6d0))return "ship controls";
        user=local.user;
        const P owner=readAt(hud+0x50), type=readAt(base+0x2f178d8);
        if(!owner || !readAt(owner+0x30) || !type)return "ship owner";
        world=game<FromPtr>(0x5742e0)(owner);
        if(!world || world!=readAt(user+0x70))return "ship world";
        using Lookup=P(__fastcall*)(P,P);
        const P system=game<Lookup>(0x110370)(world,type);
        const P ref=system?readAt(system+0x950):0;
        if(!ref || !(readAt<U>(ref+12)&0x80000000u))return "no vessel";
        vessel=readAt(ref);
        if(!vessel || !readAt(vessel+0x100) || !readAt(base+0x3202048))return "ship context";
        using Controller=P(__fastcall*)(P,bool);
        controller=game<Controller>(0xda1320)(vessel,false);
        const P entity=controller?readAt(controller+0x108):0;
        if(!entity || !readAt(entity+0x70) || readAt<BYTE>(controller+0xed8,1))return "helm inactive";
        current=readAt<U>(system+0x41c,invalid);
        if(current>2 && current!=7)return "unknown ammunition";
        return nullptr;
    }
    U available() const {
        using Test=bool(__fastcall*)(P,U);
        U bits=0;
        // The quick slots check availability before disabled state. Do not query
        // disabled state if the component was missing in the first check.
        for(U id:shells)if(game<Test>(0x10efd70)(world,id) && !game<Test>(0xdaa1a0)(user,id))
            bits|=1u<<id;
        return bits;
    }
};
struct Request {
    P vessel=0; // identity only. All live pointers are resolved again each frame.
    Time submitted=0;
    U before=invalid,wanted=invalid;
};
static Request request{};
static bool stop(Time now,const char* why,U current=invalid) {
    record("NAVAL STOP %s current=%u requested=%u",why,current,request.wanted);
    request={};discard(now);return true;
}
static bool handle(P hud,Time now) {
    const bool waiting=request.wanted!=invalid;
    if(!pulses && !pendingSide() && !waiting && !rider.waiting)return false;
    if(!hud || readAt<U>(hud+0x88,2)!=1) {
        if(waiting)return stop(now,"left helm");
        return false;
    }
    // Never let an on-foot shortcut or inventory experiment run in ship mode.
    if(pendingSide()){
        record("NAVAL SIDE ignored");
        discard(now);
    }
    if(!pulses && !waiting)return true;
    if(const char* why=protection())return stop(now,why);
    static const bool compatible=matches();
    if(!compatible)return stop(now,"layout mismatch");
    Snapshot ship{};
    if(const char* why=ship.inspect(hud))return stop(now,why,ship.current);
    const U current=ship.current;
    if(waiting){
        if(ship.vessel!=request.vessel)return stop(now,"vessel changed",current);
        if(now-request.submitted>1600)return stop(now,"timeout",current);
        if(current==request.before)return true;
        if(current!=request.wanted)return stop(now,"superseded",current);
        const U mask=ship.available();
        record("NAVAL APPLIED id=%u mask=%02X elapsed=%llu",current,mask,now-request.submitted);
        request.wanted=invalid;
        navalApplied(adjacent(mask,current,-1),current,adjacent(mask,current,1),now);
        return true;
    }
    if(now-request.submitted<32)return true;
    const int direction=wheel.pop(now);
    pulses=wheel.steps;
    if(!direction)return true;
    const U mask=ship.available();
    const U selectedAmmo=adjacent(mask,current,direction);
    if(selectedAmmo==invalid)return stop(now,"no alternative",current);
    const U queued=readAt<U>(ship.controller+0x170,invalid);
    record("NAVAL %s %u -> %u dir=%d mask=%02X controller=%u",
           queued==selectedAmmo?"WAIT":"REQUEST",current,selectedAmmo,direction,mask,queued);
    request={ship.vessel,now,current,selectedAmmo};
    if(queued!=selectedAmmo){
        using Select=void(__fastcall*)(P,U);
        game<Select>(0x1d1ac40)(hud,selectedAmmo);
    }
    return true;
}
}
