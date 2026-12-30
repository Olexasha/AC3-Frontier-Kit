#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <cstdint>
static void record(const char*,...){}
#include "SelectorAudio.h"
static int checks=0;
static void check(bool ok){++checks;if(!ok){printf("FAIL sound %d\n",checks);std::exit(1);}}
int main(){
    using namespace cues;
    auto& sounds=sfx::bank;sounds.prepare();
    for(int i=0;i<total;++i){
        double power=0;int peak=0;
        for(int16_t value:sounds.wave[i]){
            power+=double(value)*value;
            peak=std::max(peak,std::abs(int(value)));
        }
        check(peak>9000 && peak<=27000);check(power/frames>500.*500.);
        check(sounds.wave[i][0]==0 && sounds.wave[i][frames-1]==0);
        if(i<19)for(int j=0;j<i;++j)check(std::memcmp(sounds.wave[i],sounds.wave[j],frames*2)!=0);
    }
    check(!sfx::enabled);
    // Standalone test creates a short WAV only from our own synthesis.
    FILE* fp=nullptr;check(!fopen_s(&fp,"SelectionPreview.wav","wb"));
    constexpr unsigned ids[]={1,9,13,5,8,15,2,3,25,26,27,28};
    constexpr unsigned bytes=unsigned(_countof(ids)*rate);
    auto four=[&](uint32_t x){return fwrite(&x,4,1,fp)==1;};
    check(four(0x46464952)&&four(bytes+36)&&four(0x45564157)&&four(0x20746d66)&&
          four(16)&&four(65537)&&four(rate)&&four(rate*2)&&four(0x100002)&&four(0x61746164)&&four(bytes));
    for(unsigned i:ids)for(int n=0;n<rate/2;++n){
        const int16_t value=n<frames?int16_t(.69*(sounds.wave[i][n]+sounds.scroll[n])):0;
        fwrite(&value,2,1,fp);
    }
    check(ftell(fp)==bytes+44);fclose(fp);
    printf("OK %d audio checks, %d cues\n",checks,total);
}