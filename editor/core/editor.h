#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <wchar.h>
#include <stdio.h>
#include "s3de/runtime.h"
#include "s3de/project.h"

enum { HISTORY=24, FILES_MAX=256, LOGS=48, HITS=2048 };
enum PanelId { TREE, INSPECTOR, PROJECT, CONSOLE, PROFILER, MATERIALS, LANDSCAPE, SCRIPT, PANEL_COUNT };
enum Action {
    NONE,NEW_PROJECT,OPEN_PROJECT,SAVE_PROJECT,SAVE_AS,EXPORT_GAME,QUIT,
    UNDO,REDO,DUPLICATE,DELETE_OBJECT,RENAME,COPY_OBJECT,PASTE_OBJECT,
    ADD_BOX,ADD_LIGHT,ADD_GROUP,ADD_TERRAIN,ADD_COMPONENT,REMOVE_COMPONENT,
    MOVE_TOOL,ROTATE_TOOL,SCALE_TOOL,LOCAL_SPACE,SNAP,GRID,FOCUS,
    PLAY,PAUSE,STOP,STEP,SCENE_TAB,GAME_TAB,
    SELECT_ROW,FOLD_ROW,FIELD,PANEL_TAB,SPLITTER,SEARCH,
    ASSET,IMPORT_ASSET,NEW_SCRIPT,NEW_MATERIAL,REFRESH,OPEN_FILE,
    SHOW_COLLIDERS,SHOW_BVH,SHOW_NAV,RESET_LAYOUT,DEBUG_VIEW,
    COMMAND,BRUSH,SCULPT,RESET_LAND,ADD_STEP,EDIT_STEP,DROP_STEP,SAVE_SCRIPT,
    APPLY_MATERIAL,SAVE_MATERIAL,ABOUT,MAIN_MENU,USE_CAMERA,PROJECT_FOLDER,UNPARENT,ORTHOGRAPHIC,
    MAKE_PREFAB,APPLY_PREFAB,REVERT_PREFAB,UNLINK_PREFAB,SPAWN_PREFAB,
    BUILD_SETTINGS,HOME_PAGE,PREFERENCES,RESUME,RECENT,THEME,BIND_KEY,DEFAULT_KEYS,CREATE_PROJECT,EXAMPLE_MAP
};
typedef struct { int x,y,w,h; } Area;
typedef struct { Area rect; int action,value; } Hit;
typedef struct {
    int left,right,bottom;
    int docks[PANEL_COUNT],active[3+PANEL_COUNT];
    RECT floating[PANEL_COUNT];
    bool grid,snap,local;
} Layout;
typedef struct { wchar_t name[80]; unsigned kind;
    int decoded;
    uint32_t thumb[32*32];
} AssetFile;
typedef struct { unsigned opcode,field; float value; } NodeEdit;
typedef struct {
    Document *states[HISTORY];
    unsigned first,count,position,sizes[HISTORY];
} History;
typedef struct {
    struct Preferences {
        unsigned theme,keys[20];
        wchar_t recent[5][260];
    } prefs;
    int page,binding;
    HWND window,view,input;
    struct Canvas *canvas,*main_canvas;
    HFONT font,bold,small,title;
    int dpi,width,height,mx,my;
    Area docks[3+PANEL_COUNT],viewport;
    HWND floating[PANEL_COUNT];
    struct Canvas *surfaces[PANEL_COUNT];
    int hit_offset;
    Hit hover;
    ULONGLONG hover_start;
    Layout layout;
    Hit hits[HITS],pressed,editing;
    int hit_count,scroll[PANEL_COUNT],sx,sy,axis,tool,drag;
    float pending_step;
    bool running,paused,game,dirty,changed,smoke,map_test,samples,window_test,quit;
    bool selected[OBJECTS],collapsed[OBJECTS],colliders,bvh,nav;
    unsigned primary,debug,brush;
    wchar_t exe[260],file[260],filter[64],status[160],log[LOGS][160];
    unsigned logged,frames;
    float fps,ms;
    Arena memory;
    Jobs *jobs;
    struct SelectionPass *pass;
    float ortho;
    Stage scene,play;
    Project project;
    unsigned active_map;
    Document *doc;
    History history;
    Object clipboard;
    Vec3 drag_origin;
    float drag_amount;
    Camera camera;
    Simulation sim;
    Physics *physics;
    NavMesh *navigation;
    AssetFile files[FILES_MAX];
    int file_count,asset;
    World *preview;
    bool previewing;
    float preview_angle;
    uint64_t asset_stamp;
    NodeEdit nodes[STEPS];
    unsigned node_count;
    wchar_t script[80];
    MaterialDetail detail;
    unsigned material_slot;
    ULONGLONG autosave;
} Editor;
static inline bool inside(Area r,int x,int y) {
    return x>=r.x && y>=r.y && x<r.x+r.w && y<r.y+r.h;
}
static inline Object *current(Editor *e) {
    return e->primary<OBJECTS && e->doc->items[e->primary].mask?e->doc->items+e->primary:NULL;
}
static inline Stage *shown(Editor *e) { return e->running?&e->play:&e->scene; }
void notice(Editor *,const wchar_t *);
bool editor_init(Editor *,Renderer *);
void starter(Document *);
void select_item(Editor *,unsigned,bool);
void history_reset(Editor *);
void checkpoint(Editor *);
void history_move(Editor *,int);
void restore(Editor *);
bool sync_scene(Editor *);
bool play_begin(Editor *);
void play_end(Editor *);
void edit_objects(Editor *,int,int);
void action(Editor *,int,int);
void focus_object(Editor *);
void refresh_files(Editor *);
void reset_layout(Editor *);
void layout_save(Editor *);
void layout_load(Editor *);
void resize_editor(Editor *);
bool paint(Editor *);
void viewport_overlay(UI *,void *,float,float);
bool draw_view(Editor *,float);
bool editor_smoke(Editor *);
int build_settings(Editor *);
bool window_test(Editor *);
void pass_free(Editor *);
bool pass_init(Editor *);
void remember_project(Editor *);
void preferences_load(Editor *);
void preferences_save(Editor *);
void reset_keys(Editor *);
void key_name(unsigned,wchar_t *);
void home(Editor *,int,int);
void home_draw(Editor *);
bool samples(Editor *,const wchar_t *);
bool test_maps(Editor *);
