#pragma once
// Steam ACIII.exe build 5cc07243, image-relative checks before activation.
struct Signature {P rva,value;};
constexpr Signature signatures[]={
    {0x123e860,0x8b4820ec83485340ULL},
    {0x123e86c,0xc0840000056090ffULL},
    {0x123e87c,0xc0840000055090ffULL},
    {0x123e900,0x0f0000000e98b983ULL},
    {0x1f97cc0,0xc0840000054092ffULL},
    {0x1f97d09,0x8b484874c08410ffULL},
    {0x1f97d50,0x3202eb01b00853ffULL},
    {0x1fa29cc,0x49ff771e3d158d48ULL},
    {0x1fa29e9,0x0fc084ffff5232e8ULL},
    {0x1fa29fe,0xec840fc0842050ffULL},
    {0x1fa2a0f,0xc0840000054090ffULL},
    {0x1fa2b1f,0xc0840000054090ffULL},
    {0x1fa2b9c,0x457b74c0841050ffULL},
    {0x1fa2bed,0x000001eee91850ffULL},
    {0xe6b800,0x8d4820ec83485340ULL},
    {0xe6b852,0x12743e083c834266ULL},
    {0xe0cf80,0x8d4820ec83485340ULL},
    {0xe22a30,0x8d4820ec83485340ULL},
    {0xe85324,0x3ff983665048b70fULL},
    {0xe4d3e4,0x3ff983665048b70fULL},
    {0x110090,0x4800000cb8818b48ULL},
    {0x20f6a0,0x480303cbe9058b48ULL},
    {0xe616ae,0x48000001e8908b48ULL},
    {0xd81359,0x000006e296b70f44ULL},
    {0xd81380,0x48180c8b4ac18b41ULL},
    {0x1019318,0x1240b70f08588b48ULL},
    {0xd7ff81,0x0842fff008508b48ULL},
    {0xdff2f2,0x89019e2e4f058d48ULL},
    {0xd76e7f,0x4801a67b6a058d48ULL},
    {0x188f340,0xcccccc000078fbe9ULL},
    {0x1891e40,0xcccccc00004fcbe9ULL},
    {0x1896c4a,0x48f98b4818598b48ULL},
    {0x1896c84,0x000001f8b3100ff3ULL},
    {0x1896ca7,0x0000023483590ff3ULL},
    {0x1896cbb,0x000001f083110ff3ULL},
    {0x1896e1f,0x0ff18b4818598b48ULL},
    {0x1896e66,0x000001fcb3100ff3ULL},
    {0x1896e8c,0x0000023483590ff3ULL},
    {0x1896ea0,0x000001f483110ff3ULL},
    {0x1897628,0xc08548fe878a63e8ULL},
    {0x1897646,0xf0000000e0968748ULL},
    {0x189d5ce,0x868b000001f88389ULL},
    {0xadae1f,0x44ef8b4518438b48ULL},
    {0xadae32,0xd0ffcf8b48d68b48ULL},
};
constexpr Signature pointers[]={
    {0x2813438,0x123e860},
    {0x2813440,0x123e760},
    {0x2813458,0x123e900},
    {0x2817930,0xe0cf80},
    {0x2817938,0xe22a30},
    {0x2817940,0xe6b800},
    {0x2817948,0xe78ce0},
    {0x301e138,0x188f340},
    {0x301e5e8,0x1891e40},
    {0x28a9780,0x1894050},
    {0x28a8ce0,0x1894710},
    {0x28a8c90,0x18946d0},
    {0x27de900,0xd7f6b0},
    {0x27dea10,0xd80b30},
    {0x27e2168,0xdff550},
};
static P readWord(P address){
    P value;std::memcpy(&value,reinterpret_cast<const void*>(address),sizeof(value));return value;
}
static bool compatible(P address,P relocated){
    const auto dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(address);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE || dos->e_lfanew<=0 || dos->e_lfanew>0x800)return false;
    const auto pe=reinterpret_cast<const IMAGE_NT_HEADERS64*>(address+dos->e_lfanew);
    if(pe->Signature!=IMAGE_NT_SIGNATURE || pe->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64 ||
       pe->FileHeader.TimeDateStamp!=0x5cc07243 || pe->OptionalHeader.SizeOfImage!=0x38a5000)return false;
    for(const auto& item:signatures)if(readWord(address+item.rva)!=item.value)return false;
    for(const auto& item:pointers)if(readWord(address+item.rva)!=relocated+item.value)return false;
    return true;
}

