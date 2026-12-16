#include "s3de/runtime.h"
#include <wchar.h>

typedef struct { wchar_t name[32]; Wave wave; } Clip;
struct GameAudio {
    Audio *mixer;
    AudioDevice *device;
    Clip clips[128];
    unsigned count;
};
bool game_sound(void *context,const wchar_t *name) {
    Simulation *s=context;
    if(!s->audio) {
        s->audio=TAKE(&s->memory,struct GameAudio,1);
        if(!s->audio) return false;
        s->audio->mixer=audio_create(&s->memory,32);
        if(!s->audio->mixer) return false;
        s->audio->device=audio_open(&s->memory,s->audio->mixer);
    }
    struct GameAudio *a=s->audio;
    unsigned i=0;
    while(i<a->count && _wcsicmp(a->clips[i].name,name)) i++;
    if(i==a->count) {
        wchar_t file[260];
        if(i>=128 || !resource_path(file,s->stage->root,name) || !wave_open(&a->clips[i].wave,file)) return false;
        wcscpy(a->clips[i].name,name);
        a->count++;
    }
    if(a->device) audio_play(a->mixer,(Sound){.wave=&a->clips[i].wave,.gain=1});
    return true;
}
void game_audio_tick(Simulation *s) {
    if(s->audio && s->audio->device) audio_pump(s->audio->device);
}
void game_audio_close(Simulation *s) {
    if(!s->audio) return;
    audio_close(s->audio->device);
    for(unsigned i=0;i<s->audio->count;i++) wave_close(&s->audio->clips[i].wave);
}
