#include "../build/dialog.h"
#include "../../demo/runtime/generated.h"
#include "../ui/ui.h"

bool meridian_snapshot(const wchar_t *,World *,Camera *,bool);
bool test_branding(Profile *,const wchar_t *);
bool test_icon(const wchar_t *);
bool snapshot(Editor *,const wchar_t *);
#define CHECK_MAP(expr) do { if(!(expr)) { fprintf(log,"Failed at %d: %s\n",__LINE__,#expr); fclose(log); return false; } } while(0)
bool test_maps(Editor *e) {
    wchar_t file[260],path[260];
    if(!file_join(path,e->exe,L"maps-test.log")) return false;
    FILE *log=_wfopen(path,L"w");
    if(!log) return false;
    wchar_t root[260],name[80];
    swprintf(name,80,L"MapTest-%lu-%llu",GetCurrentProcessId(),GetTickCount64());
    CHECK_MAP(file_join(root,e->exe,name) && CreateDirectoryW(root,NULL));
    if(e->samples) {
        wcscat(name,L"\\Samples");
        CHECK_MAP(samples(e,name) && file_join(file,root,L"Samples\\Examples.s3project"));
    } else CHECK_MAP(file_join(file,e->exe,L"Samples\\Examples.s3project"));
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
        if(i==MERIDIAN) {
            float t=e->play.generated->time;
            action(e,STEP,0);
            CHECK_MAP(t>0 && draw_view(e,0) && e->play.generated->time>t);
            t=e->play.generated->time;
            CHECK_MAP(draw_view(e,.03f) && e->play.generated->time==t);
        }
        play_end(e);
        CHECK_MAP(!e->quit && draw_view(e,0) && read_field(e,0)==x);
    }
    CHECK_MAP(file_join(file,root,L"Levels.s3project") && project_save(e,file));
    CHECK_MAP(add_map(e,L"Copy.s3scene",true) && e->active_map==4);
    CHECK_MAP(add_map(e,L"Empty.s3scene",false) && e->active_map==5);
    CHECK_MAP(!add_map(e,L"Empty.s3scene",false) && !add_map(e,L"..\\Outside.s3scene",false));
    const unsigned char cue[]={
        'R','I','F','F',40,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
        1,0,1,0,128,187,0,0,0,119,1,0,2,0,16,0,'d','a','t','a',4,0,0,0,0,0,0,0};
    CHECK_MAP(resource_target(path,root,L"travel.wav"));
    FILE *wav=_wfopen(path,L"wb");
    CHECK_MAP(wav && fwrite(cue,sizeof(cue),1,wav)==1 && !fclose(wav));
    CHECK_MAP(resource_target(path,root,L"travel.s3s"));
    FILE *source=_wfopen(path,L"wb");
    CHECK_MAP(source && fputs("sound travel.wav\ncontrol fly\nset cam_x 12\nwait 0.02\nscene 3\n",source)>=0 && !fclose(source));
    wcscpy(e->doc->items[0].script,L"travel.s3s");
    e->doc->items[1]=object_default(L"Second instance",(Vec3){4,0,0});
    wcscpy(e->doc->items[1].script,L"travel.s3s");
    CHECK_MAP(project_save(e,file) && play_begin(e));
    CHECK_MAP(e->sim.instances==2 && e->sim.unique==1 && e->sim.fibers[0]!=e->sim.fibers[1]);
    CHECK_MAP(draw_view(e,PHYSICS_DT) && e->sim.audio && e->sim.host.controller==1 && e->sim.host.camera.position.x==12);
    CHECK_MAP(draw_view(e,.05f) && e->running && e->sim.active==2 && e->play.generated);
    CHECK_MAP(e->sim.document->generator==HARBOR && e->doc->generator==CUSTOM);
    play_end(e);
    CHECK_MAP(e->active_map==5 && !e->quit && draw_view(e,0) && !e->scene.generated);
    CHECK_MAP(load_map(e,file,2));
    select_item(e,e->scene.generated->harbor.beacon,false);
    unsigned beacon=e->primary;
    float x=read_field(e,0);
    update_field(e,0,x+1);
    checkpoint(e);
    CHECK_MAP(project_save(e,file) && make_startup(e));
    CHECK_MAP(project_load(e,file) && e->active_map==2 && e->doc->items[beacon].transform.position.x==x+1);
    CHECK_MAP(export_game(e,path));
    Profile profile;
    CHECK_MAP(profile_read(e,&profile));
    wcscpy(profile.title,L"Travel");
    CHECK_MAP(test_branding(&profile,root));
    profile.excluded[0]=1;
    CHECK_MAP(profile_save(e,&profile) && build_settings(e)==BUILD_RUN && test_icon(e->status));
    profile.debug=profile.hot_reload=profile.symbols=1;
    profile.compile_scripts=profile.compile_shaders=profile.packed=profile.prune=0;
    CHECK_MAP(profile_save(e,&profile) && export_game(e,path) && test_icon(path));
    CHECK_MAP(project_load(e,e->file) && map_path(path,root,L"Meridian.s3scene"));
    e->project=(Project){0};
    CHECK_MAP(project_load(e,path) && e->active_map==3 && e->project.count==6);
    CHECK_MAP(file_join(path,root,L"migration-test.s3scene"));
    CHECK_MAP(scene_save(path,e->scene.world,e->camera) && project_load(e,path));
    CHECK_MAP(e->doc->generator==MERIDIAN && draw_view(e,0));
    CHECK_MAP(meridian_snapshot(path,e->scene.world,&e->camera,true));
    Camera before=e->camera;
    e->camera.position.x+=10;
    CHECK_MAP(meridian_snapshot(path,e->scene.world,&e->camera,false) && e->camera.position.x==before.position.x);
    CHECK_MAP(project_load(e,path) && draw_view(e,0));
    fprintf(log,"OK\n");
    fclose(log);
    return true;
}
