// Included inside icons after Library. The DLC HUD imports its tool symbols
// from ac3dlc_blud, not the standalone MapDesc records used by the base game.
// The original 512 x 1024 BC1 texture and the symbols share a nine-page record.
struct Power {unsigned tile,x,y;};
constexpr Power powers[]={
    {22,195,389}, // ac3dlcToolIconWolfPower, image 1
    {23,  1,195}, // ac3dlcToolIconEaglePower, image 9
    {24,195,  1}, // ac3dlcToolIconBearPower, image 11
};
struct PowerAtlas {
    static constexpr unsigned packed=16531,head=1838,bytes=head+512*1024/2;
    static constexpr Key signature=0x1004fa9957fbaa33ULL;
    BYTE* raw=static_cast<BYTE*>(HeapAlloc(GetProcessHeap(),0,packed+bytes));
    PowerAtlas()=default;
    PowerAtlas(const PowerAtlas&)=delete;
    PowerAtlas& operator=(const PowerAtlas&)=delete;
    ~PowerAtlas(){if(raw)HeapFree(GetProcessHeap(),0,raw);}
    bool decode(){
        if(!raw || fingerprint(raw,packed)!=0xd9e010fd8a5c2b83ULL ||
           u64(raw+77)!=signature || u16(raw+92)!=9)return false;
        BYTE* out=raw+packed;
        unsigned src=130,dst=0;
        for(unsigned j=0;j<9;++j){
            const unsigned n=u16(raw+94+4*j),stored=u16(raw+96+4*j);
            if(n!=(j==8?head:32768u) || src+4+stored>packed || dst+n>bytes)return false;
            const BYTE* p=raw+src+4;
            if(checksum(p,stored)!=u32(raw+src) || !unpackPage(p,stored,out+dst,n))return false;
            src+=4+stored;dst+=n;
        }
        return src==packed && dst==bytes && u32(out+1689)==512 && u32(out+1693)==1024 &&
               u32(out+1834)==bytes-head && fingerprint(out,bytes)==0x8ed78e53fd06fc85ULL;
    }
    bool open(const wchar_t* path){
        Library archive;
        BYTE index[20]{};
        return raw && archive.open(path) && archive.read(0x476+20ULL*113,index,20) &&
               u64(index+8)==0x646d4cb9eULL && u32(index+16)==packed &&
               archive.read(u64(index),raw,packed) && decode();
    }
    bool load(const wchar_t* extra){
        // The three copies of this specific record are identical. Only one
        // is needed and the rest of the HUD works with no DLC installed.
        const auto* slash=std::wcsrchr(extra,L'\\');
        wchar_t path[1024]{};
        if(!slash || size_t(slash-extra)>=980)return false;
        constexpr const wchar_t* files[]={L"DataPC_DX11_6_dlc.forge",L"DataPC_DX11_8_dlc.forge",L"DataPC_DX11_10_dlc.forge"};
        for(auto* file:files){
            wcsncpy_s(path,extra,size_t(slash-extra)+1);
            wcscat_s(path,file);
            if(open(path))return true;
        }
        return false;
    }
    bool mask(const Power& icon,uint32_t (&rgba)[64*64])const{
        if(!raw || icon.x>512-192 || icon.y>1024-192)return false;
        const BYTE* pixels=raw+packed+head;
        // Placement in the original UI is top-down. Flip the atlas once,
        // crop the 192 px sprite inside its gutter and area-filter to the
        // same dimensions as the equipment icons, including the thin cloak.
        for(unsigned y=0;y<64;y++)for(unsigned x=0;x<64;x++){
            unsigned sum=0;
            for(unsigned dy=0;dy<3;dy++)for(unsigned dx=0;dx<3;dx++){
                unsigned u=icon.x+3*x+dx,v=1023-(icon.y+3*y+dy);
                const BYTE* block=pixels+8*((v/4)*128+(u/4));
                unsigned palette[4]{};
                greenPalette(block,palette);
                sum+=palette[(block[4+(v%4)]>>(2*(u%4)))&3];
            }
            rgba[y*64+x]=0xffffffu|(((sum+4)/9)<<24);
        }
        return true;
    }
};
