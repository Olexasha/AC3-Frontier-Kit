// No input events and no running game. Exercise the caption callbacks with a
// simulated pad, then validate version checks on the read-only local game image.
#define ENGLISH_TEST
#include "EnglishKeys.cpp"
#include <cstdlib>
#include <array>
using namespace english;
using namespace labels;
static unsigned count=0;
static void check(bool result,int line){
    ++count;
    if(!result){printf("FAIL line %d case %u\n",line,count);std::exit(1);}
}
#define CHECK(x) check((x),__LINE__)

static int __fastcall russian(P self,U type,U code,wchar_t* out){
    SetLastError(ERROR_NO_MORE_FILES);
    if(!out)return 100;
    const auto text=type!=1?L"Мышь":code==DIK_E?L"У":code==DIK_R?L"К":code==DIK_SPACE?L"Пробел":L"Тест";
    wcscpy_s(out,260,text);
    return self==2 ? 11 : 0;
}
static P __fastcall publish(P manager){
    *reinterpret_cast<P*>(base+managerSlot)=manager;
    SetLastError(ERROR_NO_MORE_FILES);
    return 123;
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
static void namesTest(){
    originalName=russian;
    wchar_t text[261]{};text[260]=0x1234;
    unsigned named=0;
    for(U code=0;code<256;code++){
        CHECK(onName(1,1,code,text)==0);
        CHECK(GetLastError()==ERROR_NO_MORE_FILES);
        if(const auto& item=names[code];item.text){
            CHECK(!std::wcscmp(item.text,text));++named;
            const size_t n=std::wcslen(text);
            CHECK(n>0 && n<=20);
            for(size_t j=0;j<n;j++)CHECK(text[j]>=32 && text[j]<127);
        }else CHECK(!std::wcscmp(text,L"Тест"));
        CHECK(text[260]==0x1234);
        for(U type:{0u,2u,3u}){
            CHECK(onName(1,type,code,text)==0 && !std::wcscmp(text,L"Мышь"));
        }
    }
    CHECK(named==143);
    CHECK(onName(1,1,DIK_E,text)==0 && !std::wcscmp(text,L"E"));
    CHECK(onName(1,1,DIK_R,text)==0 && !std::wcscmp(text,L"R"));
    CHECK(onName(1,1,DIK_SPACE,text)==0 && !std::wcscmp(text,L"SPACE"));
    CHECK(onName(1,1,DIK_A,text)==0 && !std::wcscmp(text,L"A"));
    CHECK(onName(1,1,DIK_1,text)==0 && !std::wcscmp(text,L"1"));
    CHECK(onName(1,1,DIK_SLASH,text)==0 && !std::wcscmp(text,L"/"));
    CHECK(onName(1,1,DIK_RCONTROL,text)==0 && !std::wcscmp(text,L"R CTRL"));
    CHECK(onName(1,1,DIK_SPACE,nullptr)==100);
    CHECK(onName(2,1,DIK_R,text)==11 && !std::wcscmp(text,L"К"));
    CHECK(onName(1,1,256,text)==0 && !std::wcscmp(text,L"Тест"));
    CHECK(onName(1,1,~0u,text)==0 && !std::wcscmp(text,L"Тест"));
    printf("Simulated Russian names -> E, R, SPACE. %u labels, other inputs intact\n",named);
}
static void redirectTest(){
    alignas(8) BYTE block[0x970]{};
    const P manager=P(block);
    auto* table=reinterpret_cast<DisplayInfo*>(block+0x130);
    for(U i=0;i<256;i++)table[i]={names[i].localized,0,{0x7f,0x12,0xff}};
    for(U i:{DIK_TAB,DIK_RETURN,DIK_BACK,DIK_LSHIFT,DIK_RSHIFT})table[i].icon=1;
    for(U i=256;i<264;i++)table[i]={0x6df35,1,{0,0,0}};
    *reinterpret_cast<P*>(block)=base+managerVtable;
    *reinterpret_cast<P*>(block+16)=base+uiVtable;
    BYTE old[sizeof(block)]{};std::memcpy(old,block,sizeof(block));
    bindUI(manager);CHECK(!std::memcmp(block,old,sizeof(block)));
    publish(manager);
    *reinterpret_cast<P*>(block+16)=0;
    bindUI(manager);CHECK(table[DIK_SPACE].loc==0x63a2c);
    std::memcpy(block,old,sizeof(block));
    table[DIK_SPACE].loc=123456;
    bindUI(manager);CHECK(table[DIK_SPACE].loc==123456 && table[DIK_ESCAPE].loc==0x63a46);
    std::memcpy(block,old,sizeof(block));
    originalInit=publish;
    CHECK(onInit(manager)==123 && GetLastError()==ERROR_NO_MORE_FILES);
    CHECK(reported==2 && table[DIK_SPACE].loc==useDeviceName);
    CHECK(routeNames(table)==39);
    for(U k=0;k<256;k++){
        CHECK(table[k].loc==useDeviceName);
        table[k].loc=names[k].localized;
    }
    CHECK(!std::memcmp(block,old,sizeof(block)));
    table[DIK_ESCAPE].loc=0x100;
    table[DIK_LCONTROL].icon=1;
    CHECK(routeNames(table)==37 && table[DIK_ESCAPE].loc==0x100 && table[DIK_LCONTROL].loc==0x63a2f);
    std::memcpy(block,old,sizeof(block));
    reported=0;
    wchar_t output[260]{};
    CHECK(onName(1,1,DIK_E,output)==0 && reported==2 && table[DIK_SPACE].loc==useDeviceName);
    *reinterpret_cast<P*>(base+managerSlot)=0;
    printf("39 localized key routes OK, pictograms and unknown overrides preserved\n");
}
static void slotTest(){
    P* a=reinterpret_cast<P*>(base+nameSlot);
    P* b=reinterpret_cast<P*>(base+initSlot);
    *a=base+nameTarget;*b=1;
    CHECK(!attach() && *a==base+nameTarget && *b==1);
    *a=2;*b=base+initTarget;
    CHECK(!attach() && *a==2 && *b==base+initTarget);
    *a=base+nameTarget;
    DWORD old=0;
    CHECK(VirtualProtect(a,sizeof(P),PAGE_READONLY,&old));
    CHECK(attach() && *a==P(&onName) && *b==P(&onInit));
    MEMORY_BASIC_INFORMATION m{};
    CHECK(VirtualQuery(a,&m,sizeof(m)) && m.Protect==PAGE_READONLY);
    CHECK(replace(P(a),P(&onName),base+nameTarget));
    CHECK(replace(P(b),P(&onInit),base+initTarget));
}
int wmain(int argc,wchar_t** argv){
    CHECK(argc==2 && start(nullptr)==0);
    layoutTest(argv[1]);
    void* memory=VirtualAlloc(nullptr,0x38a5000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);
    CHECK(memory);
    base=P(memory);
    namesTest();redirectTest();slotTest();
    CHECK(VirtualFree(memory,0,MEM_RELEASE));
    printf("OK %u EnglishKeys checks\n",count);
}
