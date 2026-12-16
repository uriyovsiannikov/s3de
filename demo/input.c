#include "input.h"

static LONG dx,dy;

bool input_init(HWND window) {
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
static int down(int k) { return (GetAsyncKeyState(k)&0x8000)!=0; }
Vec3 control_camera(Camera *c,float dt,bool walking) {
    c->yaw+=dx*.0025f;
    c->pitch=fmaxf(-1.56f,fminf(1.56f,c->pitch-dy*.0025f));
    dx=dy=0;
    Vec3 keys={down('D')-down('A'),0,down('W')-down('S')};
    if(walking) {
        Quat yaw=axis_angle((Vec3){0,1,0},c->yaw);
        return vscale(rotate3(yaw,unit3(keys)),down(VK_SHIFT)?8:4);
    }
    Vec3 dir=rotate3(orientation(*c),keys);
    dir.y+=down('E')-down('Q');
    c->position=vadd(c->position,vscale(unit3(dir),dt*(down(VK_SHIFT)?21:7)));
    return (Vec3){0};
}
