#include "input.h"

#include <xinput.h>
Controls controls;
static LONG dx,dy;

bool input_init(HWND window) {
    const unsigned keys[]={'D','A','W','S','E','Q',VK_SHIFT};
    const unsigned buttons[]={8,4,1,2,XINPUT_GAMEPAD_RIGHT_SHOULDER,XINPUT_GAMEPAD_LEFT_SHOULDER,
        XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_Y,XINPUT_GAMEPAD_START};
    for(unsigned i=0;i<10;i++) input_bind(&controls,i,i<7?keys[i]:0,buttons[i]);
    RAWINPUTDEVICE mouse={1,2,0,window};
    return RegisterRawInputDevices(&mouse,1,sizeof(mouse))!=0;
}
void input_event(HWND window,UINT message,LPARAM data) {
    if(message==WM_RBUTTONDOWN) SetCapture(window);
    if(message==WM_KILLFOCUS || message==WM_RBUTTONUP) {
        if(GetCapture()==window) ReleaseCapture();
        dx=dy=0;
    }
    if(message!=WM_INPUT || GetCapture()!=window) return;
    RAWINPUT raw;
    UINT size=sizeof(raw);
    if(GetRawInputData((HRAWINPUT)data,RID_INPUT,&raw,&size,sizeof(raw.header))==(UINT)-1) return;
    if(raw.header.dwType!=RIM_TYPEMOUSE || (raw.data.mouse.usFlags&MOUSE_MOVE_ABSOLUTE)) return;
    dx+=raw.data.mouse.lLastX;
    dy+=raw.data.mouse.lLastY;
}
static int down(unsigned action) { return (controls.held>>action)&1; }
static Vec3 limit(Vec3 v) {
    float n=v.x*v.x+v.y*v.y+v.z*v.z;
    return n>1?unit3(v):v;
}
Vec3 control_camera(Camera *c,float dt,bool walking) {
    c->yaw+=dx*.0025f+controls.look_x*dt*2;
    c->pitch=fmaxf(-1.56f,fminf(1.56f,c->pitch-dy*.0025f+controls.look_y*dt*2));
    dx=dy=0;
    Vec3 keys={down(RIGHTWARD)-down(LEFTWARD)+controls.move_x,0,
               down(FORWARD)-down(BACKWARD)+controls.move_y};
    if(walking) {
        Quat yaw=axis_angle((Vec3){0,1,0},c->yaw);
        return vscale(rotate3(yaw,limit(keys)),down(FAST)?8:4);
    }
    Vec3 dir=rotate3(orientation(*c),keys);
    dir.y+=down(UPWARD)-down(DOWNWARD);
    c->position=vadd(c->position,vscale(limit(dir),dt*(down(FAST)?21:7)));
    return (Vec3){0};
}
