// Isolate the foreground window and key state from the desktop running the test.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
static bool focused=true;
static int held=0;
static HWND fixtureWindow(){return focused?HWND(uintptr_t(1)):nullptr;}
static DWORD fixtureThread(HWND,DWORD* pid){*pid=GetCurrentProcessId();return GetCurrentThreadId();}
static BOOL fixtureMinimized(HWND){return FALSE;}
static SHORT fixtureKey(int vk){return vk==held?SHORT(-32768):0;}
#define GetForegroundWindow fixtureWindow
#define GetWindowThreadProcessId fixtureThread
#define IsIconic fixtureMinimized
#define GetAsyncKeyState fixtureKey
#define QUICK_TEST
#include "QuickSelect.cpp"
#include <cassert>
#include <initializer_list>
static unsigned checks=0;
static void check(bool result){++checks;if(!result){printf("FAIL %u\n",checks);exit(1);}}
static void pulse(int step,Time now){
    discard(now);
    wheel.push(step*120,1,now);
    pulses=wheel.steps;
}
struct Fake {
    P actor=42; Pair state{0,2};
    Available all{};
    const char* reason=nullptr;
    U submitted=0,status=0;
    Item msg=none;
    const char* permit(){return reason;}
    Pair live(){return state;}
    Available allowed(bool){return all;}
    U request(Item s){msg=s;submitted++;return status;}
};
// No WM_INPUT/WM_MOUSEWHEEL is delivered in this scenario.
// The values and layout are those written by ACIII's mouse polling code.
struct DeviceFixture {
    P root{};
    alignas(8) BYTE input[0x68]{},core[0x20]{},pad[0x1900]{},mouse[0x221a0]{};
    static void set(BYTE* p,P value){std::memcpy(p,&value,sizeof(value));}
    void connect(){
        base=P(&root)-0x324c290;
        root=P(input);
        set(input,base+0x278a490);
        set(input+0x10,P(core));
        set(core+8,P(pad));
        set(pad,base+0x2791170);
        set(pad+0x6e0,P(mouse));
        set(mouse,base+0x278b2f0);
        mouse[0x22198]=1;
    }
    void sample(int dz,int prior=0) {
        std::memcpy(mouse+0x21f30,&dz,4);
        std::memcpy(mouse+0x21f50,&dz,4);
        std::memcpy(mouse+0x21f64,&prior,4);
    }
};
static DeviceFixture device;
static void cachedWheelTest(){
    device.connect();discard(0);
    device.sample(0);handle(0);
    device.sample(60);handle(0);
    printf("No window messages: cached mouse delta 60, pending %d\n",wheel.part);
    check(wheel.part==60 && !pulses);
    device.sample(0,60);handle(0);
    device.sample(60);handle(0);
    check(observed==1);
    discard(0);base=0;
}
static void nativeCycleTest() {
    device.connect();discard(0);
    device.sample(0);native.poll(1000);
    Fake local;
    for(Item item:stock)local.all.include(item);
    Rider test{};
    device.sample(120);native.poll(1050);
    native.poll(1051);
    check(pulses==1 && wheel.part==0);
    test.run(local,1051);
    check(local.submitted==1 && local.msg==Item{false,7});
    local.state.weapon=7;test.run(local,1060);
    check(!test.waiting && view.active==7);
    device.sample(0,120);native.poll(1070);
    device.sample(-120);native.poll(1100);test.run(local,1100);
    check(local.msg==Item{true,3} && local.submitted==2);
    local.state.tool=3;test.run(local,1110);
    device.sample(0,-120);native.poll(1111);
    device.sample(-120);native.poll(1150);test.run(local,1150);
    check(local.msg==Item{true,6} && local.submitted==3);
    local.state.tool=6;test.run(local,1160);
    check(!test.waiting && stock[view.active]==Item{true,6});
    // A scroll in the old menu or another window is never delivered after release.
    for(int key:{int('F'),int('Q'),int('1'),int('4'),VK_RBUTTON,VK_TAB,0}) {
        device.sample(0);native.poll(1200);
        held=key;focused=key!=0;
        device.sample(120);native.poll(1500);
        held=0;focused=true;
        native.poll(1650);
        check(!pulses && wheel.part==0);
    }
    device.sample(0);native.poll(1700);
    device.sample(240);native.poll(1710);
    check(pulses==2);
    device.root=0;native.poll(1711);check(!pulses);
    device.connect();
    device.mouse[0x22198]=0;native.poll(1800);check(!pulses);
    device.connect();device.sample(-120);
    device.mouse[0x21f50]=0;native.poll(1810);check(!pulses);
    device.sample(0);native.poll(1900);
    reverseWheel=true;device.sample(120);native.poll(2000);check(pulses==-1);
    reverseWheel=false;discard(0);base=0;
}
// Real Player inventory and request paths. In this fixture, 0x188 are
// unavailable current slots, but two acquired models can be put on.
namespace invtest {
    static P active[5],worn;
    static U mask=0x17,bar=0x188,can=0x318,putOn,requested;
    alignas(8) static BYTE prog[0x60],body[5][80],ref[5][32];
    static P root=1;
    static bool has(P,U id){return (mask&(1u<<id))!=0;}
    static bool disabled(P*,U id){return (bar&(1u<<id))!=0;}
    static bool get(P,P* p){*p=P(prog);return true;}
    static U wearing(P*,P* ph,BYTE* on){*on=(*ph==worn);return 0;}
    static U fits(P*,U mode,P* ph,BYTE* ok){
        P uid=0;
        *ok=mode==1 && ((can>>inspectModel(*ph,uid))&1u);return 0;
    }
    static U equip(P*,U mode,P* ph,BYTE first,BYTE second){
        if(mode!=1 || !first || second)return 2;
        P uid=0;putOn=inspectModel(*ph,uid);return 0;
    }
    static U submit(P*,U id){requested=id;return 0;}
    static void run(){
        const P saved=base;base=P(&root)-0x326a560;
        const P ids[]={0x1d59d0e84,0x1d59d0de4,0x1d59d0dac};
        const P types[]={3,6,2};
        for(int j=0;j<3;j++){
            active[j]=P(ref[j]);DeviceFixture::set(ref[j],P(body[j]));
            DeviceFixture::set(ref[j]+0x10,ids[j]);
            DeviceFixture::set(body[j]+0x20,2ull|(types[j]<<32));
            ref[j][15]=128;body[j][0x43]=1;
        }
        DeviceFixture::set(prog+0x40,P(active));prog[0x4a]=3;
        Player p{};p.actor=333;
        auto allow=p.allowed(false);
        printf("From 0x17 with two stowed classes and a dagger: available=%x\n",allow.w);
        check(allow.w==0x31f && p.blocked==0x188);
        for(U id:{3u,8u}){
            putOn=requested=0;
            check(!p.request({false,id}) && putOn==id && requested==id);
        }
        can=0x200;
        putOn=requested=0;
        check(p.request({false,3})!=0 && !putOn && !requested);
        Player bad{};check(bad.allowed(false).w==0x217);
        can=0x318;worn=active[0];
        Player already{};check(already.allowed(false).w==0x317);
        check(p.request({false,3})!=0 && !putOn && !requested);
        worn=0;mask|=8;
        Player blocked{};check(blocked.allowed(false).w==0x317);
        mask=0x17;bar|=4;
        Player sword{};check(!(sword.allowed(false).w&4));
        useInventory=false;bar=0x188;
        Player off{};check(off.allowed(false).w==0x17);
        useInventory=true;
        // Regression fixture: ready=303, barred=8c, owned=31c. Stowing a sword
        // for the heavy weapon must not remove it from the cycle permanently.
        active[3]=P(ref[3]);DeviceFixture::set(ref[3],P(body[3]));
        DeviceFixture::set(ref[3]+0x10,0x1d59d0dc4);
        DeviceFixture::set(body[3]+0x20,2ull|(1ull<<32));ref[3][15]=128;body[3][0x43]=1;
        active[4]=P(ref[4]);DeviceFixture::set(ref[4],P(body[4]));
        DeviceFixture::set(ref[4]+0x10,0x1d59d0da8);
        DeviceFixture::set(body[4]+0x20,2ull|(2ull<<32));ref[4][15]=128;body[4][0x43]=1;
        prog[0x4a]=5;mask=0x303;bar=0x8c;can=0x31c;worn=active[1];
        Player recover{};U after=recover.allowed(false).w;
        printf("After equipping the club: available=%x\n",after);
        check(after==0x31f && recover.owned==0x31c);
        putOn=requested=0;
        check(!recover.request({false,2}) && putOn==2 && requested==2);
        can=0x318;
        Player denied{};check(denied.allowed(false).w==0x31b);
        putOn=requested=0;
        check(recover.request({false,2})!=0 && !putOn && !requested);
        can=0x31c;worn=active[3];
        Player restricted{};check(restricted.allowed(false).w==0x31b);
        mask=0x307;worn=0;
        Player equipped{};check(equipped.allowed(false).w==0x31b);
        base=saved;memory={};
    }
}
static P fixtureRva(P rva) {
    using namespace invtest;
    switch(rva){
        case 0x10f0750:return P(&disabled);
        case 0x10f05d0:return P(&has);
        case 0x10ef860:return P(&get);
        case 0x1095590:return P(&wearing);
        case 0x1094d40:return P(&fits);
        case 0x1094b80:return P(&equip);
        case 0x10f0900:return P(&submit);
    }
    printf("Unexpected call %llx\n",static_cast<unsigned long long>(rva));std::abort();
}
static void sideInputTest() {
    Fake local;
    local.state={1,3};local.all={0x31f,0x376a};
    device.connect();discard(0);device.sample(0);
    Rider test{};
    auto buttons=[](unsigned state,unsigned prev,Time tick){
        device.mouse[0x21f57]=(state&1)?128:0;
        device.mouse[0x21f58]=(state&2)?128:0;
        device.mouse[0x21f6b]=(prev&1)?128:0;
        device.mouse[0x21f6c]=(prev&2)?128:0;
        native.poll(tick);
    };
    buttons(0,0,5000);
    buttons(2,0,5050);test.run(local,5050);
    printf("Front click requests %c%u\n",local.msg.tag(),local.msg.id);
    check(local.submitted==1 && local.msg==Item{true,1});
    local.state.tool=1;
    buttons(2,0,5066);test.run(local,5066);
    check(!test.waiting && stock[view.active]==Item{true,1});
    buttons(2,2,5200);test.run(local,5200);check(local.submitted==1);
    buttons(0,2,5240);buttons(1,0,5300);test.run(local,5300);
    check(local.submitted==2 && local.msg==Item{true,5});
    local.state.tool=5;test.run(local,5316);
    check(!test.waiting && stock[view.active]==Item{true,5});
    buttons(0,1,5350);buttons(1,0,5400);test.run(local,5400);
    check(local.submitted==2 && !test.waiting && view.stamp==5400);
    // F, aiming, modifiers, other windows, simultaneous presses and blocked game states.
    for(int key:{int('F'),int('Q'),int('1'),int('4'),VK_RBUTTON,VK_TAB,VK_ESCAPE,VK_MENU,VK_CONTROL,0}) {
        buttons(0,2,5500);held=key;focused=key!=0;
        buttons(2,0,5700);test.run(local,5700);
        held=0;focused=true;
        buttons(2,0,5900);test.run(local,5900);
        check(local.submitted==2);
    }
    buttons(0,2,6020);buttons(3,0,6100);test.run(local,6100);check(local.submitted==2);
    local.reason="controls";
    buttons(0,3,6110);buttons(2,0,6200);test.run(local,6200);
    local.reason=nullptr;
    buttons(2,2,6350);test.run(local,6350);check(local.submitted==2);
    local.all.t=0x374a;local.state.tool=3;
    buttons(0,2,6400);buttons(1,0,6500);test.run(local,6500);
    check(local.submitted==2 && !test.waiting);
    buttons(0,1,6600);buttons(2,0,6700);test.run(local,7100);check(local.submitted==2);
    // A button wins over a simultaneous scroll or queued steps.
    device.sample(240);buttons(0,2,7200);check(pulses==2);
    device.sample(120);buttons(2,0,7250);test.run(local,7250);
    check(!pulses && local.msg==Item{true,1} && local.submitted==3);
    local.state.tool=1;buttons(2,0,7270);test.run(local,7270);
    check(!test.waiting && !pulses);
    device.sample(0);buttons(0,2,7300);
    local.all.t=0x376a;swapButtons=true;
    buttons(2,0,7400);test.run(local,7400);
    check(local.submitted==4 && local.msg==Item{true,5});
    local.state.tool=5;test.run(local,7440);
    buttons(0,2,7500);buttons(1,0,7600);test.run(local,7600);
    check(local.submitted==5 && local.msg==Item{true,1});
    local.state.tool=1;test.run(local,7650);swapButtons=false;
    buttons(0,1,7700);
    sideButtons=false;buttons(1,0,7800);test.run(local,7800);check(local.submitted==5);
    sideButtons=true;buttons(0,1,7900);
    buttons(1,1,8000);test.run(local,8000);check(local.submitted==5);
    buttons(0,1,8100);
    discard(0);base=0;
}
int wmain(int argc,wchar_t** argv){
    wchar_t exe[1024]{};
    check(GetModuleFileNameW(nullptr,exe,_countof(exe))!=0);
    check(!exactBuild(exe));check(start(nullptr)==0);
    check(argc==2 && exactBuild(argv[1]));
    settings(L"..\\AC3_QuickSelect.ini");
    check(order.n==count && count==25 && !reverseWheel);
    for(int i=0;i<count;++i)check(order.items[i]==stock[i]);
    Order invalid{};
    for(const char* x:{"","W1","T1,T1","T7,W1","T8,T15","T16,T17","T20,T1","W1,W10","W1,W6","W2,W3,","0,T1","W4,,W7","T00,W1","T-1,W4","T555,W8"})
        check(!invalid.parse(x));
    check(invalid.parse("T1,W1,T19,W8"));
    Input input{};
    check(!input.push(30,1,1000));check(!input.push(90,2,1001));
    check(input.push(90,1,1002));check(input.pop(1003)==1);check(!input.pop(1004));
    check(input.push(-240,2,1200));check(!input.push(-240,1,1201));
    check(input.pop(1202)==-1 && input.pop(1204)==-1 && !input.pop(1210));
    check(input.push(120,1,1500));check(!input.pop(1741));
    check(input.push(1200,1,2000));check(input.steps==6);
    check(input.push(-120,1,2010));check(input.pop(2011)==-1 && input.pop(2020)==0);
    check(!input.push(-30,1,2050));check(input.push(120,1,2060));check(input.pop(2061)==1);
    // Exact session v2 input mask. Opposite mouse directions must never cross categories.
    {
        Cycle c{}; Available a{0x17,0x374a}; Pair live{2,3};
        Item up=c.choose(order,a,live,+1),down=c.choose(order,a,live,-1);
        printf("From W2/T3: forward %c%u back %c%u\n",up.tag(),up.id,down.tag(),down.id);
        check(!up.tool && down.tool);
    }
    Available all{};
    for(Item s:stock) {all.include(s);check(all.has(s));}
    for(int k=0;k<count;k++)for(int dir:{-1,1}){
        Item x=stock[k],next=Cycle::neighbor(order,all,x,dir);
        check(next.tool==x.tool && !(next==x));
        check(Cycle::neighbor(order,all,next,-dir)==x);
        check(Cycle::neighbor(order,{},x,dir)==none);
    }
    for(Item x:stock)for(Item y:stock){
        Available enabled{};enabled.include(x);enabled.include(y);
        for(int dir:{-1,1})check(Cycle::neighbor(order,enabled,x,dir)==
            ((x==y || x.tool!=y.tool || (!x.tool && physical(x.id)==physical(y.id)))?none:y));
    }
    {
        Available onlySmall{(1u<<4)|(1u<<9)|3u,0};
        Pair curr{4,16};U visited=0;
        for(int i=0;i<4;i++){
            auto x=Cycle::choose(order,onlySmall,curr,1);
            check(!x.tool && x.id<10 && physical(x.id)!=physical(curr.weapon));
            visited|=1u<<x.id;curr.weapon=x.id;
        }
        check(visited==onlySmall.w);
    }
    // A real v2 mask plus two eligible heavy models and the secondary small model.
    Available a{0x17,0x374a};
    Pair live{4,3};
    for(U expected:{2u,1u,0u,4u}){
        auto x=Cycle::choose(order,a,live,1);check(x==Item{false,expected});live.weapon=x.id;
    }
    for(U expected:{6u,10u,12u,13u,9u,8u,1u,3u}){
        auto x=Cycle::choose(order,a,live,-1);check(x==Item{true,expected});live.tool=x.id;
    }
    a.w|=(1u<<3)|(1u<<8)|(1u<<9);
    for(U expected:{2u,3u,8u,9u,1u,0u,4u}){
        auto x=Cycle::choose(order,a,live,1);check(x==Item{false,expected});live.weapon=x.id;
    }
    check(physical(9)==4 && physical(3)==3 && physical(8)==8);
    alignas(8) BYTE obj[80]{},ref[32]{};
    auto valid=[&](P uid,U type,U slotId){
        DeviceFixture::set(ref,P(obj));DeviceFixture::set(ref+0x10,uid);
        DeviceFixture::set(obj+0x20,2ull|(P(type)<<32));
        ref[15]=128;obj[0x43]=1;
        P got=0;check(inspectModel(P(ref),got)==slotId && got==uid);
        ref[15]=0;check(!inspectModel(P(ref),got));ref[15]=128;
        obj[0x40]=1;check(!inspectModel(P(ref),got));obj[0x40]=0;
        obj[0x42]=1;check(!inspectModel(P(ref),got));obj[0x42]=0;
        obj[0x43]=0;check(!inspectModel(P(ref),got));
    };
    valid(0x1d59d0e84,3,3);valid(0x1d59d0de4,6,8);valid(0x2aabd7354,2,4);
    valid(0x1d59d0dac,2,9);valid(0x1d59d0dd8,1,2);
    check(!modelGroup(3,0x5624c94bf) && !modelGroup(6,0x1d59d10b1));
    Rider sim{};
    Fake player;player.all=a;player.state={2,3};
    pulse(1,3000);sim.run(player,3000);
    check(player.submitted==1 && player.msg==Item{false,3} && sim.waiting);
    player.state.weapon=3;sim.run(player,3016);
    check(!sim.waiting && view.active==2 && view.previous==1 && view.next==3);
    pulse(-1,3100);sim.run(player,3100);
    check(player.submitted==2 && player.msg==Item{true,6});
    sim.run(player,3500);check(!sim.waiting && !pulses);
    for(const char* why:{"controls","menu","wheel locked","stock request","queue unknown"}){
        player.reason=why;pulse(1,4000);sim.run(player,4000);
        check(!sim.waiting && !pulses && player.submitted==2);
    }
    player.reason=nullptr;
    player.status=3;pulse(-1,4200);sim.run(player,4200);
    check(player.submitted==3 && !sim.waiting && !pulses);
    player.actor=52;player.state={0,1};player.status=0;
    pulse(-1,4500);sim.run(player,4500);
    check(player.msg==Item{true,3} && sim.waiting);
    player.state.tool=3;sim.run(player,4550);
    check(!sim.waiting && stock[view.previous]==Item{true,1} && stock[view.next]==Item{true,6});
    hide();check(!view.stamp);
    InterlockedExchange(&started,1);
    qhud::Frame frame{};
    display({false,3},a,GetTickCount64());
    check(QuickSelectView(&frame,qhud::version,0));
    check(frame.abi==qhud::version && frame.previous==1 && frame.active==2 && frame.next==3);
    check(!QuickSelectView(&frame,qhud::version-1,0));
    display({true,9},Available{0,0x374a},GetTickCount64());
    check(QuickSelectView(&frame,qhud::version,1));
    check(frame.previous==8 && frame.active==11 && frame.next==12);
    display({false,3},a,GetTickCount64()-2000);
    check(!QuickSelectView(&frame,qhud::version,0));
    hide();check(!QuickSelectView(&frame,qhud::version,0));
    invtest::run();
    cachedWheelTest();
    nativeCycleTest();
    sideInputTest();
    check(shellTile(0)==25 && shellTile(1)==26 && shellTile(2)==27 && shellTile(7)==28);
    check(shellTile(3)<0 && shellTile(255)<0);
    navalApplied(0,1,7,GetTickCount64());check(view.active==26 && view.previous==25 && view.next==28);
    hide();navalApplied(0,3,7,GetTickCount64());check(!view.stamp);
    printf("OK %u checks, %d quick entries\n",checks,count);
}
