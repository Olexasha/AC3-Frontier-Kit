#pragma once
#include <cstdint>
#include <cstring>
#include <cwchar>
// The mod contains identifiers only. Resolve the original menu textures
// inside this installation, on the render thread, once per runtime.
// No texture dumps or extracted images. The game archive is read-only.
namespace icons {
namespace api=reshade::api;
using Key=uint64_t;
struct Ref {unsigned tile,entry; Key uid,check;};
constexpr Ref references[]={
    {0,786,0x15bb340dcULL,0xe131d814bf3c1713ULL}, // IconWeapons_Small
    {1,787,0x15bb340d6ULL,0x61f6a0d2e925c64aULL}, // IconWeapons_Normal
    {2,790,0x15bb340c4ULL,0x434f41d7964c7877ULL}, // IconWeapons_Heavy
    {3,792,0x15bb340b8ULL,0xe21776e5ab77c6deULL}, // IconWeapons_Blunt
    {4,783,0x56eba7a1fULL,0x6ddee3a82bc8faa2ULL}, // IconWeapons_SmallDagger
    {5,789,0x15bb340caULL,0xe6dc3863bf8b0ebcULL}, // IconWeapons_HiddenBlade
    {6,785,0x15bb340e2ULL,0x41173f053f6deccaULL}, // IconWeapons_Unarmed
    {7,788,0x15bb340d0ULL,0xb2986d5357e66753ULL}, // IconWeapons_Musket
    {8,753,0x142e1f399ULL,0x9a2c03833247f3b7ULL}, // ThrowMoney
    {9,756,0x142e1f387ULL,0xbd31b81abee59f3aULL}, // SmokeBomb
    {10,757,0x142e1f381ULL,0xc8115fe314f007c3ULL}, // RopeDart
    {11,755,0x142e1f38dULL,0x2f3a09e5eb4f2c7bULL}, // Snare
    {12,752,0x142e1f39fULL,0xfe7b5e1e00f36fe1ULL}, // Tripmine
    {13,758,0x142e1f37bULL,0x5eb1f520b60a118bULL}, // RegularPistol
    {14,764,0x142e1f351ULL,0x6a302c169cfc78dfULL}, // DoubleBarreledPistol
    {15,765,0x142e1f34bULL,0x80839330fc305cebULL}, // Bow
    {16,760,0x142e1f36fULL,0x03194d248adfb5eeULL}, // PoisonedDarts
    {17,750,0x236af4035ULL,0x9105d87a0e7d67b7ULL}, // BaitCarnivore
    {18,767,0x103273833ULL,0x29e015fe6271660cULL}, // HorseWhistle
    {20,766,0x142e1f345ULL,0x9acdcfa866f7db76ULL}, // HerbivoreBait
    {25,771,0x1b34b6014ULL,0x8829c6a3506cef35ULL}, // IconNaval_RoundShot
    {26,774,0x1b34b5fffULL,0x05bcd7e67e4f3371ULL}, // IconNaval_ChainShot
    {27,768,0x1e7be0b83ULL,0x460739b95fcd4fa8ULL}, // IconNaval_GrapeShot
    {28,773,0x1b34b6006ULL,0x09a7ba368af5d7bcULL}, // IconNaval_HeatShot
};
constexpr unsigned count=29;
struct Readout{
    Key texture[count]{};
    unsigned hits=0,seen=0,uploads=0,matches=0;
    Key view(int i)const{return unsigned(i)<count?texture[i]:0;}
};
inline uint16_t u16(const BYTE* p){uint16_t v=0;std::memcpy(&v,p,2);return v;}
inline uint32_t u32(const BYTE* p){uint32_t v=0;std::memcpy(&v,p,4);return v;}
inline Key u64(const BYTE* p){Key v=0;std::memcpy(&v,p,8);return v;}
inline Key fingerprint(const BYTE* p,unsigned length=2048){
    Key h=14695981039346656037ULL;
    for(unsigned n=0;n<length;++n)h=(h^p[n])*1099511628211ULL;
    return h;
}
inline unsigned checksum(const BYTE* ptr,unsigned n){
    unsigned a=0,b=0;
    for(unsigned j=0;j<n;++j){a=(a+ptr[j])%65521;b=(b+a)%65521;}
    return (b<<16)|a;
}
// Bounded LZO1X reader. Both menu records and the DLC atlas use independent pages.
// A reference outside the current block or a missing end marker is invalid.
inline bool unpackPage(const BYTE* in,unsigned size,BYTE* out,unsigned limit){
    if(!size || size>8192 || !limit || limit>32768)return false;
    unsigned src=0,dst=0,prev=0;
    auto length=[&](unsigned v,unsigned mask){
        if(v)return v;
        v=mask;
        while(src<size && !in[src]){v+=255;++src;}
        return src<size?v+in[src++]:65536u;
    };
    auto literal=[&](unsigned n){
        if(n>size-src || n>limit-dst)return false;
        std::memcpy(out+dst,in+src,n);
        src+=n;dst+=n;return true;
    };
    if(in[0]>17){prev=in[src++]-17u;if(!literal(prev))return false;}
    while(src<size){
        const unsigned t=in[src++];
        if(t<16 && !prev){
            prev=length(t,15)+3;if(!literal(prev))return false;
            continue;
        }
        unsigned dist=0,n=0,tail=t&3;
        if(t<16 || t>=64){
            if(src==size)return false;
            const unsigned v=in[src++];
            if(t<16){
                dist=1+(t>>2)+4*v+(prev>=4?2048:0);
                n=prev>=4?3:2;
            }else{
                dist=1+((t>>2)&7)+8*v;n=(t>>5)+1;
            }
        }else{
            unsigned mask=t<32?7:31;
            n=2+length(t&mask,mask);
            if(size-src<2)return false;
            unsigned ref=u16(in+src);src+=2;tail=ref&3;dist=ref>>2;
            if(t<32){
                dist+=(t&8)<<11;
                if(!dist)return n==3 && src==size && dst==limit;
                // M4 long matches occur in the DLC atlas (32 KiB pages).
                dist+=16384;
            }else ++dist;
        }
        if(!dist || dist>dst || n>limit-dst)return false;
        while(n--){out[dst]=out[dst-dist];++dst;}
        prev=tail;if(!literal(tail))return false;
    }
    return false;
}
inline bool unpack(const BYTE* in,unsigned size,BYTE* out,unsigned limit){
    return size<=4096 && limit>=2048 && limit<=4096 && unpackPage(in,size,out,limit);
}
struct Library {
    HANDLE file=INVALID_HANDLE_VALUE;
    Key bytes=0;
    Library()=default;
    Library(const Library&)=delete;
    ~Library(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
    bool read(Key pos,BYTE* dst,DWORD n)const{
        if(pos>bytes || n>bytes-pos)return false;
        LARGE_INTEGER off{};off.QuadPart=LONGLONG(pos);
        DWORD done=0;
        return SetFilePointerEx(file,off,nullptr,FILE_BEGIN) && ReadFile(file,dst,n,&done,nullptr) && done==n;
    }
    bool open(const wchar_t* path){
        file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                         nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        LARGE_INTEGER size{};
        if(file==INVALID_HANDLE_VALUE || !GetFileSizeEx(file,&size) || size.QuadPart<=0)return false;
        bytes=Key(size.QuadPart);BYTE magic[8]{};
        return read(0,magic,8) && !std::memcmp(magic,"scimitar",8);
    }
    template<class Visitor>bool visit(const Ref& ref,Visitor&& visitTexture)const{
        BYTE index[20]{},header[88]{},packed[4096]{},block[4096]{};
        if(ref.tile>=count || !read(0x476+20ULL*ref.entry,index,20) ||
           u64(index+8)!=ref.uid || u32(index+16)<88 ||
           !read(u64(index),header,88) || u64(header+63)!=0x1004fa9957fbaa33ULL ||
           u16(header+78)!=1)return false;
        const unsigned n=u16(header+80),stored=u16(header+82);
        if(n<2048 || n>4096 || !stored || stored>4096 || 88+stored!=u32(index+16) ||
           !read(u64(index)+88,packed,stored))return false;
        if(checksum(packed,stored)!=u32(header+84) || !unpack(packed,stored,block,n))return false;
        const BYTE* mip=block+n-2048;
        if(fingerprint(mip)!=ref.check)return false;
        return visitTexture(mip);
    }
};
// AC III uses the luminance of the BC1 menu icons as coverage. Alpha alone
// is opaque even on black. Expand the 6-bit green channel, including both
// BC1 palette modes, once during upload. Straight alpha and white RGB keep
// bilinear sampling from producing a dark fringe against the blue HUD.
inline void greenPalette(const BYTE* block,unsigned (&values)[4]){
    const unsigned c0=u16(block),c1=u16(block+2);
    auto green=[](unsigned color){return (((color>>5)&63u)*255u+31u)/63u;};
    const unsigned a=green(c0),b=green(c1);
    values[0]=a;values[1]=b;
    values[2]=c0>c1?(2*a+b+1)/3:(a+b+1)/2;
    values[3]=c0>c1?(a+2*b+1)/3:0u;
}
#include "PowerIcons.h"
inline void equipmentMask(const BYTE* data,uint32_t (&rgba)[64*64]){
    for(unsigned n=0;n<16*16;n++){
        const BYTE* block=data+n*8;
        unsigned values[4]{};
        greenPalette(block,values);
        const unsigned x=(n%16)*4,y=(n/16)*4;
        for(unsigned row=0;row<4;row++){
            unsigned bits=block[4+row];
            // Reverse both the block rows and the scan lines within each block.
            auto* dst=rgba+(63-y-row)*64+x;
            for(unsigned col=0;col<4;col++,bits>>=2)
                dst[col]=0x00ffffffu|(values[bits&3]<<24);
        }
    }
}
struct Textures{
    api::resource image[count]{};
    api::resource_view srv[count]{};
    Readout info{};
    DWORD error=0;
    template<class Device>bool upload(Device* d,unsigned k,uint32_t (&mask)[64*64]){
        ++info.matches;
        constexpr auto fmt=api::format::r8g8b8a8_unorm;
        constexpr auto use=api::resource_usage::shader_resource;
        const api::resource_desc desc(64,64,1,1,fmt,1,api::memory_heap::default_,use);
        const api::subresource_data data{mask,256,16384};
        if(!d->create_resource(desc,&data,use,&image[k]))return false;
        if(!d->create_resource_view(image[k],use,api::resource_view_desc(fmt),&srv[k])){
            d->destroy_resource(image[k]);image[k]={};return false;
        }
        ++info.uploads;info.texture[k]=srv[k].handle;info.hits|=1u<<k;
        return true;
    }
    template<class Device>void load(Device* d,const wchar_t* path){
        Library archive;
        if(!archive.open(path)){error=GetLastError();if(!error)error=ERROR_BAD_FORMAT;return;}
        uint32_t mask[64*64]{};
        for(auto& ref:references){
            ++info.seen;
            archive.visit(ref,[&](const BYTE* ptr){
                equipmentMask(ptr,mask);
                return upload(d,ref.tile,mask);
            });
        }
        PowerAtlas atlas;
        if(atlas.load(path))for(auto& ref:powers){
            ++info.seen;
            if(atlas.mask(ref,mask))upload(d,ref.tile,mask);
        }
    }
    template<class Device>void clear(Device* d){
        for(unsigned i=0;i<count;++i){
            if(srv[i].handle)d->destroy_resource_view(srv[i]);
            if(image[i].handle)d->destroy_resource(image[i]);
        }
        *this={};
    }
};
} // namespace icons
