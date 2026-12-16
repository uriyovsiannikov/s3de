#include "../src/audio/mixer.h"
#include <stdio.h>
#undef NDEBUG
#include <assert.h>

void test_audio(void) {
    unsigned char bytes[]={
        'R','I','F','F',40,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
        1,0,1,0,128,187,0,0,0,119,1,0,2,0,16,0,'d','a','t','a',4,0,0,0,0,64,0,192};
    Wave w;
    assert(!wave_decode(&w,bytes,sizeof(bytes)-1));
    FILE *f=fopen("out/test.wav","wb");
    assert(f && fwrite(bytes,1,sizeof(bytes),f)==sizeof(bytes) && !fclose(f));
    assert(wave_open(&w,L"out/test.wav") && w.frames==2 && wave_sample(&w,1,0)==-.5f);
    Arena a;
    assert(arena_init(&a,128*1024));
    Audio *m=audio_create(&a,4);
    assert(m && audio_group(m,2,.5f,.5f));
    Sound music={.wave=&w,.group=2,.gain=1,.loop=true};
    unsigned id=audio_play(m,music);
    float samples[4096];
    audio_mix(m,samples,3);
    assert(id && samples[0]==.25f && samples[3]==-.25f && samples[4]==.25f);
    audio_stop(m,id);
    wave_close(&w);
    audio_mix(m,samples,2048);
    assert(samples[2*(1499-3)]==.125f);
    World *world=world_create(&a);
    Entity obstacle=spawn(world,(Vec3){2,0,0});
    world->mask[obstacle.id]|=COLLIDER;
    Physics *physics=physics_create(&a,world);
    Sound tone={.type=SOUND_SINE,.gain=.5f,.hz=440,.seconds=1,.spatial=true,.position={4,0,0}};
    id=audio_play(m,tone);
    assert(id && physics && audio_move(m,id,tone.position,(Vec3){-40,0,0}));
    AudioListener listener={.right={1,0,0}};
    audio_listener(m,listener,physics);
    Voice *v=m->voices;
    assert(v->pan==1 && v->pitch>1 && v->lowpass<1);
    float blocked=v->volume;
    audio_listener(m,listener,NULL);
    assert(v->volume>3*blocked && v->lowpass==1);
    audio_mix(m,samples,16);
    assert(samples[2]==0 && samples[3]>0);
    Audio *silent=audio_create(&a,1);
    assert(silent);
    AudioDevice *device=audio_open(&a,silent);
    if(device) {
        assert(audio_pump(device));
        audio_close(device);
        puts("XAudio2 buffer submission OK");
    } else puts("XAudio2 output unavailable, offline mix only");
    arena_free(&a);
    puts("Mapped WAV, bus, reverb, Doppler and occlusion OK");
}
