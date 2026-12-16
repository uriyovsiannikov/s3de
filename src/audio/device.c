#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmreg.h>
#include <xaudio2.h>
#include "s3de/audio.h"

enum { BLOCKS=4, FRAMES=1024 };
typedef HRESULT (WINAPI *CreateEngine)(IXAudio2 **,UINT32,XAUDIO2_PROCESSOR);
struct AudioDevice {
    Audio *mixer;
    HMODULE library;
    IXAudio2 *engine;
    IXAudio2MasteringVoice *master;
    IXAudio2SourceVoice *voice;
    bool com;
    unsigned next;
    float samples[BLOCKS][FRAMES*2];
};

void audio_close(AudioDevice *d) {
    if(!d) return;
    if(d->voice) IXAudio2SourceVoice_DestroyVoice(d->voice);
    if(d->master) IXAudio2MasteringVoice_DestroyVoice(d->master);
    if(d->engine) IXAudio2_Release(d->engine);
    if(d->library) FreeLibrary(d->library);
    if(d->com) CoUninitialize();
    *d=(AudioDevice){0};
}
AudioDevice *audio_open(Arena *a,Audio *m) {
    if(!a || !m) return NULL;
    size_t mark=a->used;
    AudioDevice *d=TAKE(a,AudioDevice,1);
    if(!d) return NULL;
    *d=(AudioDevice){.mixer=m};
    HRESULT hr=CoInitializeEx(NULL,COINIT_MULTITHREADED);
    d->com=SUCCEEDED(hr);
    if(!d->com && hr!=RPC_E_CHANGED_MODE) goto fail;
    d->library=LoadLibraryExW(L"xaudio2_9.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!d->library) d->library=LoadLibraryExW(L"xaudio2_8.dll",NULL,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(!d->library) goto fail;
    FARPROC address=GetProcAddress(d->library,"XAudio2Create");
    CreateEngine create;
    memcpy(&create,&address,sizeof(create));
    if(!create || FAILED(create(&d->engine,0,XAUDIO2_DEFAULT_PROCESSOR))) goto fail;
    if(FAILED(IXAudio2_CreateMasteringVoice(d->engine,&d->master,2,AUDIO_RATE,0,NULL,NULL,AudioCategory_GameEffects)))
        goto fail;
    WAVEFORMATEX format={WAVE_FORMAT_IEEE_FLOAT,2,AUDIO_RATE,AUDIO_RATE*8,8,32,0};
    if(FAILED(IXAudio2_CreateSourceVoice(d->engine,&d->voice,&format,0,1,NULL,NULL,NULL)) ||
       FAILED(IXAudio2SourceVoice_Start(d->voice,0,0))) goto fail;
    return d;
fail:
    audio_close(d);
    a->used=mark;
    return NULL;
}
bool audio_pump(AudioDevice *d) {
    if(!d || !d->voice) return false;
    XAUDIO2_VOICE_STATE state;
    IXAudio2SourceVoice_GetState(d->voice,&state,XAUDIO2_VOICE_NOSAMPLESPLAYED);
    for(unsigned i=state.BuffersQueued;i<BLOCKS;i++) {
        float *samples=d->samples[d->next];
        audio_mix(d->mixer,samples,FRAMES);
        XAUDIO2_BUFFER block={.AudioBytes=sizeof(d->samples[0]),.pAudioData=(const BYTE*)samples};
        if(FAILED(IXAudio2SourceVoice_SubmitSourceBuffer(d->voice,&block,NULL))) return false;
        d->next=(d->next+1)%BLOCKS;
    }
    return true;
}
