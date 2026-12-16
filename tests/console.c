#define WIN32_LEAN_AND_MEAN
#include "../demo/console.h"
#include "../demo/input.h"
#undef NDEBUG
#include <assert.h>

static void command(Hud *h,const wchar_t *s) {
    for(;*s;s++) assert(hud_event(h,&(MSG){.message=WM_CHAR,.wParam=*s},96));
    assert(hud_event(h,&(MSG){.message=WM_CHAR,.wParam=13},96));
}
void test_console(Renderer *r) {
    RenderSettings settings=render_defaults();
    Hud h={.renderer=r,.settings=&settings};
    assert(hud_event(&h,&(MSG){.message=WM_SYSKEYDOWN,.wParam=VK_F10},96) && h.console);
    command(&h,L"bind forward z");
    assert(controls.bindings[FORWARD].key=='Z');
    command(&h,L"bloom");
    assert(!settings.bloom);
    command(&h,L"reset");
    assert(settings.bloom>0);
    assert(hud_event(&h,&(MSG){.message=WM_KEYDOWN,.wParam=VK_ESCAPE},96) && !h.console);
}
