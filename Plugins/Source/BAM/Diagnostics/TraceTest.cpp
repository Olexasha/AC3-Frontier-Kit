#define BAM_TEST
#include "Trace.cpp"
#include <cassert>
static U calls;
static P entry[2],replacement;
static P __fastcall mock(P) {
    ++calls;
    entry[1]=replacement;
    SetLastError(144);
    return 1234567;
}
static void array(void* dst,void* src,unsigned short n) {
    Array a{P(src),n,n}; memcpy(dst,&a,12);
}
static void ptr(void* dst,P x) {memcpy(dst,&x,8);}
static P details[1360][9],refs[1360][4],nodes[1360][2],newItems[8];
static U failAt=99,steps;
static P handle(U index) {
    for(const auto& item:known) if(item.index==index) {
        details[index][4]=index<1300?2:41;
        refs[index][0]=P(details[index]);refs[index][1]=1ULL<<63;refs[index][2]=item.uid;
        nodes[index][1]=P(refs[index]);
        return P(refs[index]);
    }
    assert(false);return 0;
}
static P mockCtor(P b) {
    ptr((void*)b,base+bagTable);
    array((void*)(b+0x18),newItems,0);
    return b;
}
static bool mockAdd(P b,U qty,const P* h) {
    assert(qty==1 && readAt<U>(b+8)==2);
    U n=readAt<unsigned short>(b+0x22);
    if(n==failAt) return false;
    assert(n<3);
    newItems[n]=P(nodes[idOf(*h)]);
    array((void*)(b+0x18),newItems,static_cast<unsigned short>(n+1));
    return true;
}
static void testRanked() {
    api={mockCtor,[](P){},mockAdd,[](P,P)->P{return 100;},
         [](P,P)->P{assert(++steps==1);return 222;},
         [](P x,P){assert(++steps==2 && x==238);},
         [](P,P,P,P world){assert(++steps==3 && world==99);},
         [](P m,BYTE b){assert(++steps==4 && readAt<BYTE>(m+10)==1 && !b);},
         [](P,P)->P{assert(++steps==5);return 777;}};
    constexpr U wanted[6][6]={
        {1187,1182,1185,1137,1160,1138},{1175,1177,1178,1137,1166,1148},
        {1201,1133,1199,1137,1152,1162},{1187,1181,1183,1137,1144,1142},
        {1193,1191,1155,1137,1164,1150},{1194,1196,1154,1137,1138,1146}
    };
    InterlockedExchange(&active,1);
    for(U key=0;key<6;++key) for(U level=0;level<12;++level) {
        BYTE self[208]{},mgr[416]{},tra[96]{},row[24]{},levels[288]{},bag[72]{};
        P root=P(mgr),tr=P(tra),inv=P(bag),items[12][3]{},old[30]{},actor[4]={1,1ULL<<63};
        base=P(&root)-manager;
        ptr(self,base+slot-0x50);ptr(self+8,base+0x27fbe30);
        self[0xac]=BYTE(key);self[0xc6]=1;
        ptr(bag,base+bagTable);array(self+0x18,&inv,1);bag[8]=2;
        ptr(self+0x70,P(actor));ptr(tra+0x48,P(actor));ptr(tra+0x18,999+level);
        array(mgr+0x110,&tr,1);array(mgr+0x188,row,1);
        row[0]=BYTE(key);array(row+8,levels,12);
        for(U j=0;j<12;++j) ptr(levels+j*24,999+j);
        for(const auto& r:ranks) if(r.key==key) {
            for(U j=0;j<r.count;++j) items[r.rank][j]=handle(r.items[j]);
            array(levels+r.rank*24+8,items[r.rank],static_cast<unsigned short>(r.count));
        }
        // Recreate both observed full bags, including the old shared slot.
        for(U i=0;i<30;++i) {
            U id=key==5?(i==0?1136:i<23?1137:i<28?1194:i==28?1126:1146):(i%2?1193:1137);
            handle(id);old[i]=P(nodes[id]);
        }
        array(bag+0x18,old,30);
        Kit kit{};
        assert(selectKit(root,P(self),kit) && kit.level==level && kit.key==key);
        assert(idOf(kit.items[0])==wanted[key][(level>=5)+(level>=11)]);
        assert(idOf(kit.items[1])==wanted[key][3+(level>=2)+(level>=8)]);
        Kit reject{};
        P keep=items[11][0];items[11][0]=handle(1129);
        assert(!selectKit(root,P(self),reject));
        items[11][0]=keep;
        BYTE untouched[72];memcpy(untouched,bag,sizeof(bag));
        failAt=1;
        assert(!strcmp(normalize(kit),"staging-failed") && !memcmp(untouched,bag,sizeof(bag)));
        failAt=99;
        P first=old[0];handle(1168);old[0]=P(nodes[1168]);
        assert(!strcmp(normalize(kit),"unmanaged-item") && !memcmp(untouched,bag,sizeof(bag)));
        old[0]=first;
        applyRank(P(self));
        assert(exactBag(inv,kit) && kit.n==(key==5?3u:2u));
        assert(!strcmp(normalize(kit),"current"));
        BYTE progress[0x980]{},spawn[0x160]{},entity[0x140]{};
        P owner=P(self);
        array(progress+0x500,&owner,1);ptr(entity+0x70,99);
        ptr(spawn,base+spawnSlot-0xb0);
        steps=0;
        assert(spawnImpl(P(progress),P(spawn),P(entity))==100);
        ptr(spawn+0x148,P(actor));
        assert(spawnImpl(P(progress),P(spawn),P(entity))==777 && steps==5);
        assert(spawnImpl(P(progress),P(spawn),P(entity))==100);
        kit.time=GetTickCount64();remember(key,kit);
        ptr(self,base+0x27fbd90);
        assert(spawnImpl(P(progress),P(spawn),P(entity))==100);
        assert(!selectKit(root,P(self),reject));
    }
    puts("PASS 72 ranked kits, full bags, right holster, failed add, unrecognized item, old plan, spawn once, player exclusion");
}
int wmain(int argc,wchar_t** argv) {
    assert(argc==2 && exactBuild(argv[1]) && !exactBuild(argv[0]));
    assert(start(nullptr)==0);
    assert(!layoutMatches());
    assert(expected(5,11,0,2)==1154 && expected(5,11,0,1)==0);
    assert(expected(0,0,0,2)==1187);
    BYTE self[208]{},mgr[416]{},trainee[96]{},row[24]{},levels[288]{},bag[48]{};
    P root=P(mgr), tr=P(trainee), inv=P(bag), ent=P(entry);
    base=P(&root)-manager;
    ptr(self,base+slot-0x50);ptr(self+8,base+0x27fbe30);
    self[0xac]=5;self[0xc6]=1;
    array(self+0x18,&inv,1);bag[8]=2;array(bag+0x18,&ent,1);
    ptr(self+0x70,111);ptr(trainee+0x48,111);ptr(trainee+0x18,999);
    array(mgr+0x110,&tr,1); array(mgr+0x188,row,1);
    row[0]=5;array(row+8,levels,12);ptr(levels+11*24,999);
    P obj[9]={0,0x417c1a0a5ULL,0,0,0x0000000200000001ULL,0,0,0,1};
    P h[4]={P(obj),1ULL<<63,0,0}, bad[4]={0,0,0,0}, old[4]={P(obj),1ULL<<63,0,0};
    P items[2]={P(h),P(bad)};
    array(levels+11*24+8,items,2);array(self+0x50,items,2);
    entry[1]=P(old);replacement=P(h);
    BYTE copy[sizeof(self)];memcpy(copy,self,sizeof(self));
    void* vtableEntry=nullptr;
    original=mock;
    assert(!exchangeSlot(&vtableEntry,mock,observe) && !vtableEntry);
    vtableEntry=reinterpret_cast<void*>(mock);
    assert(exchangeSlot(&vtableEntry,mock,observe));
    auto fn=reinterpret_cast<Callback>(vtableEntry);
    assert(fn(P(self))==1234567 && GetLastError()==144 && calls==1);
    assert(!memcmp(self,copy,sizeof(self)));
    assert(fn(1)==1234567 && calls==2);
    puts("PASS SHA-256, guards, callback, identity, bad layout");
    testRanked();
    return 0;
}
