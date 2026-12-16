#include "life.h"

void ambience_start(Life *l,Arena *a) {
    Audio *m=l->audio=audio_create(a,20);
    if(!m) return;
    l->device=audio_open(a,m);
    if(!l->device) return;
    audio_group(m,1,1,.28f);
    audio_group(m,2,1,.12f);
    audio_play(m,(Sound){.type=SOUND_NOISE,.seconds=4,.group=3,.gain=.09f,.loop=true});
    audio_play(m,(Sound){.type=SOUND_NOISE,.seconds=5,.group=4,.gain=.024f,.loop=true});
}
void ambience_tick(Life *l,Camera c,float dt) {
    if(!l->device) return;
    Audio *m=l->audio;
    float clouds=.46f-.44f*cosf(l->valley->time*.048f+l->valley->weather);
    audio_group(m,3,fmaxf(0,(clouds-.64f)*3.65f),.12f);
    audio_group(m,4,.26f+.21f*cosf(l->time*.83f)+clouds,.24f);
    float speed=sqrtf(dot3(l->velocity,l->velocity));
    l->step_timer-=dt;
    l->bird_timer-=dt;
    if(l->grounded && speed>.1f && l->step_timer<=0) {
        audio_play(m,(Sound){.type=SOUND_NOISE,.seconds=.066f,.group=2,.gain=.085f,
            .spatial=true,.position=l->feet});
        l->step_timer=1.65f/speed;
    }
    if(l->bird_timer<=0) {
        float a=l->time*.87f;
        Vec3 bird=vadd(l->feet,(Vec3){6*cosf(a),4,5*sinf(a)});
        audio_play(m,(Sound){.type=SOUND_CHIRP,.seconds=.22f,.hz=1390+270*sinf(a),
            .group=1,.gain=.32f,.spatial=true,.position=bird});
        for(unsigned i=0;i<DEER;i++) if(l->herd[i].fleeing) {
            audio_play(m,(Sound){.type=SOUND_CHIRP,.seconds=.43f,.hz=328,.group=1,
                .gain=.4f,.spatial=true,.position=l->agents[i].position,.velocity=l->agents[i].velocity});
            break;
        }
        l->bird_timer=2.7f+1.35f*cosf(a);
    }
    audio_listener(m,(AudioListener){c.position,l->velocity,rotate3(orientation(c),(Vec3){1,0,0})},l->obstacles);
    if(!audio_pump(l->device)) {
        audio_close(l->device);
        l->device=NULL;
    }
}
