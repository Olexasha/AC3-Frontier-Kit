#pragma once
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <cstring>
// Short, original one-shots. Only integer samples are kept during play.
namespace cues {
constexpr int rate=32000, frames=rate*32/100, total=29;
constexpr double tau=6.283185307179586;
struct Synth {
    uint32_t seed=1;
    double pcm[frames]{};
    double random(){
        seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
        return double(seed)*4.656612873077393e-10-1.;
    }
    void tone(double when,double freq,double decay,double volume,double bend=0.,double attack=.00065){
        const int offset=int(when*rate);
        double a=0,amp=volume;
        const double damping=std::exp(-1./(rate*decay));
        for(int i=offset;i<frames && i<offset+int(rate*decay*8);++i){
            const double t=double(i-offset)/rate;
            pcm[i]+=amp*std::min(t/attack,1.)*std::sin(a);
            a+=tau*freq*(1.+bend*std::min(1.,t/decay))/rate;amp*=damping;
        }
    }
    // Shaped noise for sliding metal, a leather pouch, wood impact or a short hiss.
    void scrape(double when,double length,double low,double high,double volume,double attack=.03,double tilt=0.){
        const int offset=int(when*rate),n=int(length*rate);
        double bass=0.,top=0.;
        const double l=1.-std::exp(-tau*low/rate),h=1.-std::exp(-tau*high/rate);
        for(int i=0;i<n && i+offset<frames;++i){
            double t=double(i)/n,s=random();
            top+=h*(s-top);bass+=l*(s-bass);
            double f=std::min(1.,t/attack)*(1.-t)*(1.-t)*(1.+tilt*t);
            pcm[i+offset]+=volume*f*(top-bass);
        }
    }
    void click(double t,double f,double gain){
        scrape(t,.016,500,9800,gain*1.25);
        tone(t,f,.005,gain*.34,-.012,.0002);tone(t,f*2.7,.006,gain*.13);
        tone(t+.002,315,.010,gain*.19,-.08);
        for(int j=0;j<7;++j)tone(t+.0003*j,f*(1.15+.77*random()),.006+.002*random(),gain*.15);
    }
    void ring(double t,double f,double gain,double length=.060){
        tone(t,f,length,gain*.32,-.002);
        tone(t,f*1.013,length*.78,gain*.17,.001);
        tone(t,f*1.854,length*.59,gain*.15);
        tone(t,f*2.732,length*.42,gain*.10);
        for(int j=0;j<14;++j)tone(t+.0003*j,f*(1.71+1.26*random()),length*(.38+.21*random()),gain*.093);
    }
    void steel(double start,double root,double gain){
        scrape(start,.208,1100,9700,gain*.83,.29,.45);
        scrape(start+.017,.146,405,6300,gain*.49,.18);
        for(int j=0;j<8;++j)
            tone(start+.007*j,root*(1.24+.52*random()),.022,gain*.059,.14,.006);
        click(start+.062,root*.65,gain*.52);
        ring(start+.061,root,gain*.73,.084);
        ring(start+.065,root*1.477,gain*.32,.059);
    }
    void wood(double t,double f,double v){
        scrape(t,.060,130,3200,v*1.25);
        tone(t,f,.019,v*.47,-.034);
        tone(t,f*1.68,.016,v*.21,-.018);
        tone(t,f*3.43,.011,v*.12);
        for(int j=0;j<8;++j)tone(t+.0006*j,f*(1.15+.69*random()),.019+.005*random(),v*.12);
    }
    void flint(double pitch){
        click(.002,1430*pitch,.72);scrape(.009,.139,580,6400,.64,.27);
        click(.039,2030*pitch,.34);click(.103,840*pitch,.96);
        ring(.104,2190*pitch,.34,.029);wood(.105,388*pitch,.53);
        click(.119,1150*pitch,.47);scrape(.115,.066,320,5200,.56,.04);
    }
    void make(int i,int16_t* output){
        std::memset(pcm,0,sizeof(pcm));seed=uint32_t(i+17)*235733u;
        switch(i){
        case 0:wood(.001,470,.58);steel(.006,1240,.76);break;
        case 1:steel(.001,1490,1.);break;
        case 2:wood(.002,206,.83);ring(.014,840,.56,.064);scrape(.008,.139,130,3200,.7,.08);break;
        case 3:wood(.002,270,.97);wood(.052,436,.41);scrape(.005,.135,120,1900,.60);break;
        case 4:steel(.002,2450,.96);click(.058,1700,.45);break;
        case 5:click(.001,2200,.68);scrape(.005,.069,980,11000,1.1,.14);
            click(.047,1380,.92);ring(.049,2570,.37,.036);break;
        case 6:scrape(.002,.124,130,2900,1.2,.23);wood(.028,177,.79);wood(.071,213,.34);break;
        case 7:wood(.002,212,.62);flint(.72);break;
        case 8:for(int j=0;j<4;++j){
            double t=.005+.031*j+.004*random(),f=1710+380*j;
            click(t,f,.40);ring(t,f,.46,.046);
        }break;
        case 9:
            scrape(.001,.043,130,2500,.53);tone(.005,350,.016,.21,-.35);
            scrape(.011,.248,1160,10400,1.16,.11,1.25);
            scrape(.029,.222,270,3800,.56,.19);
            break;
        case 10:scrape(.001,.19,220,5700,.9,.20);click(.067,1130,.5);ring(.07,2040,.26,.043);break;
        case 11:click(.002,840,.77);tone(.006,631,.043,.31,-.53);click(.06,490,.9);ring(.065,1480,.29);break;
        case 12:wood(.001,322,.81);click(.023,1450,.98);click(.073,909,.55);ring(.028,1020,.39);break;
        case 13:flint(1.);break;
        case 14:flint(1.12);click(.095,1840,.69);break;
        case 15:scrape(.000,.057,360,6000,.65,.26);
            for(int j=1;j<=6;++j)tone(.033,214.*j,.065/j+.025,.59/j,-.06);
            wood(.036,431,.24);break;
        case 16:scrape(.001,.122,1440,8200,.78,.08);click(.005,2550,.58);tone(.015,1230,.04,.12,-.36);break;
        case 17:case 20:
            scrape(.001,.156,190,3600,1.27,.15);scrape(.044,.109,750,6400,.62,.06);
            wood(.018,305.+i*5,.45);break;
        case 18:scrape(.005,.148,800,5400,.47,.23);
            tone(.009,1480,.067,.30,.087,.024);tone(.014,2980,.035,.092,.057,.016);break;
        case 25:wood(.002,128,1.);ring(.007,485,.38,.055);wood(.059,277,.31);break;
        case 26:for(int j=0;j<4;++j){click(.004+j*.023,630.+j*267,.53);ring(.01+j*.024,1130+240*j,.29,.031);}break;
        case 27:for(int j=0;j<8;++j)wood(.004+.012*j,380+random()*183,.68-.04*j);break;
        case 28:wood(.002,154,.9);ring(.005,670,.38);scrape(.012,.211,950,7400,.8,.093);break;
        default:click(.002,1070,.62);tone(.016,650.+i*5,.034,.22,.031);break;
        }
        // Sparse early reflections give the transient a short, dry room tail.
        for(int j=frames-1;j>=0;--j){
            if(j>=237)pcm[j]+=.16*pcm[j-237];
            if(j>=452)pcm[j]-=.117*pcm[j-452];
            if(j>=857)pcm[j]+=.068*pcm[j-857];
        }
        double peak=.001,power=.000001;
        for(int j=0;j<frames;++j){
            pcm[j]*=std::min(1.,double(frames-1-j)/(rate*.019));
            peak=std::max(peak,std::abs(pcm[j]));power+=pcm[j]*pcm[j];
        }
        const double gain=std::min(.86/peak,.085/std::sqrt(power/frames));
        for(int j=0;j<frames;++j)output[j]=int16_t(30600*pcm[j]*gain);
    }
};
struct Bank{
    int16_t wave[total][frames]{};
    int16_t scroll[frames]{};
    void prepare(){
        Synth synth{};
        for(int i=0;i<total;++i)synth.make(i,wave[i]);
        for(int j=0;j<rate/16;j++){
            const double t=double(j)/rate;
            scroll[j]=int16_t(2850.*std::min(1.,t/.001)*std::exp(-t/.009)*
                (std::sin(tau*1130*t)+.32*std::sin(tau*2260*t)));
        }
    }
};
} // namespace cues
