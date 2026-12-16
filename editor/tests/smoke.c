#include "../assets/assets.h"
#include "../ui/ui.h"
#include "../viewport/view.h"
bool test_prefab(Editor *);
bool test_scene(Editor *);
bool test_reload(Editor *);
bool snapshot(Editor *,const wchar_t *);
#define VERIFY(expr) do { if(!(expr)) { fprintf(log,"FAILED line %d: %s\n",__LINE__,#expr); fclose(log); return false; } } while(0)
bool editor_smoke(Editor *e) {
    wchar_t file[260];
    if(!file_join(file,e->exe,L"editor-test.log")) return false;
    FILE *log=_wfopen(file,L"w");
    if(!log) return false;
    reset_layout(e); resize_editor(e);
    VERIFY(draw_view(e,0));
    VERIFY(file_join(file,e->exe,L"editor.bmp") && snapshot(e,file));
    VERIFY(e->hit_count>20 && current(e));
    VERIFY(test_scene(e));
    wchar_t temp[260],name[64];
    swprintf(name,64,L"EditorTest-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
    VERIFY(file_join(temp,e->exe,name) && CreateDirectoryW(temp,NULL));
    VERIFY(file_join(file,temp,L"test.s3project"));
    select_item(e,2,false);
    unsigned id=e->primary;
    float x=read_field(e,0);
    update_field(e,0,x+1);
    checkpoint(e);
    VERIFY(read_field(e,0)==x+1);
    action(e,UNDO,0); VERIFY(read_field(e,0)==x);
    action(e,REDO,0); VERIFY(read_field(e,0)==x+1);
    action(e,DUPLICATE,0);
    VERIFY(e->primary!=id && current(e));
    action(e,UNDO,0);
    select_item(e,6,false);
    for(int i=0;i<e->file_count;i++) if(!_wcsicmp(e->files[i].name,L"paving.bmp")) attach_asset(e,i);
    VERIFY(*current(e)->texture && project_save(e,file));
    VERIFY(test_prefab(e));
    VERIFY(project_load(e,file));
    select_item(e,6,false);
    VERIFY(test_reload(e));
    wchar_t preset[260];
    Object sample=object_default(L"Test",(Vec3){0});
    VERIFY(file_join(preset,temp,L"test.s3surface") && preset_save(preset,current(e)));
    VERIFY(preset_load(preset,&sample) && sample.box.color.x==current(e)->box.color.x &&
        !wcscmp(sample.texture,current(e)->texture));
    action(e,NEW_SCRIPT,0);
    action(e,SAVE_SCRIPT,0);
    VERIFY(*current(e)->script);
    e->node_count=0;
    script_open(e,current(e)->script);
    VERIFY(e->node_count==2);
    e->autosave=0;
    autosave(e);
    wchar_t recovery[260];
    VERIFY(file_join(recovery,temp,L"test.s3project.auto.s3project") && GetFileAttributesW(recovery)!=INVALID_FILE_ATTRIBUTES);
    float start=read_field(e,0);
    float y=current(e)->transform.position.y;
    VERIFY(play_begin(e));
    for(unsigned i=0;i<30;i++) VERIFY(sim_step(&e->sim,1.f/60));
    VERIFY(e->play.world->local[e->play.ids[6].id].position.y<y && read_field(e,1)==y);
    VERIFY(e->play.world->local[e->play.ids[6].id].position.x>start && read_field(e,0)==start);
    action(e,PAUSE,0);
    unsigned tick=e->sim.tick;
    VERIFY(draw_view(e,.03f) && e->sim.tick==tick);
    action(e,STEP,0); VERIFY(e->sim.tick>tick && e->paused);
    action(e,STOP,0); VERIFY(!e->running && read_field(e,1)==y);
    VERIFY(project_save(e,file));
    action(e,DELETE_OBJECT,0);
    VERIFY(project_load(e,file) && e->doc->items[6].mask);
    wchar_t folder[260];
    VERIFY(export_game(e,folder));
    fwprintf(log,L"%ls\n",folder);
    fclose(log);
    return true;
}
