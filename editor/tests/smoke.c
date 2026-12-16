#include "../assets/assets.h"
#include "../ui/ui.h"
#include "../viewport/view.h"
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
    float y=current(e)->transform.position.y;
    VERIFY(play_begin(e));
    for(unsigned i=0;i<30;i++) VERIFY(sim_step(&e->sim,1.f/60));
    VERIFY(e->play.world->local[e->play.ids[6].id].position.y<y && read_field(e,1)==y);
    action(e,PAUSE,0);
    unsigned tick=e->sim.tick;
    VERIFY(draw_view(e,.03f) && e->sim.tick==tick);
    action(e,STEP,0); VERIFY(e->sim.tick>tick && e->paused);
    action(e,STOP,0); VERIFY(!e->running && read_field(e,1)==y);
    VERIFY(file_join(file,e->exe,L"test.s3project") && project_save(e,file));
    action(e,DELETE_OBJECT,0);
    VERIFY(project_load(e,file) && e->doc->items[6].mask);
    wchar_t folder[260];
    VERIFY(export_game(e,folder));
    fwprintf(log,L"%ls\n",folder);
    fclose(log);
    return true;
}
