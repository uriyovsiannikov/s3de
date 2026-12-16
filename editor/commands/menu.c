#include "../project/project.h"
#include "../ui/ui.h"
typedef struct { const wchar_t *title; int action,value; } Choice;
#define ITEM(n,a) {L##n,a,0}
#define ARG(n,a,v) {L##n,a,v}
void menu(Editor *e,int kind,int x,int y) {
    if(kind==9) { maps_menu(e,x,y); return; }
    static const Choice file[]={ITEM("Projects...",HOME_PAGE),ITEM("New project",NEW_PROJECT),ITEM("Open...",OPEN_PROJECT),
        ITEM("Save",SAVE_PROJECT),ITEM("Save as...",SAVE_AS),ITEM("Import...",IMPORT_ASSET),ITEM("Exit",QUIT),{0}};
    static const Choice edit[]={ITEM("Preferences...",PREFERENCES),ITEM("Undo",UNDO),ITEM("Redo",REDO),ITEM("Copy",COPY_OBJECT),
        ITEM("Paste",PASTE_OBJECT),ITEM("Duplicate",DUPLICATE),ITEM("Rename",RENAME),
        ARG("Move to root",UNPARENT,NO_ID),ITEM("Delete",DELETE_OBJECT),{0}};
    static const Choice view[]={ARG("Hierarchy",PANEL_TAB,TREE),ARG("Inspector",PANEL_TAB,INSPECTOR),
        ARG("Assets",PANEL_TAB,PROJECT),ARG("Console",PANEL_TAB,CONSOLE),ARG("Profiler",PANEL_TAB,PROFILER),
        ITEM("Grid",GRID),ITEM("Orthographic / perspective",ORTHOGRAPHIC),ITEM("Reset layout",RESET_LAYOUT),{0}};
    static const Choice scene[]={ITEM("Cube",ADD_BOX),ITEM("Point light",ADD_LIGHT),ITEM("Empty group",ADD_GROUP),
        ITEM("Terrain",ADD_TERRAIN),ITEM("Focus selection",FOCUS),ITEM("Use scene camera for game",USE_CAMERA),
        ITEM("Create prefab",MAKE_PREFAB),ITEM("Apply to prefab",APPLY_PREFAB),
        ITEM("Revert instance",REVERT_PREFAB),ITEM("Unlink prefab",UNLINK_PREFAB),{0}};
    static const Choice build[]={ITEM("Build Settings...",BUILD_SETTINGS),ITEM("Build game",EXPORT_GAME),ITEM("Play",PLAY),ITEM("Pause",PAUSE),
        ITEM("Single frame",STEP),ITEM("Stop",STOP),{0}};
    static const Choice tools[]={ARG("Material editor",PANEL_TAB,MATERIALS),ARG("Terrain editor",PANEL_TAB,LANDSCAPE),
        ARG("Visual script",PANEL_TAB,SCRIPT),ITEM("Colliders",SHOW_COLLIDERS),ITEM("BVH",SHOW_BVH),
        ITEM("NavMesh",SHOW_NAV),ITEM("Cycle shading mode",DEBUG_VIEW),{0}};
    static const Choice help[]={ITEM("Shortcuts and controls",ABOUT),{0}};
    static const Choice components[]={ARG("Mesh renderer",ADD_COMPONENT,BOX),ARG("Light",ADD_COMPONENT,LIGHT),
        ARG("Physics body",ADD_COMPONENT,COLLIDER),ARG("Script",PANEL_TAB,SCRIPT),{0}};
    static const Choice assets[]={ITEM("Import asset...",IMPORT_ASSET),ITEM("New material",NEW_MATERIAL),
        ITEM("New script",NEW_SCRIPT),ITEM("Open project folder",PROJECT_FOLDER),ITEM("Reload assets",REFRESH),{0}};
    static const Choice *lists[]={file,edit,view,scene,build,tools,help,components,assets};
    const Choice *choices=lists[kind];
    HMENU popup=CreatePopupMenu();
    for(unsigned i=0;choices[i].title;i++) {
        unsigned chord=shortcut_for(e,choices[i].action);
        wchar_t key[64]={0},entry[160];
        if(chord) key_name(chord,key);
        swprintf(entry,160,L"%ls\t%ls",choices[i].title,key);
        AppendMenuW(popup,MF_STRING,i+1,entry);
    }
    HWND owner=panel_owner(e,&x);
    int dpi=GetDpiForWindow(owner);
    POINT p={MulDiv(x,dpi,96),MulDiv(y,dpi,96)};
    ClientToScreen(owner,&p);
    int id=TrackPopupMenu(popup,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,owner,NULL);
    DestroyMenu(popup);
    if(id) action(e,choices[id-1].action,choices[id-1].value);
}
