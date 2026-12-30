// Verify native equipment, beast powers and cannon ammunition masks with the Windows
// software D3D11 device. No export of game resources.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <reshade.hpp>
#include "NativeIcons.h"
#include "EquipmentHUD.h"
#pragma comment(lib,"d3d11.lib")
namespace api=reshade::api;
static unsigned checks=0;
static void check(bool result){++checks;if(!result){printf("FAIL icon %u\n",checks);std::exit(1);}}
struct Driver {
    ID3D11Device* dev=nullptr;
    unsigned done=0,freed=0;
    bool create_resource(api::resource_desc desc,const api::subresource_data* input,
                         api::resource_usage usage,api::resource* out){
        check(usage==api::resource_usage::shader_resource && desc.texture.width==64 && desc.texture.height==64);
        constexpr unsigned regular=unsigned(sizeof(icons::references)/sizeof(icons::references[0]));
        check(done<regular+3);
        const unsigned tile=done<regular?icons::references[done].tile:icons::powers[done-regular].tile;
        {
            check(desc.texture.format==api::format::r8g8b8a8_unorm);
            check(input->row_pitch==256 && input->slice_pitch==16384);
            const auto* rgba=static_cast<const uint32_t*>(input->data);
            unsigned visible=0,clear=0;
            int slope=0;
            bool white=true;
            for(int y=0;y<64;y++)for(int x=0;x<64;x++){
                const auto color=rgba[y*64+x];
                white=white && (color&0xffffff)==0xffffff;
                if(!(color>>24))++clear;
                if((color>>24)>127){++visible;slope+=(2*x-63)*(2*y-63);}
            }
            check(white && clear>2000 && visible>100 && visible<1200);
            check((rgba[0]|rgba[63]|rgba[4032]|rgba[4095])==0xffffff);
            // Stock screenshots have the axe head at the upper left and the handle
            // at the lower right. The pistol grip is also at the lower right.
            if(tile<8 || tile==13 || tile==14)check(slope>0);
            if(tile==9)check(slope<0);
            if(tile>=22 && tile<=24){
                // Independent byte checks on the upright, filtered symbol.
                constexpr unsigned counts[]={238,442,745};
                constexpr icons::Key masks[]={0xf59c181281a51492ULL,0xb2c3dec16783f566ULL,0x5083da47f117ec30ULL};
                check(visible==counts[tile-22]);
                check(icons::fingerprint(reinterpret_cast<const BYTE*>(rgba),16384)==masks[tile-22]);
            }
            if(tile>=25){
                // After rounding the 6-bit channel and interpolating the BC1 palette,
                // check the thresholded area and orientation for each projectile.
                constexpr unsigned counts[]={967,315,703,559};
                constexpr bool slopes[]={false,true,false,false};
                check(tile<29 && visible==counts[tile-25]);
                check((slope>0)==slopes[tile-25]);
            }
        }
        D3D11_TEXTURE2D_DESC native{};
        native.Width=native.Height=64;native.ArraySize=native.MipLevels=native.SampleDesc.Count=1;
        native.Format=DXGI_FORMAT(desc.texture.format);native.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        ID3D11Texture2D* image=nullptr;
        D3D11_SUBRESOURCE_DATA content{input->data,input->row_pitch,input->slice_pitch};
        if(FAILED(dev->CreateTexture2D(&native,&content,&image)))return false;
        out->handle=uint64_t(image);++done;return true;
    }
    bool create_resource_view(api::resource texture,api::resource_usage usage,api::resource_view_desc desc,
                              api::resource_view* out){
        check(usage==api::resource_usage::shader_resource);
        D3D11_SHADER_RESOURCE_VIEW_DESC d{};
        d.Format=DXGI_FORMAT(desc.format);
        d.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;d.Texture2D.MipLevels=1;
        ID3D11ShaderResourceView* view=nullptr;
        if(!SUCCEEDED(dev->CreateShaderResourceView(reinterpret_cast<ID3D11Texture2D*>(texture.handle),&d,&view)))return false;
        out->handle=uint64_t(view);return true;
    }
    void destroy_resource(api::resource tex){reinterpret_cast<ID3D11Texture2D*>(tex.handle)->Release();++freed;}
    void destroy_resource_view(api::resource_view view){reinterpret_cast<ID3D11ShaderResourceView*>(view.handle)->Release();}
};
#include <string>
#include "Language.h"
int wmain(int argc,wchar_t** argv){
    check(argc==2);
    check(qhud::resourceID(L"Auto",0x419)==101);
    check(qhud::resourceID(L"Auto",0x409)==102);
    check(qhud::resourceID(L"RU",0x409)==101);
    check(qhud::resourceID(L"en",0x419)==102);
    check(qhud::resourceID(L"",0x407)==102);

    const std::wstring root=std::wstring(argv[1])+L"\\";

    using namespace icons;
    using namespace equipment;
    const auto bright=style(true,0.f),side=style(false,0.f),rest=style(true,1390.f);
    check(bright.fill.g>140 && bright.fill.b>bright.fill.g && bright.fill.r<40);
    check(bright.fill.b>side.fill.b && bright.fill.a<255 && side.fill.a<255);
    check(bright.ink>rest.ink && rest.fill.b<80 && rest.fill.a<side.fill.a);
    check(style(true,240.f).fill.b==bright.fill.b);
    check(style(true,750.f).fill.b>style(true,910.f).fill.b);
    check(style(true,1300.f).ink<style(true,1100.f).ink);
    check(radius(false)>radius(true));
    for(int i=0;i<int(icons::count);i++){
        const auto place=icon(i,1.f);
        check(place.half>.8f && place.half+std::hypot(place.x,place.y)<.95f);
    }
    for(auto pt:corners)check(std::abs(pt.x*pt.x+pt.y*pt.y-1.f)<.00001f);
    check(corners[0].x==1.f && corners[5].x==-1.f);
    check(corners[2].y==corners[3].y && corners[7].y==corners[8].y);
    // BC1 uses little-endian 2-bit selectors. Source top must become bottom.
    BYTE src[2048]{};
    src[0]=255;src[1]=255;src[4]=0xe4;
    src[2040+2]=255;src[2040+3]=255;src[2040+7]=0xe4;
    uint32_t mask[4096]{};
    equipmentMask(src,mask);
    check(mask[0]==0x00ffffff && mask[4032]==0xffffffff && mask[4033]==0x00ffffff);
    check((mask[4034]>>24)==170 && (mask[4035]>>24)==85);
    check((mask[60]>>24)==0 && (mask[61]>>24)==255 && (mask[62]>>24)==128 && (mask[63]>>24)==0);
    const std::wstring path=root+L"DataPC_DX11_extra.forge";
    const auto archive=path.c_str();
    Driver d{};
    check(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,
                                     &d.dev,nullptr,nullptr)));
    Textures lib{};
    lib.load(&d,L".\\absent.forge");check(lib.error && !lib.info.hits);lib.clear(&d);
    lib.load(&d,archive);
    printf("References=%u Matches=%u Views=%u Mask=%08x error=%lu\n",
           lib.info.seen,lib.info.matches,lib.info.uploads,lib.info.hits,lib.error);
    check(lib.info.seen==27 && lib.info.uploads==27);
    for(const auto& row:references){
        auto v=lib.info.view(int(row.tile));check(v!=0);
        D3D11_SHADER_RESOURCE_VIEW_DESC info{};
        reinterpret_cast<ID3D11ShaderResourceView*>(v)->GetDesc(&info);
        check(info.Format==DXGI_FORMAT_R8G8B8A8_UNORM);
    }
    check((lib.info.hits&0x1e000000)==0x1e000000);
    check((lib.info.hits&0x01c00000)==0x01c00000);
    for(const auto& row:powers)check(lib.info.view(int(row.tile))!=0);
    PowerAtlas atlas;
    for(auto leaf:{L"DataPC_DX11_6_dlc.forge",L"DataPC_DX11_8_dlc.forge",L"DataPC_DX11_10_dlc.forge"})
        check(atlas.open((root+leaf).c_str()));
    check(!atlas.open(archive));
    check(!atlas.mask({22,321,389},mask));
    check(!atlas.mask({22,195,833},mask));
    atlas.raw[145]^=1;
    check(!atlas.decode());
    check(!lib.info.view(-1) && !lib.info.view(29));
    lib.clear(&d);check(!lib.info.hits && d.freed==27 && d.done==27);
    Library test;check(test.open(archive));
    auto wrong=references[1];wrong.uid++;
    check(!test.visit(wrong,[](const BYTE*){return true;}));
    wrong=references[2];wrong.check++;
    check(!test.visit(wrong,[](const BYTE*){return true;}));
    BYTE bad[4096]{},dest[4096]{};
    for(unsigned n=0;n<4096;n+=63)check(!unpack(bad,n,dest,4096));
    bad[0]=64;check(!unpack(bad,5,dest,4096));
    d.dev->Release();
    printf("OK %u icon checks, D3D11 WARP\n",checks);
}
