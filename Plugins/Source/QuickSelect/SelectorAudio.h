#pragma once
#include "CueBank.h"
#include <xaudio2.h>
#include <objbase.h>
#pragma comment(lib,"ole32.lib")
// Independent audio engine. Never stop or alter the game's own sound channels.
namespace sfx {
static cues::Bank bank;
static IXAudio2* engine=nullptr;
static IXAudio2MasteringVoice* bus=nullptr;
static IXAudio2SourceVoice* voice[4]{};
static volatile LONG enabled=0;
static uint64_t last=0;
static unsigned channel=0;
using StartAudio=HRESULT(WINAPI*)(IXAudio2**,UINT32,XAUDIO2_PROCESSOR);
static void release(){
    for(auto& v:voice)if(v){v->DestroyVoice();v=nullptr;}
    if(bus){bus->DestroyVoice();bus=nullptr;}
    if(engine){engine->Release();engine=nullptr;}
}
static bool init(StartAudio start,float volume){
    if(FAILED(start(&engine,0,XAUDIO2_DEFAULT_PROCESSOR)) || !engine)return false;
    if(FAILED(engine->CreateMasteringVoice(&bus)))return false;
    if(FAILED(bus->SetVolume(volume)))return false;
    WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,cues::rate,cues::rate*2,2,16,0};
    for(auto& v:voice)if(FAILED(engine->CreateSourceVoice(&v,&fmt,XAUDIO2_VOICE_NOPITCH,1.f)))return false;
    return true;
}
inline void setup(const wchar_t* config){
    unsigned level=std::min(100u,GetPrivateProfileIntW(L"QuickSelect",L"SelectVolume",40,config));
    if(!level){record("SOUND disabled");return;}
    HMODULE dll=LoadLibraryExW(L"xaudio2_9.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!dll){record("SOUND unavailable XAudio2");return;}
    const auto symbol=GetProcAddress(dll,"XAudio2Create");
    StartAudio start=nullptr;static_assert(sizeof(start)==sizeof(symbol));
    std::memcpy(&start,&symbol,sizeof(start));
    HRESULT hr=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    if(start && SUCCEEDED(hr) && init(start,float(level)*.01f)){
        bank.prepare();
        InterlockedExchange(&enabled,1);
        record("SOUND ready volume=%u",level);
    }else{
        release();FreeLibrary(dll);record("SOUND device unavailable");
    }
    if(SUCCEEDED(hr))CoUninitialize();
}
static bool queue(IXAudio2SourceVoice* v,const int16_t* samples,unsigned n){
    XAUDIO2_BUFFER buf{};
    buf.Flags=XAUDIO2_END_OF_STREAM;buf.AudioBytes=n*2;
    buf.pAudioData=reinterpret_cast<const BYTE*>(samples);
    return SUCCEEDED(v->Stop()) && SUCCEEDED(v->FlushSourceBuffers()) &&
           SUCCEEDED(v->SubmitSourceBuffer(&buf)) && SUCCEEDED(v->Start());
}
inline void play(int tile,bool wheelInput,uint64_t now){
    if(unsigned(tile)>=cues::total || !InterlockedCompareExchange(&enabled,0,0))return;
    if(now-last<45)return;
    last=now;
    const bool item=queue(voice[channel++%3],bank.wave[tile],cues::frames);
    const bool tick=!wheelInput || queue(voice[3],bank.scroll,cues::rate/16);
    if(!item || !tick){InterlockedExchange(&enabled,0);record("SOUND playback failed");return;}
    record("SOUND tile=%d wheel=%u",tile,unsigned(wheelInput));
}
} // namespace sfx
