#include "ui.h"

unsigned palette(Editor *e,unsigned c) {
    static const unsigned values[][3]={
        {BASE,0x0a141b,0x151219},{PANEL,0x12212c,0x231e29},{RAISED,0x1b2f3c,0x30293b},
        {HOVER,0x254557,0x463958},{ACTIVE,0x144844,0x523959},{ACCENT,0x52e6bf,0xe7a6ff},
        {DIM,0x96aebb,0xb6a9c5},{LINE,0x2a424d,0x453951},{0x15181e,0x0f1b24,0x1d1922},
        {0x182b40,0x0d3939,0x392547}
    };
    if(e->prefs.theme) for(unsigned i=0;i<sizeof(values)/sizeof(*values);i++)
        if(c==values[i][0]) return values[i][e->prefs.theme];
    return c;
}
void settings_draw(Editor *e,int x,int y) {
    label(e,(Area){x+28,y+20,320,36},L"Editor preferences",TEXT,e->title,0);
    const wchar_t *themes[]={L"Graphite",L"Ocean",L"Plum"};
    for(int i=0;i<3;i++) button(e,(Area){x+504+130*i,y+22,120,31},themes[i],THEME,i,e->prefs.theme==(unsigned)i);
    const wchar_t *names[]={L"New project",L"Open project",L"Save",L"Save as",L"Undo",L"Redo",
        L"Duplicate",L"Copy",L"Paste",L"Rename",L"Delete",L"Play",L"Stop",L"Focus",
        L"Grid",L"Move",L"Rotate",L"Scale",L"Projection",L"Snap"};
    text_at(e,x+28,y+72,830,L"Click a shortcut, then press a key with optional Ctrl or Shift. Conflicts swap keys. Esc cancels.",DIM);
    for(int i=0;i<20;i++) {
        int left=x+30+i/10*448,top=y+108+i%10*34;
        wchar_t key[64]; key_name(e->prefs.keys[i],key);
        text_at(e,left,top,180,names[i],TEXT);
        bool changing=e->binding==i+1;
        button(e,(Area){left+207,top,205,27},changing?L"Press a key…":key,BIND_KEY,i,changing);
    }
    button(e,(Area){x+28,y+462,148,34},L"Reset shortcuts",DEFAULT_KEYS,0,false);
    button(e,(Area){x+596,y+462,135,34},L"Projects",HOME_PAGE,0,false);
    button(e,(Area){x+742,y+462,148,34},L"Back to editor",RESUME,0,true);
}
