#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <xinput.h>
#include "s3de/controls.h"

bool input_bind(Controls *c,unsigned action,unsigned key,unsigned button) {
    if(action>=32 || key>255 || button>65535) return false;
    c->bindings[action]=(Binding){key,button};
    return true;
}
void input_sample(Controls *c,const unsigned char keys[256],unsigned buttons) {
    unsigned held=0;
    for(unsigned i=0;i<32;i++) {
        Binding b=c->bindings[i];
        if((b.key && (keys[b.key]&128)) || (buttons&b.button)) held|=1u<<i;
    }
    c->pressed=held&~c->held;
    c->released=c->held&~held;
    c->held=held;
}
static float axis(int value,int zone) {
    if(value>zone) return (float)(value-zone)/(32767-zone);
    if(value< -zone) return (float)(value+zone)/(32768-zone);
    return 0;
}
void input_poll(Controls *c,unsigned pad) {
    BYTE keys[256]={0};
    GetKeyboardState(keys);
    XINPUT_STATE state={0};
    XINPUT_GAMEPAD p={0};
    if(pad<4 && XInputGetState(pad,&state)==ERROR_SUCCESS) p=state.Gamepad;
    input_sample(c,keys,p.wButtons);
    c->move_x=axis(p.sThumbLX,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    c->move_y=axis(p.sThumbLY,XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE);
    c->look_x=axis(p.sThumbRX,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
    c->look_y=axis(p.sThumbRY,XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE);
}
