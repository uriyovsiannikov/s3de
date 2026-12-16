#include "../ui/ui.h"

static const int commands[]={NEW_PROJECT,OPEN_PROJECT,SAVE_PROJECT,SAVE_AS,UNDO,REDO,DUPLICATE,
    COPY_OBJECT,PASTE_OBJECT,RENAME,DELETE_OBJECT,PLAY,STOP,FOCUS,GRID,MOVE_TOOL,ROTATE_TOOL,
    SCALE_TOOL,ORTHOGRAPHIC,SNAP};
void reset_keys(Editor *e) {
    unsigned defaults[]={256+'N',256+'O',256+'S',768+'S',256+'Z',256+'Y',256+'D',256+'C',
        256+'V',VK_F2,VK_DELETE,VK_F5,512+VK_F5,'F','G','W','E','R','O','X'};
    memcpy(e->prefs.keys,defaults,sizeof(defaults));
    e->binding=0;
}
void key_name(unsigned chord,wchar_t *out) {
    wchar_t key[32]={0};
    unsigned code=chord&255;
    LONG scan=MapVirtualKeyW(code,MAPVK_VK_TO_VSC)<<16;
    if(code==VK_DELETE || code==VK_INSERT) scan|=1<<24;
    if(!GetKeyNameTextW(scan,key,32)) swprintf(key,32,L"VK %u",code);
    swprintf(out,64,L"%ls%ls%ls",chord&256?L"Ctrl+":L"",chord&512?L"Shift+":L"",key);
}
void shortcut(Editor *e,WPARAM key) {
    if((e->drag && e->drag!=6) || key==VK_CONTROL || key==VK_SHIFT || key==VK_MENU) return;
    unsigned chord=(unsigned)key+(GetKeyState(VK_CONTROL)&0x8000?256:0)+(GetKeyState(VK_SHIFT)&0x8000?512:0);
    if(e->running && e->game && key!=VK_ESCAPE && chord!=shortcut_for(e,STOP)) {
        if(!e->paused) generated_key(&e->play,(unsigned)key);
        return;
    }
    if(e->binding) {
        int n=e->binding-1;
        if(key!=VK_ESCAPE) {
            for(int i=0;i<20;i++) if(e->prefs.keys[i]==chord) e->prefs.keys[i]=e->prefs.keys[n];
            e->prefs.keys[n]=chord;
            preferences_save(e);
        }
        e->binding=0;
    } else if(key==VK_ESCAPE) action(e,e->page?RESUME:e->running?STOP:SCENE_TAB,0);
    else for(int i=0;i<20;i++) if(e->prefs.keys[i]==chord) {
        if(!e->page || i<2) action(e,commands[i],0);
        break;
    }
    InvalidateRect(e->window,NULL,FALSE);
}
unsigned shortcut_for(Editor *e,int cmd) {
    for(int i=0;i<20;i++) if(commands[i]==cmd) return e->prefs.keys[i];
    return 0;
}
