#include "../ui/ui.h"
#include <stdlib.h>
static void console(Editor *e,const wchar_t *s) {
    static const struct { const wchar_t *word; int cmd; } commands[]={
        {L"play",PLAY},{L"stop",STOP},{L"pause",PAUSE},{L"step",STEP},
        {L"grid",GRID},{L"cube",ADD_BOX},{L"light",ADD_LIGHT},{L"undo",UNDO},
        {L"redo",REDO},{L"bvh",SHOW_BVH},{L"nav",SHOW_NAV},{L"focus",FOCUS},{L"save",SAVE_PROJECT}
    };
    notice(e,s);
    for(unsigned i=0;i<sizeof(commands)/sizeof(*commands);i++)
        if(!_wcsicmp(s,commands[i].word)) { action(e,commands[i].cmd,0); return; }
    if(!_wcsicmp(s,L"clear")) e->logged=0;
    else notice(e,L"play stop pause step grid cube light undo redo bvh nav focus save clear");
}
void edit_begin(Editor *e,Hit h) {
    if(e->input || (h.action==RENAME && !current(e))) return;
    Area a=h.rect;
    HWND owner=panel_owner(e,&a.x);
    int dpi=GetDpiForWindow(owner);
    wchar_t text[160]={0};
    if(h.action==RENAME) wcscpy(text,current(e)->name);
    if(h.action==SEARCH) wcscpy(text,e->filter);
    if(h.action==FIELD) swprintf(text,160,L"%.7g",read_field(e,h.value));
    e->editing=h;
    e->input=CreateWindowExW(0,L"EDIT",text,WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL|WS_BORDER,
        MulDiv(a.x,dpi,96),MulDiv(a.y,dpi,96),MulDiv(a.w,dpi,96),MulDiv(a.h,dpi,96),
        owner,NULL,GetModuleHandleW(NULL),NULL);
    SendMessageW(e->input,WM_SETFONT,(WPARAM)e->font,1);
    SendMessageW(e->input,EM_SETLIMITTEXT,h.action==RENAME?39:63,0);
    SendMessageW(e->input,EM_SETSEL,0,-1);
    SetFocus(e->input);
}
void edit_finish(Editor *e,bool commit) {
    if(!e->input) return;
    wchar_t text[128];
    GetWindowTextW(e->input,text,128);
    HWND input=e->input;
    e->input=NULL;
    DestroyWindow(input);
    SetFocus(e->window);
    if(!commit) return;
    Hit h=e->editing;
    if(h.action==SEARCH) { wcscpy(e->filter,text); e->scroll[TREE]=0; }
    if(h.action==COMMAND) console(e,text);
    if(h.action==RENAME && *text && current(e)) { wcscpy(current(e)->name,text); checkpoint(e); }
    if(h.action==FIELD) {
        wchar_t *end;
        float value=wcstof(text,&end);
        if(!*text || *end || !isfinite(value)) { notice(e,L"Enter a finite number"); return; }
        update_field(e,h.value,value);
        checkpoint(e);
    }
}
void shortcut(Editor *e,WPARAM key) {
    if(e->drag==2) return;
    int cmd=0;
    if(GetKeyState(VK_CONTROL)&0x8000) {
        switch(key) {
        case 'N': cmd=NEW_PROJECT; break;
        case 'O': cmd=OPEN_PROJECT; break;
        case 'S': cmd=(GetKeyState(VK_SHIFT)&0x8000)?SAVE_AS:SAVE_PROJECT; break;
        case 'Z': cmd=UNDO; break;
        case 'Y': cmd=REDO; break;
        case 'D': cmd=DUPLICATE; break;
        case 'C': cmd=COPY_OBJECT; break;
        case 'V': cmd=PASTE_OBJECT; break;
        }
    } else switch(key) {
    case VK_F2: cmd=RENAME; break;
    case VK_F5: cmd=(GetKeyState(VK_SHIFT)&0x8000)?STOP:PLAY; break;
    case VK_DELETE: cmd=DELETE_OBJECT; break;
    case 'F': cmd=FOCUS; break;
    case 'G': cmd=GRID; break;
    case 'W': cmd=MOVE_TOOL; break;
    case 'E': cmd=ROTATE_TOOL; break;
    case 'R': cmd=SCALE_TOOL; break;
    case VK_ESCAPE: cmd=e->running?STOP:SCENE_TAB; break;
    }
    action(e,cmd,0);
}
