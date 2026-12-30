// Standalone test. The on-disk executable is mapped as data and never run.
#define STEALTH_TEST
#include "Stealth.cpp"
#include <cstdlib>
#include <initializer_list>
using namespace stealth;
static unsigned count=0;
static void check(bool result,int line){
    ++count;
    if(!result){printf("FAIL line %d case %u\n",line,count);std::exit(1);}
}
#define CHECK(x) check((x),__LINE__)

static const Input up{false,false,true},tap{true,false,true},sprint{false,true,true},paused{false,false,false};
static void edges(){
    for(U dt:{1u,8u,16u,50u,100u}){
        Mode m;
        Time t=2048;
        auto tick=[&](Input keys,bool natural=false){
            t+=dt;
            m.bind(8,9,10,t,keys.key);
            const bool allow=m.canStart(t,keys,natural);
            m.step(t,keys,natural,allow);
        };
        tick(tap);CHECK(!m.want());
        tick(up);tick(tap);CHECK(m.want() && !m.bonus(t));
        tick(tap);m.posture(t,true);CHECK(m.bonus(t));
        for(unsigned i=0;i<120;++i){
            tick(tap);m.posture(t,true);
            CHECK(m.bonus(t)&&m.want());
        }
        CHECK(!m.bonus(t+126));
        tick(up);tick(tap);CHECK(!m.bonus(t)&&m.stage==Stage::Rise);
        tick(tap);m.posture(t,false);CHECK(m.stage==Stage::Off);
        tick(tap);CHECK(!m.want());
        tick(up);tick(tap,true);CHECK(!m.want());tick(up);tick(tap);
        CHECK(m.want());m.posture(t,true);
        tick(sprint);CHECK(!m.bonus(t)&&!m.want());m.posture(t,false);
        tick(up);tick(tap);m.posture(t,true);
        tick(paused);CHECK(!m.bonus(t));m.posture(t,false);
        tick(tap);CHECK(m.want());m.posture(t,true);
        m.bind(8,99,10,t,false);CHECK(!m.bonus(t)&&!m.want());
        tick(up);tick(tap);m.posture(t,true);
        t+=500;tick(tap);CHECK(!m.bonus(t)&&!m.want());
        tick(up);tick(tap);
        for(U j=0;j<=500/dt;++j)tick(up);
        CHECK(!m.want());
    }
}
// Minimal synthetic memory image. Nothing here issues input or calls game code.
static BYTE* region;
static P alloc(P n){
    auto start=region;
    region+=((n+15)&~P(15));
    return P(start);
}
template<class T> void put(P addr,T val){std::memcpy(reinterpret_cast<void*>(addr),&val,sizeof(val));}
static P handle(P value){
    const P h=alloc(16);put(h,value);put(h+12,0x80000000u);return h;
}
static P self,user,world,kind,observer,state,crl,action,ids,pauseAt,controller,table,handleUser;
static void mock(){
    region=reinterpret_cast<BYTE*>(VirtualAlloc(nullptr,0x3800000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    CHECK(region!=nullptr);base=P(region);region+=0x10000;
    user=alloc(0x180);world=alloc(0x1000);self=alloc(0x1800)+0x1f0;observer=alloc(0x100);
    const P puppet=alloc(0x30);put(self-8,puppet);put(puppet+8,user);
    put(self,base+0x2812ef8);put(user+0x70,world);put(observer+0x70,world);
    const P players=alloc(0x38);controller=alloc(16);table=alloc(128);
    put(base+0x324c290,controller);put(world+0xcb8,players);put(players+8,table);put(table,user);
    const P mgr=alloc(0x840),row=alloc(0x48),entries=alloc(16),info=alloc(80);
    put(base+0x3265580,mgr);put(mgr,base+0x27de8e0);put(mgr+0x6d8,row);put(mgr+0x6e2,WORD(1));
    put(row,handle(world));put(row+8,entries);put(row+0x12,WORD(2));
    kind=alloc(48);put(kind,base+0x27e2148);
    put(entries+8,info);put(info,base+0x27de9f0);put(info+8,handle(kind));
    const P manager=alloc(0x890),pause=alloc(0x700);pauseAt=pause+0x680;
    put(base+0x3269ec0,manager);put(manager+0x880,pause);
    const P owner=alloc(0x120),fsm=alloc(0x300),data=alloc(40);
    action=owner+0x60;ids=alloc(128);put(owner,base+0x28158a8);put(action,base+0x2817920);
    put(owner+0x100,fsm);put(fsm+0x10,data);put(data,self-0x1f0);put(data+0x18,fsm);
    put(fsm+0x2b0,ids);put(fsm+0x2ba,WORD(6));put(ids+0x40,WORD(0x3e));put(ids+0x50,WORD(0x3f));
    crl=alloc(0x280);state=alloc(0x20);put(crl,base+0x28a9780);put(state+0x18,crl);
    handleUser=handle(user);put(crl+0xe0,handleUser);put(crl+0xb8,handle(observer));
    CHECK(character(world)==0 && local(user,world) && playing());
    CHECK(character(world+8)!=0 && !local(observer,world));
    CHECK(!local(user,0) && !resolve(0));
}
static bool cover=false,space=false,inLow=true;
static unsigned exits=0;
static bool __fastcall hasCover(P p){CHECK(p==self);return cover;}
static bool __fastcall clearance(P p){CHECK(p==action);return space;}
static bool __fastcall getPosture(P p){CHECK(p==action);return inLow;}
static bool __fastcall rise(P p){CHECK(p==action);inLow=false;++exits;return true;}
static void exercise(){
    zone=hasCover;crouched=getPosture;stand=rise;canStand=clearance;
    Time t=500;
    for(U id:{2u,5u,7u,11u,0xffffffffu}){
        put(kind+0x10,id);
        CHECK(!controlling(self,enter,false,t++,up));
        CHECK(!controlling(self,enter,false,t++,tap));CHECK(!mode.want());
    }
    put(kind+0x10,0u);
    CHECK(!controlling(self,enter,false,t++,up));
    CHECK(!controlling(self,enter+1,false,t++,tap));
    CHECK(!controlling(self,area,false,t++,tap));
    CHECK(controlling(self,enter,false,t++,tap));
    CHECK(!mode.bonus(t));
    CHECK(!controlling(self,area,false,t++,tap));CHECK(mode.bonus(t));
    CHECK(controlling(self,keep,false,t++,tap));
    CHECK(controlling(self,enter,false,t++,up));
    CHECK(!controlling(self,enter,false,t++,tap));CHECK(!mode.bonus(t));
    CHECK(posture(action,true,t++));CHECK(exits==0);
    space=true;cover=true;CHECK(posture(action,true,t++));CHECK(exits==0);
    cover=false;put(ids+0x50,WORD(0x43));CHECK(posture(action,true,t++));CHECK(exits==0);
    put(ids+0x50,WORD(0x3f));CHECK(!posture(action,true,t++));CHECK(exits==1);
    CHECK(!mode.want() && mode.stage==Stage::Off);
    CHECK(controlling(self,enter,true,t++,up));
    CHECK(controlling(self,enter,true,t++,tap));CHECK(!mode.want());
    CHECK(!controlling(self,enter,false,t++,up));
    CHECK(controlling(self,enter,false,t++,tap));
    CHECK(posture(action,true,t++));CHECK(mode.bonus(t));
    CHECK(!posture(action,false,t++));CHECK(!mode.want()&&!mode.bonus(t));
    put(table,observer);
    CHECK(!controlling(self,enter,false,t++,up));CHECK(!controlling(self,enter,false,t++,tap));
    put(table,user);
    CHECK(!controlling(self,enter,false,t++,up));
    CHECK(!controlling(self,enter,false,t++,Input{true,true,true}));
    CHECK(!mode.want());
    CHECK(!controlling(self,enter,false,t++,up));
    CHECK(!controlling(self,enter,false,t++,Input{true,false,false}));
    CHECK(!mode.want());
    CHECK(!controlling(self,enter,false,t++,up));
    CHECK(controlling(self,enter,false,t++,tap));
    CHECK(controlling(self,keep,false,t++,tap));
    CHECK(mode.bonus(t));
    CHECK(controlling(self,area,true,t++,up));
    CHECK(!mode.want() && !mode.bonus(t));
    CHECK(controlling(self,enter,false,t++,tap));
    CHECK(mode.want());
}
static void layoutTest(const wchar_t* path){
    CHECK(exactBuild(path));
    HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,
                            OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    CHECK(file!=INVALID_HANDLE_VALUE);
    HANDLE section=CreateFileMappingW(file,nullptr,PAGE_READONLY|SEC_IMAGE_NO_EXECUTE,0,0,nullptr);
    CHECK(section);
    auto image=MapViewOfFile(section,FILE_MAP_READ,0,0,0);
    CHECK(image);
    auto dos=reinterpret_cast<IMAGE_DOS_HEADER*>(image);
    auto pe=reinterpret_cast<IMAGE_NT_HEADERS64*>(P(image)+dos->e_lfanew);
    // The Windows image section can hold fixups for the randomized base
    // recorded in OptionalHeader, different from this non-executable view.
    const P relocated=pe->OptionalHeader.ImageBase;
    CHECK(relocated && compatible(P(image),relocated));
    CHECK(!compatible(P(image),relocated+8));
    UnmapViewOfFile(image);CloseHandle(section);CloseHandle(file);
    printf("Game SHA, %zu signatures and %zu vtable entries OK\n",_countof(signatures),_countof(pointers));
}

static unsigned calls=0;
static bool migrate=false;
static U which;
static float expect;
static void __fastcall fake(P s,P e){
    ++calls;CHECK(s==state && e==7);
    const P field=crl+0x1f8+4*which;
    CHECK(bits(read<float>(field))==bits(expect));
    if(migrate)put(field,1.25f);
}
static void rates(){
    original[0]=original[1]=fake;
    mode.user=user;mode.world=world;mode.owner=self;mode.confirmed=800;mode.stage=Stage::Low;
    for(which=0;which<2;++which){
        const P vt=base+(which?0x28a8c90:0x28a8ce0);put(state,vt);
        const P field=crl+0x1f8+4*which;
        auto run=[&](float v,bool active,Time t=800){
            expect=active?3*v:v;
            put(field,v);const unsigned before=calls;
            meter(which,state,7,t);
            CHECK(calls==before+1);
            CHECK(bits(read<float>(field))==bits(migrate?1.25f:v));
        };
        for(float v:{0.001f,0.12f,0.5f,1.0f,1.3f,3.75f})run(v,true);
        for(float v:{0.f,0.0005f,-1.f,1e8f,INFINITY,NAN})run(v,false);
        put(pauseAt,BYTE(1));run(2,false);put(pauseAt,BYTE(0));
        put(handleUser+12,0u);run(2,false);put(handleUser+12,0x80000000u);
        put(table,observer);run(2,false);put(table,user);
        put(handleUser,observer);run(2,false);put(handleUser,user);
        put(observer+0x70,P(0));run(2,false);put(observer+0x70,world);
        put(state,vt+8);run(2,false);put(state,vt);
        put(crl,base);run(2,false);put(crl,base+0x28a9780);
        run(2,false,926);run(2,true,925);
        mode.stage=Stage::Off;run(2,false);mode.stage=Stage::Request;run(2,false);
        mode.stage=Stage::Rise;run(2,false);mode.stage=Stage::Low;
        migrate=true;run(2,true);migrate=false;
    }
}
static void conflicts(){
    constexpr P slots[]={0x301e138,0x301e5e8,0x2817940,0x2813438};
    constexpr P stock[]={0x188f340,0x1891e40,0xe6b800,0x123e860};
    for(unsigned fail=0;fail<=4;++fail){
        for(unsigned i=0;i<4;++i)put(base+slots[i],base+stock[i]+(i==fail));
        CHECK(attach()==(fail==4));
        CHECK(enabled==(fail==4));
        if(fail==4)break;
        for(unsigned i=0;i<4;++i)CHECK(read(base+slots[i])==base+stock[i]+(i==fail));
    }
    CHECK(VirtualFree(reinterpret_cast<void*>(base),0,MEM_RELEASE));
}
int wmain(int argc,wchar_t** argv){
    CHECK(argc==2 && start(nullptr)==0);layoutTest(argv[1]);
    CHECK(physicalKey(L'X')==0x2d && physicalKey(L'x')==0x2d);
    CHECK(physicalKey(L'C')==0x2e && physicalKey(L'c')==0x2e);
    CHECK(physicalKey(L'!')==0x2d && physicalKey(0)==0x2d);
    configure(GetModuleHandleW(nullptr));
    CHECK(toggleKey==0x2d);
    HKL layouts[32]{};
    const int n=GetKeyboardLayoutList(32,layouts);
    for(int i=0;i<n;++i){
        const unsigned lang=LOWORD(P(layouts[i]));
        if(lang==0x409 || lang==0x419){
            CHECK(MapVirtualKeyExW(0x2d,MAPVK_VSC_TO_VK_EX,layouts[i])=='X');
            CHECK(MapVirtualKeyExW(0x2e,MAPVK_VSC_TO_VK_EX,layouts[i])=='C');
            printf("Keyboard layout %04x: C OK\n",lang);
        }
    }
    edges();mock();exercise();rates();conflicts();
    printf("Stealth: %u checks passed, %u meter calls\n",count,calls);
    return 0;
}
