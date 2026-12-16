#include "../ui/ui.h"
#include "../assets/assets.h"
#include <shellapi.h>
#include <string.h>
static void script_command(Editor *e,int cmd,int value) {
    if(cmd==NEW_SCRIPT) {
        *e->script=0;
        e->node_count=2;
        e->nodes[0]=(NodeEdit){1,0,.1f};
        e->nodes[1]=(NodeEdit){3,0,.5f};
        set_tab(e,SCRIPT);
    }
    if(cmd==ADD_STEP && e->node_count<STEPS) e->nodes[e->node_count++]=(NodeEdit){3,0,1};
    if(cmd==DROP_STEP && (unsigned)value<e->node_count) {
        e->node_count--;
        memmove(e->nodes+value,e->nodes+value+1,(e->node_count-value)*sizeof(NodeEdit));
    }
    if(cmd==EDIT_STEP && (unsigned)(value%100)<e->node_count) {
        NodeEdit *n=e->nodes+value%100;
        if(value>=100) n->field=(n->field+1)%(n->opcode==6?3:13);
        else {
            n->opcode=(n->opcode+1)%8;
            if(n->opcode==7) n->value=1;
        }
    }
    if(cmd==SAVE_SCRIPT) script_save(e);
}
void action(Editor *e,int cmd,int value) {
    if(!cmd) return;
    if(cmd>=HOME_PAGE || e->page) { home(e,cmd,value); return; }
    if(cmd==MAIN_MENU) { menu(e,value,e->mx,e->my); return; }
    if(cmd==QUIT) { SendMessageW(e->window,WM_CLOSE,0,0); return; }
    if(cmd==PANEL_TAB) { set_tab(e,value); return; }
    if(cmd==PLAY) { e->previewing=false; if(play_begin(e)) e->paused=false; return; }
    if(cmd==STOP) { play_end(e); return; }
    if(cmd==PAUSE && e->running) { e->paused=!e->paused; return; }
    if(cmd==STEP) {
        e->previewing=false;
        if(play_begin(e)) {
            e->paused=true;
            e->pending_step+=1.f/60;
        }
        return;
    }
    if(cmd==SCENE_TAB || cmd==GAME_TAB) { e->previewing=false; e->game=cmd==GAME_TAB; return; }
    if(cmd==SHOW_COLLIDERS) e->colliders=!e->colliders;
    if(cmd==SHOW_BVH) e->bvh=!e->bvh;
    if(cmd==SHOW_NAV) { e->nav=!e->nav; notice(e,L"NavMesh uses the first terrain surface"); }
    if(cmd==DEBUG_VIEW) { e->debug=(e->debug+1)%VIEW_COUNT; debug_view(e->scene.gpu,e->debug); }
    if(cmd==ORTHOGRAPHIC) e->ortho=e->ortho?0:10;
    if(cmd==GRID) e->layout.grid=!e->layout.grid;
    if(cmd==RESET_LAYOUT) { reset_layout(e); resize_editor(e); }
    if(cmd==ABOUT) MessageBoxW(e->window,L"RMB + WASD   Free flight\nQ / E   Descend / ascend\n"
        L"Ctrl + click   Multi-select\nDrag rows to parent, tabs to dock\nDouble-click a tab to detach\n"
        L"Edit > Preferences   View and change shortcuts\nDrag files into Assets. Double-click to apply.",L"S3DE Editor",MB_OK);
    if(e->running && cmd!=COMMAND) return;
    if(cmd==BUILD_SETTINGS) { build_settings(e); return; }
    if(cmd>=MAKE_PREFAB && cmd<=UNLINK_PREFAB) prefab(e,cmd,NULL);
    if(cmd>=NEW_PROJECT && cmd<=EXPORT_GAME) project_command(e,cmd);
    if(cmd==UNDO || cmd==REDO) history_move(e,cmd==UNDO?-1:1);
    if((cmd>=DUPLICATE && cmd<=REMOVE_COMPONENT && cmd!=RENAME) || cmd==UNPARENT)
        edit_objects(e,cmd,value);
    if(cmd==SELECT_ROW) {
        e->previewing=false; e->game=false;
        select_item(e,value,(GetKeyState(VK_CONTROL)&0x8000)!=0);
        e->scroll[INSPECTOR]=0;
    }
    if(cmd==FOLD_ROW) e->collapsed[value]=!e->collapsed[value];
    if(cmd==FOCUS) focus_object(e);
    if(cmd==USE_CAMERA) { e->doc->camera=e->camera; checkpoint(e); notice(e,L"Game camera updated"); }
    if(cmd==SNAP) e->layout.snap=!e->layout.snap;
    if(cmd==LOCAL_SPACE) e->layout.local=!e->layout.local;
    if((cmd>=MOVE_TOOL && cmd<=SCALE_TOOL) || cmd==SCULPT) { e->tool=cmd; e->game=e->previewing=false; }
    if(cmd==BRUSH) e->brush=value;
    if(cmd==RESET_LAND) { memset(e->doc->heights,0,sizeof(e->doc->heights)); checkpoint(e); }
    if(cmd==RENAME || cmd==SEARCH || cmd==COMMAND || cmd==FIELD) {
        Hit h=e->pressed;
        if(cmd==RENAME) h.rect=(Area){e->width/2-120,7,240,26};
        h.action=cmd; h.value=value;
        edit_begin(e,h);
    }
    if(cmd==NEW_SCRIPT || (cmd>=ADD_STEP && cmd<=SAVE_SCRIPT)) script_command(e,cmd,value);
    if(cmd==OPEN_FILE) {
        if(value>=0 && value<e->file_count) script_open(e,e->files[value].name);
        if(value==-1 && current(e)) script_open(e,current(e)->script);
        if(value==-2 && current(e)) { *current(e)->script=0; checkpoint(e); }
    }
    if(cmd==ASSET) preview_asset(e,value);
    if(cmd==PROJECT_FOLDER) ShellExecuteW(e->window,L"open",e->scene.root,NULL,NULL,SW_SHOW);
    if(cmd==REFRESH) {
        bool ok=stage_reload(&e->scene);
        refresh_files(e);
        notice(e,sync_scene(e) && ok?L"Assets refreshed":L"Missing or invalid asset");
    }
    if(cmd==IMPORT_ASSET) {
        wchar_t file[260]={0};
        if(choose_file(e,file,false,L"Assets\0*.glb;*.gltf;*.obj;*.s3mesh;*.s3tex;*.png;*.bmp;*.jpg;*.wav;*.s3s;*.s3mat;*.s3surface;*.s3prefab\0\0",NULL))
            import_file(e,file);
    }
    if(cmd==NEW_MATERIAL && current(e)) {
        current(e)->detail=(MaterialDetail){0};
        current(e)->surface=default_surface();
        current(e)->material=(Material){0,1,0};
        *current(e)->texture=0;
        checkpoint(e);
        set_tab(e,MATERIALS);
    }
    if(cmd==SAVE_MATERIAL && current(e)) {
        wchar_t file[260]={0};
        if(e->project.count) resource_target(file,e->scene.root,L"Material.s3surface");
        if(choose_file(e,file,true,L"S3DE surface\0*.s3surface\0\0",L"s3surface"))
            notice(e,preset_save(file,current(e))?L"Material saved":L"Save failed");
        refresh_files(e);
    }
}
