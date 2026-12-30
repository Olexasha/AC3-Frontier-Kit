// ACIII Remastered split wheel. Only live weapon/tool slots, never inventory IDs.
#pragma once
#include <cstdint>
#include <cstring>
#include <cstddef>
namespace qs {
using U=uint32_t;
using Time=uint64_t;
struct Item {
    bool tool; U id;
    bool operator==(Item v) const {return tool==v.tool && id==v.id;}
    char tag() const {return tool?'T':'W';}
};
constexpr Item none{false,255};
constexpr Item stock[]={
    {false,4},{false,2},{false,3},{false,8},{false,9},{false,1},{false,0},{false,7},
    {true,13},{true,5},{true,4},{true,9},{true,8},{true,1},{true,2},{true,3},
    {true,6},{true,10},{true,12},{true,0},{true,11},{true,14},{true,17},{true,18},{true,19}
};
constexpr int count=int(sizeof(stock)/sizeof(Item));
int indexOf(Item item) {
    for(int i=0;i<count;++i) if(stock[i]==item) return i;
    return -1;
}
struct Order {
    Item items[count]{};
    int n=0;
    bool parse(const char* line) {
        n=0; U used=0;
        for(const char* p=line;*p;) {
            if(*p!='W' && *p!='T') return false;
            Item x{*p++=='T',0};
            const char* begin=p;
            while(*p>='0' && *p<='9') {
                if(p-begin==2) return false;
                x.id=10*x.id+U(*p++-'0');
            }
            if(p==begin || (p-begin>1 && *begin=='0')) return false;
            int k=indexOf(x);
            if(k<0 || (used&(1u<<k))) return false;
            used|=1u<<k; items[n++]=x;
            if(*p && (*p++!=',' || !*p)) return false;
        }
        return n>=2;
    }
    void defaults(){n=count;std::memcpy(items,stock,sizeof(stock));}
};
struct Pair {
    U weapon=255, tool=16;
    bool wearing(Item item)const{return (item.tool?tool:weapon)==item.id;}
    bool operator==(Pair other)const{return weapon==other.weapon&&tool==other.tool;}
};
struct Available {
    U w=0,t=0;
    void include(Item i){ (i.tool?t:w)|=1u<<i.id; }
    bool has(Item i)const{return ((i.tool?t:w)&(1u<<i.id))!=0;}
};
// Each direction advances just one category. The live slot, including changes
// made via F, anchors that category. Neighbor lookup is shared with the HUD.
struct Cycle {
    static Item neighbor(const Order& order,const Available& can,Item current,int delta) {
        Item ring[count]{};
        int n=0,axe=-1,knife=-1;
        for(int i=0;i<order.n;++i){
            Item s=order.items[i];
            if(s.tool!=current.tool || (!can.has(s)&&!(s==current)))continue;
            if(!s.tool && s.id==4)axe=n;
            if(!s.tool && s.id==9)knife=n;
            ring[n++]=s;
        }
        // Keep a different physical slot on both sides of W4 and W9.
        if(n>=4 && axe>=0 && knife>=0){
            int d=(knife-axe+n)%n;
            if(d==1 || d==n-1){
                int j=(knife+(d==1?1:-1)+n)%n;
                Item swap=ring[j];ring[j]=ring[knife];ring[knife]=swap;
            }
        }
        int start=-1;
        for(int i=0;i<n;++i)if(ring[i]==current)start=i;
        if(start<0 && delta<0) start=0;
        for(int i=1;i<=n;++i) {
            Item v=ring[(start+delta*i+n)%n];
            if(!v.tool && ((current.id==4 && v.id==9)||(current.id==9 && v.id==4)))continue;
            if(!(v==current)&&can.has(v))return v;
        }
        return none;
    }
    static Item choose(const Order& order,const Available& can,Pair now,int dir) {
        return neighbor(order,can,dir>0?Item{false,now.weapon}:Item{true,now.tool},1);
    }
};
// Serialize messages on the client window's thread. Ignore duplicate reports
// from the other API. Never replay a stale burst when returning from a menu.
struct Input {
    int part=0,steps=0,source=0;
    Time stamp=0;
    bool push(int delta,int api,Time now){
        if(!delta) return false;
        if(now-stamp>240) *this={};
        if(source && api!=source && now-stamp<55) return false;
        source=api;stamp=now;
        if((part<0&&delta>0)||(part>0&&delta<0)) part=0;
        part+=delta;
        int n=part/120; part%=120;
        if(!n) return false;
        if((steps<0&&n>0)||(steps>0&&n<0))steps=0;
        steps+=n;
        if(steps>6)steps=6;
        if(steps< -6)steps=-6;
        return true;
    }
    int pop(Time now) {
        if(now-stamp>240) *this={};
        if(!steps)return 0;
        int dir=steps>0?1:-1;steps-=dir;return dir;
    }
};
}
