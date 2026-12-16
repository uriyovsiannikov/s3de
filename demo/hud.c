#include "hud.h"
#include "effects.h"
#include <wchar.h>

static void profile(UI *u,Hud *hud,float x) {
    Timeline t=renderer_timeline(hud->renderer);
    const wchar_t *names[]={L"Тени",L"Глубина",L"Свет",L"Материалы",L"Постобработка"};
    Panel p=ui_panel(u,NULL,(Rect){x,20,350,253});
    ui_text(u,ui_row(&p,30),L"Кадр      CPU  /  GPU     мс",0xffffffff,true);
    double max=.05;
    for(unsigned i=0;i<PASS_COUNT;i++) max=fmax(max,fmax(t.cpu[i],t.gpu[i]));
    for(unsigned i=0;i<PASS_COUNT;i++) {
        wchar_t s[64];
        Rect b=ui_row(&p,34);
        ui_text(u,b,names[i],0xffe6edf6,false);
        swprintf(s,64,L"%.2f    %.2f",t.cpu[i],t.gpu[i]);
        ui_text(u,(Rect){b.x+222,b.y,98,b.h},s,0xffd0e2ec,false);
        ui_fill(u,(Rect){b.x+113,b.y+9,96*t.cpu[i]/max,6},0xffffbf64);
        ui_fill(u,(Rect){b.x+113,b.y+18,96*t.gpu[i]/max,6},0xff62efd0);
    }
}
static void settings(UI *u,Hud *hud) {
    Panel p=ui_panel(u,&hud->mouse,(Rect){20,110,265,280});
    ui_text(u,ui_row(&p,32),L"Экспозиция",0xffffffff,true);
    const wchar_t *labels[]={L"Приглушённая",L"Обычная",L"Яркая"};
    if(ui_list(&p,labels,3,&hud->preset)) {
        hud->settings->exposure=(float[]){.55f,1,1.65f}[hud->preset];
        renderer_settings(hud->renderer,*hud->settings);
    }
    RenderSettings *s=hud->settings;
    if(ui_button(&p,L"Свечение",s->bloom>0)) effects_key(hud->renderer,s,'B');
    if(ui_button(&p,L"Затенение SSAO",s->occlusion>0)) effects_key(hud->renderer,s,'O');
    if(ui_button(&p,L"Мягкие тени",s->shadow_softness>0)) effects_key(hud->renderer,s,'H');
}
void hud_draw(UI *u,void *context,float w,float h) {
    Hud *hud=context;
    Panel p=ui_panel(u,NULL,(Rect){20,20,245,78});
    ui_text(u,ui_row(&p,26),hud->valley?L"ПЕРЕВАЛ    /    02":L"МЕРИДИАН    /    01",0xff8affdf,true);
    ui_text(u,ui_row(&p,23),hud->paused?L"Пауза    ·    P  продолжить":
        hud->valley?L"T  Время    ·    R  Погода":hud->walking?L"Пешком    ·    F  полёт":L"Полёт    ·    F  идти пешком",0xfff1f5fa,false);
    if(hud->profile) profile(u,hud,w-370);
    if(hud->menu) settings(u,hud);
    if(hud->console) {
        Panel c=ui_panel(u,&hud->mouse,(Rect){20,h-116,fminf(580,w-40),96});
        ui_text(u,ui_row(&c,28),hud->reply[0]?hud->reply:L"Консоль     /     help",0xff8affdf,false);
        ui_field(&c,1,hud->entry);
    } else {
        ui_fill(u,(Rect){20,h-54,406,34},0xd5111c28);
        ui_text(u,(Rect){33,h-54,386,34},L"F4   Профиль      F6   Графика      F10   Консоль",0xffeff6ff,false);
    }
}
