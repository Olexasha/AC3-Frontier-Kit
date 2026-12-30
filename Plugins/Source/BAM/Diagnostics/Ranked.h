// Two narrowly scoped callbacks. No writes to global weapon settings, saves or executable code.
constexpr P spawnSlot=0x284aa00, spawnTarget=0x1633d00;
constexpr P bagTable=0x27fba30, progressManager=0x3265580;
using Spawn=P (__fastcall *)(P,P);
struct Methods {
    P (__fastcall *create)(P);
    void (__fastcall *destroy)(P);
    bool (__fastcall *add)(P,U,const P*);
    Spawn originalSpawn;
    P (__fastcall *find)(P,P);
    void (__fastcall *bind)(P,P);
    void (__fastcall *sync)(P,P,P,P);
    void (__fastcall *notify)(P,BYTE);
    P (__fastcall *finish)(P,P);
};
static Methods api{};
static volatile LONG active;
static bool ready() {return InterlockedCompareExchange(&active,0,0)!=0;}
static bool validRef(P h) {
    return h && (readAt<U>(h+12)&0x80000000U) && readAt(h);
}
static U idOf(P h) {return validRef(h)?catalog(readAt(h+16)):0;}
static P bagOf(P owner) {
    Array bags{};
    if(!owner || !arrayAt(owner+0x18,bags,32)) return 0;
    for(U i=0;i<bags.n;++i) {
        P b=readAt(bags.ptr+8*i);
        if(b && readAt<U>(b+8)==2) return b;
    }
    return 0;
}
static P entryAt(const Array& a,U i) {
    return readAt(readAt(a.ptr+8*i)+8);
}
struct Kit {
    P self,actor,bag,items[3];
    U key,level,n;
    ULONGLONG time;
};
static bool trainee(P self) {
    return readAt(self)==base+slot-0x50 && readAt(self+8)==base+0x27fbe30 &&
           readAt<BYTE>(self+0xc6)==1 && readAt<U>(self+0xac,UINT_MAX)<6;
}
static bool selectKit(P mgr,P self,Kit& kit) {
    if(!mgr || !trainee(self)) return false;
    kit.self=self; kit.key=readAt<U>(self+0xac,UINT_MAX); kit.actor=readAt(self+0x70);
    kit.bag=bagOf(self);
    if(!validRef(kit.actor) || !kit.bag || readAt(kit.bag)!=base+bagTable) return false;
    Array a{}; P stop=0,row=0;
    if(!arrayAt(mgr+0x110,a,128)) return false;
    for(U i=0;i<a.n;++i) {
        P tr=readAt(a.ptr+8*i);
        if(tr && readAt(tr+0x48)==kit.actor) {stop=readAt(tr+0x18);break;}
    }
    if(!stop || !arrayAt(mgr+0x188,a,32)) return false;
    for(U i=0;i<a.n;++i) {
        P r=a.ptr+24*i;
        if(readAt<U>(r,UINT_MAX)==kit.key) {row=r;break;}
    }
    if(!row || !arrayAt(row+8,a,12) || a.n!=12) return false;
    bool matched=false;
    for(U j=0;j<a.n;++j) {
        P level=a.ptr+24*j;
        Array group{};
        if(!arrayAt(level+8,group,3)) return false;
        U count=0;
        for(const auto& r:ranks) if(r.key==kit.key && r.rank==j) count=r.count;
        if(group.n!=count) return false;
        for(U k=0;k<count;++k) {
            U wanted=expected(kit.key,j,k,count);
            P h=readAt(group.ptr+8*k);
            // Never fabricate a reference or resolve an ID by guessing a pointer.
            if(!wanted || idOf(h)!=wanted) return false;
            if(wanted>=1300) continue; // skills stay in bag 41
            if(readAt<U>(readAt(h)+0x20)!=2) return false;
            if(!matched) kit.items[(j==0 && k==1) || j==2 || j==8 ? 1:0]=h;
        }
        if(readAt(level)==stop) {
            if(matched) return false;
            kit.level=j;matched=true;
        }
    }
    if(!matched || !kit.items[0] || !kit.items[1] || kit.items[0]==kit.items[1]) return false;
    kit.n=2;
    return true;
}
static bool managed(U id) {
    if(id==1126 || id==1129 || id==1176 || id==1186 || id==1200) return true;
    for(const auto& r:ranks)
        for(U i=0;i<r.count;++i) if(id==r.items[i] && id<1300) return true;
    return false;
}
static bool exactBag(P bag,const Kit& kit) {
    Array a{};
    if(!bag || !arrayAt(bag+0x18,a,32) || a.n!=kit.n) return false;
    for(U i=0;i<kit.n;++i)
        if(entryAt(a,i)!=kit.items[i] || !validRef(kit.items[i])) return false;
    return true;
}
// Use the same game constructor / add / destructor as InventoryItemContainer.
// Only transfer a fully populated, game-owned array. On failure keep the original.
static const char* normalize(Kit& kit) {
    const P bag=kit.bag;
    Array old{},other{};
    if(!arrayAt(bag+0x18,old,64) || (old.cap&0xc000) ||
       !arrayAt(bag+0x28,other,64) || other.n) return "unsupported-bag";
    for(U i=0;i<old.n;++i) {
        P h=entryAt(old,i);
        U id=idOf(h);
        if(id==1136) {kit.items[2]=h;kit.n=3;} // keep an existing right holster
        else if(!id || !managed(id)) return "unmanaged-item";
    }
    if(exactBag(bag,kit)) return "current";
    alignas(16) BYTE scratch[0x48]{};
    const P tmp=P(scratch);
    api.create(tmp);
    bool ok=readAt(tmp)==base+bagTable && readBytes(bag+8,scratch+8,16);
    for(U i=0;ok && i<kit.n;++i) ok=api.add(tmp,1,&kit.items[i]);
    Array replacement{},again{};
    if(ok) ok=exactBag(tmp,kit) && arrayAt(tmp+0x18,replacement,3) &&
               !(replacement.cap&0xc000) && arrayAt(bag+0x18,again,64) &&
               again.ptr==old.ptr && again.n==old.n && again.cap==old.cap;
    if(ok) {
        // Scimitar arrays have a pointer and two 16-bit fields. Do not copy padding.
        memcpy(reinterpret_cast<void*>(bag+0x18),&replacement,12);
        memcpy(scratch+0x18,&old,12);
    }
    api.destroy(tmp);
    return ok?"applied":"staging-failed";
}
static Kit pending[6]{};
static SRWLOCK kitLock=SRWLOCK_INIT;
static void remember(U key,const Kit& k) {
    if(key>=6) return;
    AcquireSRWLockExclusive(&kitLock);
    pending[key]=k;
    ReleaseSRWLockExclusive(&kitLock);
}
static bool consume(P actor,Kit& k) {
    if(!actor) return false;
    AcquireSRWLockExclusive(&kitLock);
    for(auto& q:pending) if(q.actor==actor) {k=q;q={};break;}
    ReleaseSRWLockExclusive(&kitLock);
    return k.actor==actor && GetTickCount64()-k.time<120000;
}
static void applyRank(P self) {
    if(!trainee(self)) return;
    Kit k{};
    const U key=readAt<U>(self+0xac,UINT_MAX);
    remember(key,{});
    if(selectKit(readAt(base+manager),self,k)) {
        normalize(k);
        if(exactBag(k.bag,k)) {
            k.time=GetTickCount64();
            remember(key,k);
        }
    }
}
static bool owns(P mgr,const Kit& k) {
    Array a{};
    if(!mgr || !validRef(k.actor) || !arrayAt(mgr+0x500,a,256)) return false;
    for(U i=0;i<a.n;++i) {
        P s=readAt(a.ptr+8*i);
        if(s && readAt(s+0x70)==k.actor)
            return s==k.self && trainee(s) && readAt<U>(s+0xac,UINT_MAX)==k.key &&
                   bagOf(s)==k.bag && exactBag(k.bag,k);
    }
    return false;
}
// This is the trainee spawn path at 1633D00 -> D7A500. Retain all registration,
// synchronization and notification calls. Omit only the D79510 fallback pass
// for one verified spawn. Other actors and other progression paths use the game.
static P spawnImpl(P mgr,P spawn,P entity) {
    DWORD saved=GetLastError();
    const P id=spawn+0x148, actor=readAt(id);
    Kit k{};
    P world=readAt(entity+0x70);
    if(!ready() || readAt(spawn)!=base+spawnSlot-0xb0 || !world ||
       !consume(actor,k) || !owns(mgr,k)) {
        SetLastError(saved);return api.originalSpawn(spawn,entity);
    }
    SetLastError(saved);
    P binding=api.find(mgr,id);
    if(binding) {
        api.bind(binding+0x10,entity);
        api.sync(mgr,id,entity,world);
        *reinterpret_cast<BYTE*>(mgr+0x96a)=1;
        api.notify(mgr+0x960,0);
    }
    return api.finish(mgr+0x10,entity);
}
static P __fastcall onSpawn(P spawn,P entity) {
    return spawnImpl(readAt(base+progressManager),spawn,entity);
}
