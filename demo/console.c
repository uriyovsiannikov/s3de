#define WIN32_LEAN_AND_MEAN
#include "console.h"
#include "input.h"
#include "effects.h"
#include <windowsx.h>
#include <wchar.h>

static const wchar_t *execute(Hud *h) {
    wchar_t *s=h->entry;
    if(!wcscmp(s,L"help")) return L"bloom   /   ao   /   reset   /   bind forward Z";
    const wchar_t *commands[]={L"bloom",L"ao",L"reset"};
    for(unsigned i=0;i<3;i++) if(!wcscmp(s,commands[i])) {
        effects_key(h->renderer,h->settings,"BO0"[i]);
        if(i==2) h->preset=1;
        return L"Настройки обновлены";
    }
    const wchar_t *names[]={L"right",L"left",L"forward",L"back",L"up",L"down",L"fast"};
    if(!wcsncmp(s,L"bind ",5)) for(unsigned i=0;i<7;i++) {
        size_t n=wcslen(names[i]);
        if(wcslen(s)!=n+7 || wcsncmp(s+5,names[i],n) || s[5+n]!=' ') continue;
        wchar_t key=s[6+n];
        if(key>='a' && key<='z') key-=32;
        if(key<'A' || key>'Z') break;
        if(wcschr(L"FPOBH",key)) return L"Эта клавиша занята движком";
        input_bind(&controls,i,key,controls.bindings[i].button);
        return L"Клавиша назначена";
    }
    return L"Неизвестная команда. Введите help";
}
bool hud_event(Hud *h,MSG *m,unsigned dpi) {
    UINT msg=m->message;
    WPARAM k=m->wParam;
    bool key=msg==WM_KEYDOWN || msg==WM_SYSKEYDOWN;
    if(key && (k==VK_F10 || k==VK_F6 || ((h->console || h->menu) && k==VK_ESCAPE))) {
        if(!(m->lParam&(1L<<30))) {
            h->console=k==VK_F10 && !h->console;
            h->menu=k==VK_F6 && !h->menu;
            h->mouse=(Pointer){.focus=h->console};
        }
        return true;
    }
    if(!h->console && !h->menu) return false;
    if(msg==WM_MOUSEMOVE || msg==WM_LBUTTONDOWN) {
        h->mouse.x=GET_X_LPARAM(m->lParam)*96.f/dpi;
        h->mouse.y=GET_Y_LPARAM(m->lParam)*96.f/dpi;
        if(msg==WM_LBUTTONDOWN) h->mouse.clicked=true;
        return true;
    }
    if(msg==WM_RBUTTONDOWN) return true;
    if(!h->console) return false;
    if(msg==WM_KEYDOWN) { TranslateMessage(m); return true; }
    if(msg!=WM_CHAR) return false;
    if(k==13) {
        wcscpy(h->reply,execute(h));
        h->entry[0]=0;
        h->mouse.pending=0;
    } else ui_char(&h->mouse,1,h->entry,80,(wchar_t)k);
    return true;
}
