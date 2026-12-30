// Optional ReShade 6.8 companion. The render thread only receives slot indices.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <imgui.h>
#include <reshade.hpp>
#include "HudFrame.h"
#include "Language.h"
#include <cstdio>
#include "NativeIcons.h"
#include "EquipmentHUD.h"
using namespace qhud;
namespace api=reshade::api;
using Event=reshade::addon_event;
extern "C" {
__declspec(dllexport) const char* NAME="AC3 QuickSelect HUD";
__declspec(dllexport) const char* DESCRIPTION="Previous, selected and next equipment on wheel input.";
}
static bool useNative=true;
static wchar_t archivePath[1024]{};
static float lift=120.f;
static unsigned language=102;
static void configure(wchar_t* exe,size_t size){
    auto* tail=wcsrchr(exe,L'\\');
    if(!tail || size-size_t(tail-exe)<40)return;
    tail[1]=0;
    wcscpy_s(archivePath,exe);
    wcscat_s(archivePath,L"DataPC_DX11_extra.forge");
    wcscat_s(exe,size,L"scripts\\AC3_QuickSelect.ini");
    wchar_t preference[12]{};
    GetPrivateProfileStringW(L"QuickSelect",L"HUDLanguage",L"Auto",preference,_countof(preference),exe);
    language=resourceID(preference,GetUserDefaultUILanguage());
    useNative=GetPrivateProfileIntW(L"QuickSelect",L"NativeIcons",1,exe)==1 &&
              GetPrivateProfileIntW(L"QuickSelect",L"HUD",1,exe)==1;
    lift=float(std::clamp(int(GetPrivateProfileIntW(L"QuickSelect",L"HUDRise",120,exe)),0,400));
}
static void equipmentTile(ImDrawList* dl,uint64_t texture,int tile,bool selected,
                          float cx,float cy,float z,float opacity,float age){
    const auto look=equipment::style(selected,age);
    const auto fill=look.fill;
    const float r=equipment::radius(tile>=8 && tile<25)*z,y=cy-26.f*z;
    auto plate=[&](float extra,ImU32 color){
        ImVec2 rim[10];
        for(unsigned i=0;i<10;i++){
            const auto v=equipment::corners[i];
            rim[i]={cx+v.x*(r+extra*z),y+v.y*(r+extra*z)};
        }
        dl->AddConvexPolyFilled(rim,10,color);
    };
    // Small diffuse edge under the translucent fill, without an outline.
    plate(5.f,IM_COL32(0,20,28,int(11.f*opacity)));
    plate(2.f,IM_COL32(0,20,28,int(17.f*opacity)));
    plate(0.f,IM_COL32(fill.r,fill.g,fill.b,int(float(fill.a)*opacity)));
    const auto icon=equipment::icon(tile,r);
    const float ix=cx+icon.x,iy=y+icon.y;
    dl->AddImage(ImTextureRef(texture),ImVec2(ix-icon.half,iy-icon.half),ImVec2(ix+icon.half,iy+icon.half),
                 ImVec2(0,0),ImVec2(1,1),IM_COL32(249,251,251,int(float(look.ink)*opacity)));
}
static HMODULE instance;
static Query readState;
struct __declspec(uuid("6ed0de2c-bc9f-45db-b944-21d341bae794")) Sheet {
    api::resource image{};
    api::resource_view srv{};
    bool failed=false;
    icons::Textures textures{};
    bool upload(api::device* dev){
        constexpr uint32_t width=tw*columns,height=th*rows;
        HRSRC id=FindResourceW(instance,MAKEINTRESOURCEW(language),MAKEINTRESOURCEW(10));
        if(!id || SizeofResource(instance,id)!=width*height*4)return false;
        void* data=LockResource(LoadResource(instance,id));
        if(!data)return false;
        constexpr auto f=api::format::b8g8r8a8_unorm;
        const api::subresource_data pix{data,width*4,width*height*4};
        constexpr auto use=api::resource_usage::shader_resource;
        const api::resource_desc desc(width,height,1,1,f,1,api::memory_heap::default_,use);
        if(!dev->create_resource(desc,&pix,use,&image))return false;
        if(!dev->create_resource_view(image,use,api::resource_view_desc(f),&srv)){
            dev->destroy_resource(image);image={};return false;
        }
        return true;
    }
};
static void init(api::effect_runtime* rt){
    if(!rt->get_private_data<Sheet>()){
        auto* a=rt->create_private_data<Sheet>();
        if(useNative)a->textures.load(rt->get_device(),archivePath);
    }
}
static void release(api::effect_runtime* rt){
    auto* a=rt->get_private_data<Sheet>();
    if(!a)return;
    api::device* d=rt->get_device();
    a->textures.clear(d);
    if(a->srv.handle)d->destroy_resource_view(a->srv);
    if(a->image.handle)d->destroy_resource(a->image);
    rt->destroy_private_data<Sheet>();
}
static bool connect(){
    HMODULE plugin=GetModuleHandleW(L"AC3_QuickSelect.asi");
    if(!plugin)return false;
    auto f=GetProcAddress(plugin,"QuickSelectView");
    if(!f)return false;
    static_assert(sizeof(readState)==sizeof(f));
    std::memcpy(&readState,&f,sizeof(f));
    return true;
}
static void draw(api::effect_runtime* rt){
    if(!readState && !connect())return;
    Frame f{};
    if(!readState(&f,version,0) || f.abi!=version || unsigned(f.active)>=columns*rows)return;
    auto* a=rt->get_private_data<Sheet>();
    if(!a || a->failed)return;
    if(!a->srv.handle && !a->upload(rt->get_device())){
        a->failed=true;readState(&f,version,2);return;
    }
    const auto size=ImGui::GetIO().DisplaySize;
    if(size.x<640 || size.y<360)return;
    auto* list=ImGui::GetBackgroundDrawList();
    const float k=std::min(size.x/1920.f,size.y/1080.f);
    const float age=float(GetTickCount64()-f.stamp);
    const float alpha=std::clamp((1700.f-age)/310.f,0.f,1.f);
    const float settle=std::clamp(age/95.f,0.f,1.f);
    const float x=std::round(size.x-297.f*k),y=std::round(size.y-(252.f+lift)*k);
    const auto& iconsNow=a->textures.info;
    auto tile=[&](int i,float offset,float z,float opacity){
        if(unsigned(i)>=columns*rows)return;
        float u=float(unsigned(i)%columns)/columns,v=float(unsigned(i)/columns)/rows;
        float cx=x+k*offset,cy=y+(offset==0?0.f:3.f*k);
        float dx=tw*.5f*k*z,dy=th*.5f*k*z;
        if(uint64_t texture=iconsNow.view(i)){
            equipmentTile(list,texture,i,offset==0,cx,cy,k*z,alpha*opacity,age);
            const float top=176.f;
            list->AddImage(ImTextureRef(a->srv.handle),ImVec2(cx-dx,cy-dy+top*k*z),ImVec2(cx+dx,cy+dy),
                ImVec2(u,v+top/(th*rows)),ImVec2(u+1.f/columns,v+1.f/rows),IM_COL32(255,255,255,int(alpha*opacity*255.f)));
            return;
        }
        if(useNative || i>=25){
            // A missing archive or special item keeps its caption only.
            const float top=176.f;
            const float center=cy-10.f*k*z;
            list->AddImage(ImTextureRef(a->srv.handle),ImVec2(cx-dx,center-23.f*k*z),ImVec2(cx+dx,center+33.f*k*z),
                ImVec2(u,v+top/(th*rows)),ImVec2(u+1.f/columns,v+1.f/rows),IM_COL32(255,255,255,int(alpha*opacity*255.f)));
            return;
        }
        list->AddImage(ImTextureRef(a->srv.handle),ImVec2(cx-dx,cy-dy),ImVec2(cx+dx,cy+dy),
            ImVec2(u,v),ImVec2(u+1.f/columns,v+1.f/rows),IM_COL32(255,255,255,int(alpha*opacity*255.f)));
    };
    float space=148.f+4.f*(1.f-settle);
    tile(f.previous,-space,.475f,.79f);
    tile(f.next,space,.475f,.88f);
    tile(f.active,0,.62f+.035f*(1.f-settle),1.f);
    for(float side:{-1.f,1.f}){
        if(side<0?f.previous<0:f.next<0)continue;
        float line=x+side*k*81.f,mid=y-k*12.f;
        auto col=IM_COL32(242,246,237,int(alpha*200.f));
        list->AddLine(ImVec2(line-3*k,mid-6*k),ImVec2(line+2*k,mid),col,k*2);
        list->AddLine(ImVec2(line+2*k,mid),ImVec2(line-3*k,mid+6*k),col,k*2);
    }
}
extern "C" __declspec(dllexport) bool AddonInit(HMODULE self,HMODULE host) {
    wchar_t exe[1024]{};
    DWORD n=GetModuleFileNameW(nullptr,exe,_countof(exe));
    if(!n || n>=_countof(exe))return false;
    const auto* name=wcsrchr(exe,L'\\');
    if(!name || _wcsicmp(name+1,L"ACIII.exe")!=0)return false;
    if(!reshade::register_addon(self,host))return false;
    instance=self;
    configure(exe,_countof(exe));
    reshade::register_event<Event::init_effect_runtime>(init);
    reshade::register_event<Event::destroy_effect_runtime>(release);
    reshade::register_event<Event::reshade_overlay>(draw);
    return true;
}
extern "C" __declspec(dllexport) void AddonUninit(HMODULE self,HMODULE host) {
    if(!instance)return;
    reshade::unregister_event<Event::reshade_overlay>(draw);
    reshade::unregister_event<Event::destroy_effect_runtime>(release);
    reshade::unregister_event<Event::init_effect_runtime>(init);
    reshade::unregister_addon(self,host);
    instance=nullptr;
}
