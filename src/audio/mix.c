#include "mixer.h"
#include <string.h>

Audio *audio_create(Arena *a,unsigned count) {
    if(!a || !count) return NULL;
    Audio *m=TAKE(a,Audio,1);
    Voice *v=TAKE(a,Voice,count);
    if(!m || !v) return NULL;
    *m=(Audio){.voices=v,.count=count};
    memset(v,0,sizeof(Voice)*count);
    for(unsigned i=0;i<AUDIO_GROUPS;i++) m->buses[i].gain=1;
    return m;
}
bool audio_group(Audio *m,unsigned i,float gain,float reverb) {
    if(!m || i>=AUDIO_GROUPS || !(gain>=0 && gain<=8 && reverb>=0 && reverb<=1)) return false;
    m->buses[i]=(Bus){gain,reverb};
    return true;
}
unsigned audio_play(Audio *m,Sound s) {
    if(!m || s.group>=AUDIO_GROUPS || !finite3(s.position) || !finite3(s.velocity) ||
       !(s.gain>=0 && s.gain<=8) || s.type>SOUND_CHIRP) return 0;
    if(s.type==SOUND_WAVE) {
        if(!s.wave || !s.wave->frames || !s.wave->rate) return 0;
    } else if(!(s.seconds>0 && s.seconds<86400 && s.hz>=0 && s.hz<AUDIO_RATE/2)) return 0;
    for(unsigned i=0;i<m->count;i++) if(!m->voices[i].id) {
        if(!++m->serial) ++m->serial;
        m->voices[i]=(Voice){.sound=s,.id=m->serial,.seed=m->serial,.volume=1,.pitch=1,.lowpass=1};
        return m->serial;
    }
    return 0;
}
void audio_stop(Audio *m,unsigned id) {
    if(m && id) for(unsigned i=0;i<m->count;i++) if(m->voices[i].id==id) m->voices[i].id=0;
}
static float generate(Voice *v,float t) {
    Sound s=v->sound;
    if(s.type==SOUND_NOISE) {
        v->seed=v->seed*1664525u+1013904223u;
        return (int32_t)v->seed/2147483648.f;
    }
    float phase=t*s.hz;
    if(s.type==SOUND_CHIRP) {
        float u=t/s.seconds;
        return sinf(6.2831853f*phase*(1+.35f*u))*sinf(3.14159265f*u);
    }
    return sinf(6.2831853f*phase);
}
static float interpolate(const Wave *w,double cursor,unsigned channel,bool loop) {
    unsigned i=(unsigned)cursor,j=i+1;
    if(j==w->frames) j=loop?0:i;
    float t=(float)(cursor-i);
    return wave_sample(w,i,channel)*(1-t)+wave_sample(w,j,channel)*t;
}
void audio_mix(Audio *m,float *out,unsigned frames) {
    for(unsigned i=0;i<frames;i++) {
        float sum[2]={0},send=0;
        for(unsigned j=0;j<m->count;j++) {
            Voice *v=m->voices+j;
            if(!v->id) continue;
            Sound s=v->sound;
            const Wave *w=s.type==SOUND_WAVE?s.wave:NULL;
            double length=w?w->frames:(double)s.seconds*AUDIO_RATE;
            float sample[2];
            if(w) {
                sample[0]=interpolate(w,v->cursor,0,s.loop);
                sample[1]=w->channels==1?sample[0]:interpolate(w,v->cursor,1,s.loop);
            } else sample[0]=sample[1]=generate(v,(float)(v->cursor/AUDIO_RATE));
            Bus bus=m->buses[s.group];
            for(unsigned k=0;k<2;k++) {
                float pan=s.spatial?sqrtf(.5f*(1+(k?v->pan:-v->pan))):1;
                v->filter[k]+=v->lowpass*(sample[k]-v->filter[k]);
                float value=v->filter[k]*pan*v->volume*s.gain*bus.gain;
                sum[k]+=value;
                send+=value*bus.send*.5f;
            }
            v->cursor+=v->pitch*(w?w->rate/(double)AUDIO_RATE:1);
            if(v->cursor>=length) {
                if(s.loop) v->cursor=fmod(v->cursor,length);
                else v->id=0;
            }
        }
        float l=m->left[m->l],r=m->right[m->r];
        m->left[m->l]=send+.46f*(l+r);
        m->right[m->r]=send+.46f*(l-r);
        m->l=(m->l+1)%1499;
        m->r=(m->r+1)%1747;
        out[2*i]=fmaxf(-1,fminf(1,sum[0]+l));
        out[2*i+1]=fmaxf(-1,fminf(1,sum[1]+r));
    }
}
