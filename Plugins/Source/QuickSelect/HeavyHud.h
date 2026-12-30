#pragma once
#include <intrin.h>
// ACIII 1.03. Display only. The stock HUD calls this classifier twice
// (weapon and tool). Mode 3 shows the actual pair instead of a second
// weapon action. Do not change the actor, its tool, or combat bindings.
namespace heavyhud {
constexpr P club=0x10efb9c,axe=0x10efbc2;
constexpr SIZE_T span=axe-club+1;
struct Check { P rva; uint64_t expected; };
constexpr Check checks[]={
    {0x109a849,0xc3c18b037503f983ULL}, // W3 -> category 3
    {0x109a875,0x0005b8067507f983ULL}, // W7 -> category 5 (musket)
    {0x109a880,0x8300000006bac033ULL},
    {0x109a886,0xc3c2440f08f98300ULL}, // W8 -> category 6
    {0x10efb00,0x74894808245c8948ULL},
    {0x10efb7a,0x370ce800000003bbULL},
    {0x10efb88,0x74c32bfffaacb3e8ULL},
    {0x10efb90,0xf883177402e88330ULL},
    {0x10efb98,0x5c8b48d88b2b7501ULL},
    {0x10efbad,0x245c8b48c38bde8bULL}, // musket mode 0
    {0x10efbc1,0x48c38b00000002bbULL},
    {0x10efbd8,0x0003b830245c8b48ULL},
    {0x19a3456,0x03f883ff74c6a5e8ULL}, // native tool panel
    {0x19a37eb,0x89d233ff74c310e8ULL}, // native weapon panel
    {0x19a3916,0x0f03fa832424548bULL},
    {0x19a399c,0x4d8b480000015fe8ULL},
    {0x19a3abf,0x4907eb68c2834800ULL},
    {0x19a3ac6,0x4c00000098978b49ULL},
    {0x19a3ad5,0x9c8d4c00000026e8ULL},
    {0x19a3db1,0x4c8d4cfffff9fae8ULL},
    {0x19a3dc6,0x5c8b48fffff665e8ULL}
};
static P mismatch(P image){
    for(const auto& sig:checks)
        if(readAt<uint64_t>(image+sig.rva)!=sig.expected)return sig.rva;
    return 0;
}
static bool change(P at,BYTE from,BYTE to){
    const auto old=_InterlockedCompareExchange8(reinterpret_cast<volatile char*>(at),
                                                static_cast<char>(to),static_cast<char>(from));
    return BYTE(old)==from;
}
static bool apply(P image){
    const auto first=reinterpret_cast<void*>(image+club);
    DWORD previous=0,out=0;
    if(mismatch(image) || !VirtualProtect(first,span,PAGE_EXECUTE_READWRITE,&previous))return false;
    // W8: mov ebx,eax -> mov eax,ebx. EBX still contains 3.
    // W3: mov ebx,2 -> mov ebx,3. Each substitution is one byte.
    const bool a=!mismatch(image) && change(image+club,0xd8,0xc3);
    const bool b=a && change(image+axe,0x02,0x03);
    if(b && FlushInstructionCache(GetCurrentProcess(),first,span) &&
        VirtualProtect(first,span,previous,&out))return true;
    if(b)change(image+axe,0x03,0x02);
    if(a)change(image+club,0xc3,0xd8);
    FlushInstructionCache(GetCurrentProcess(),first,span);
    VirtualProtect(first,span,previous,&out);
    return false;
}
static void install(const wchar_t* config){
    if(GetPrivateProfileIntW(L"QuickSelect",L"SplitHeavyHUD",1,config)!=1){
        record("HEAVY HUD disabled");return;
    }
    MEMORY_BASIC_INFORMATION m{};
    if(!base || base!=P(GetModuleHandleW(nullptr)) ||
       !VirtualQuery(reinterpret_cast<void*>(base+club),&m,sizeof(m)) ||
       m.Type!=MEM_IMAGE || m.State!=MEM_COMMIT || P(m.AllocationBase)!=base ||
       (m.Protect!=PAGE_EXECUTE_READ && m.Protect!=PAGE_EXECUTE_WRITECOPY) ||
       P(m.BaseAddress)+m.RegionSize<=base+axe){
        record("HEAVY HUD skipped: unexpected image");return;
    }
    if(const P rva=mismatch(base)){
        record("HEAVY HUD skipped: layout %llx",static_cast<unsigned long long>(rva));return;
    }
    if(apply(base))record("HEAVY HUD split W3 W8, musket unchanged");
    else record("HEAVY HUD could not apply");
}
} // namespace heavyhud
