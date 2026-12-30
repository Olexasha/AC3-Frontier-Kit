// Test only on a synthetic in-process fixture. Never launch ACIII.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
using P=uintptr_t;
static P base;
static unsigned total;
static void check(bool ok){++total;if(!ok){printf("FAIL %u\n",total);std::exit(1);}}
static void record(const char*,...){}
template<class T>static T readAt(P p){T x{};std::memcpy(&x,reinterpret_cast<void*>(p),sizeof(x));return x;}
static unsigned protect,fail;
static BOOL fixtureProtect(void*,SIZE_T,DWORD,DWORD* prev){
    *prev=PAGE_EXECUTE_READ;
    return ++protect!=fail;
}
static BOOL fixtureFlush(HANDLE,const void*,SIZE_T){return fail!=3;}
#define VirtualProtect fixtureProtect
#define FlushInstructionCache fixtureFlush
#include "HeavyHud.h"
int main(){
    using namespace heavyhud;
    constexpr SIZE_T size=0x19a4000;
    auto* p=static_cast<BYTE*>(std::calloc(size,1));check(p!=nullptr);
    base=P(p);
    for(const auto& sig:checks)std::memcpy(p+sig.rva,&sig.expected,sizeof(sig.expected));
    check(!mismatch(base));
    install(L".\\dummy.ini");check(!mismatch(base)); // ignores a non-game image
    for(const auto& sig:checks){
        p[sig.rva]^=1;check(!apply(base));p[sig.rva]^=1;check(!mismatch(base));
    }
    for(unsigned i=1;i<=3;i++){
        protect=0;fail=i;check(!apply(base));check(!mismatch(base));
    }
    protect=0;fail=0;
    check(apply(base));check(protect==2);
    check(p[club]==0xc3 && p[axe]==3);
    check(!apply(base));
    for(const auto& sig:checks){
        BYTE expected[8];
        std::memcpy(expected,&sig.expected,8);
        for(unsigned j=0;j<8;++j){
            P where=sig.rva+j;
            if(where!=club && where!=axe)check(p[where]==expected[j]);
        }
    }
    std::free(p);printf("Heavy HUD: OK %u checks\n",total);
}
