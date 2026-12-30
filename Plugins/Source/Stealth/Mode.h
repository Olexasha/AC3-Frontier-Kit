#pragma once
#include <cstdint>

namespace stance {
using Time = uint64_t;
struct Input {
    bool key, sprint, live;
};
// The controller queries the zone several times per tick. The second probe
// comes after its IsCrouched call, so only that probe confirms the posture.
enum class Stage { Off, Request, Low, Rise };
struct Mode {
    uintptr_t owner{},user{},world{};
    Stage stage=Stage::Off;
    Time last{},start{},confirmed{};
    bool held=true;
    bool want() const { return stage==Stage::Low || stage==Stage::Request; }
    bool bonus(Time now) const { return stage==Stage::Low && now-confirmed<=125; }
    bool expired(uintptr_t o,uintptr_t u,uintptr_t w,Time now) const {
        return owner!=o || user!=u || world!=w || now-last>400;
    }
    void bind(uintptr_t o,uintptr_t u,uintptr_t w,Time now,bool key){
        if(expired(o,u,w,now)){
            *this={};owner=o;user=u;world=w;held=key;
        }
        last=now;
    }
    bool canStart(Time now,Input keys,bool natural) const {
        return stage==Stage::Off && keys.live && !keys.sprint && !natural &&
               keys.key && !held && now==last;
    }
    void step(Time now,Input keys,bool natural,bool allowed){
        const bool tap=keys.key&&!held;
        held=keys.key;
        if(natural){stage=Stage::Off;return;}
        if(stage==Stage::Request && now-start>450)stage=Stage::Off;
        if(stage==Stage::Rise && now-start>1200)stage=Stage::Off;
        if(want() && (!keys.live || keys.sprint || tap)){
            stage=Stage::Rise;start=now;return;
        }
        if(stage==Stage::Off && allowed && keys.live && !keys.sprint && tap){
            stage=Stage::Request;start=now;
        }
    }
    void posture(Time now,bool low){
        if(low && want()){confirmed=now;stage=Stage::Low;}
        if(!low && (stage==Stage::Low || stage==Stage::Rise))stage=Stage::Off;
    }
};
}
