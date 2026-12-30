#define BAM_TEST
#include "Combat.cpp"
#include <cassert>
#include <initializer_list>
static Selector selector;
static Rule entries[7];
static BYTE manager[0x520],owner[0xc0],trainee[0x60];
static P actor=0x202ce8a4f, record=P(owner),flags;
static U skill[6]={2,16,22,42,33,31},calls;
static P getActor(P a) {assert(a==actor);return P(trainee);}
static void setPtr(void* dst,P ptr) {memcpy(dst,&ptr,8);}
static void array(void* dst,P ptr,unsigned short n) {
    Array a{ptr,n,n};memcpy(dst,&a,12);
}
static U idsShoot[5][2]={{16,42},{42},{22},{2},{7}};
static U idsSpecial[7][2]={{16,41},{41},{16,40},{40},{16,42},{42},{39}};
static void reset(bool shoot) {
    selector={};selector.table=base+slot-0x68;
    selector.fallback=999;
    unsigned short n=shoot?5:7;
    selector.rules={P(entries),n,n};
    for(U i=0;i<n;++i) {
        auto id=shoot?idsShoot[i]:idsSpecial[i];
        unsigned short count=id[1]?2:1;
        bool check=id[1]==42;
        entries[i]={{P(id),count,count},check?0x400000ULL:0,check?3u:0u,0,100+i};
    }
    array(manager+0x500,P(&record),1);
    setPtr(owner,base+0x2983488);
    setPtr(owner+0x70,actor);
    setPtr(trainee+0x48,actor);
    array(trainee+0x28,P(skill),6);
    owner[0xac]=5;
    flags=charged;
}
static bool filtered;
static P __fastcall dummy(P self,P pf,P ac,BYTE mode) {
    assert(pf==P(&flags) && ac==actor && mode==73);
    assert(filtered==(self!=P(&selector)));
    ++calls;
    SetLastError(83);
    auto s=reinterpret_cast<Selector*>(self);
    if(!filtered) return 888;
    assert(s->fallback==999 && s->table==selector.table && s->rules.n+2==selector.rules.n);
    auto rules=reinterpret_cast<Rule*>(s->rules.ptr);
    for(U i=0;i<s->rules.n;++i) {
        U index=selector.rules.n==5 || i>=4?i+2:i;
        assert(!memcmp(&rules[i],&entries[index],sizeof(Rule)));
    }
    for(U i=0;i<s->rules.n;++i) {
        bool ok=true;
        const U* req=reinterpret_cast<U*>(rules[i].skills.ptr);
        for(U j=0;j<rules[i].skills.n;++j) if(!has(skill,6,req[j])) ok=false;
        if(ok) return rules[i].child;
    }
    return s->fallback;
}
static void run(bool change,P expected=888) {
    filtered=change;
    Rule old[7];memcpy(old,entries,sizeof(old));
    Selector before=selector;
    U call=calls;
    assert(route(P(&selector),P(&flags),actor,73,P(manager))==expected);
    assert(GetLastError()==83 && calls==call+1);
    assert(!memcmp(&before,&selector,sizeof(selector)));
    assert(!memcmp(old,entries,sizeof(old)));
}
int wmain(int argc,wchar_t** argv) {
    assert(argc==2 && exactBuild(argv[1]) && !exactBuild(argv[0]));
    assert(start(nullptr)==0);
    assert(!layoutMatches());
    void* vptr=nullptr;
    assert(!attach(&vptr,dummy) && !vptr);
    vptr=reinterpret_cast<void*>(dummy);
    assert(attach(&vptr,dummy) && vptr==reinterpret_cast<void*>(&observe));
    findTrainee=getActor;
    for(bool shoot:{true,false}) {
        reset(shoot);
        run(true,shoot?102:999);
        flags=0;run(true,shoot?102:999);
        flags=resistsOpen;run(true,shoot?102:999);
        skill[2]=33;run(true,shoot?103:999);skill[2]=22;
        for(BYTE key=0;key<5;++key){owner[0xac]=key;run(false);}
        owner[0xac]=5;
        skill[3]=0;run(false);skill[3]=42;
        setPtr(owner,base+0x27fbd90);run(false);
        reset(shoot);setPtr(owner+0x70,12345);run(false);
        reset(shoot);entries[0].mask=12345;run(false);
        reset(shoot);entries[2].skills.ptr=1;run(false);
        reset(shoot);selector.rules.n=8;run(false);
        reset(shoot);selector.table=1;run(false);
        reset(shoot);selector.fallback=0;run(false);
    }
    reset(false);skill[4]=41;run(true,100);
    reset(true);skill[4]=33;
    skill[0]=0;skill[2]=3;run(false);
    printf("PASS %u selector calls, verified dispatch, isolation and unchanged tables\n",calls);
    return 0;
}
