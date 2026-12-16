#include "../project/project.h"
#include "../runtime/generated.h"
#include "../ui/ui.h"

bool snapshot(Editor *,const wchar_t *);
#define CHECK_MAP(expr) do { if(!(expr)) { fprintf(log,"Failed at %d: %s\n",__LINE__,#expr); fclose(log); return false; } } while(0)
bool test_maps(Editor *e) {
    wchar_t file[260],path[260];
    if(!file_join(path,e->exe,L"maps-test.log")) return false;
    FILE *log=_wfopen(path,L"w");
    if(!log) return false;
    CHECK_MAP(file_join(file,e->exe,L"Samples\\Examples.s3project"));
    reset_layout(e); resize_editor(e);
    for(unsigned i=0;i<4;i++) {
        fprintf(log,"Opening %u\n",i); fflush(log);
        CHECK_MAP(load_map(e,file,i));
        CHECK_MAP(e->project.count>=4 && e->doc->generator==i);
        unsigned n=0,id=NO_ID;
        for(unsigned j=0;j<OBJECTS;j++) if(e->doc->items[j].mask) { n++; id=j; }
        fprintf(log,"%u entities\n",n); fflush(log);
        CHECK_MAP(n>40 && (i!=MERIDIAN || n>512));
        select_item(e,id,false);
        float x=read_field(e,0);
        update_field(e,0,x+1);
        checkpoint(e);
        CHECK_MAP(read_field(e,0)==x+1 && draw_view(e,0));
        action(e,UNDO,0);
        CHECK_MAP(read_field(e,0)==x && draw_view(e,0));
        wchar_t name[48];
        swprintf(name,48,L"map-%u.bmp",i);
        CHECK_MAP(file_join(path,e->exe,name) && snapshot(e,path));
        CHECK_MAP(play_begin(e));
        for(int frame=0;frame<4;frame++) CHECK_MAP(draw_view(e,1.f/30));
        CHECK_MAP(e->running && e->sim.tick>0);
        if(i==HARBOR) CHECK_MAP(e->play.generated->harbor.time>0);
        if(i==ALPINE) CHECK_MAP(e->play.generated->life.time>0 && terrain_tiles(e->play.generated->valley.terrain));
        if(i==MERIDIAN) CHECK_MAP(e->play.generated->time>0);
        play_end(e);
        CHECK_MAP(!e->quit && draw_view(e,0) && read_field(e,0)==x);
    }
    CHECK_MAP(file_join(path,e->exe,L"migration-test.s3scene"));
    CHECK_MAP(scene_save(path,e->scene.world,e->camera) && project_load(e,path));
    CHECK_MAP(e->doc->generator==MERIDIAN && draw_view(e,0));
    fprintf(log,"OK\n");
    fclose(log);
    return true;
}
