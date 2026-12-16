#include "build.h"
#include <string.h>

bool dependencies(Editor *,const Document *,const wchar_t *,bool);
static bool check_scripts(Editor *e,const Profile *p,const Document *d) {
    wchar_t file[260],error[160];
    for(unsigned i=0;i<OBJECTS;i++) {
        const Object *o=d->items+i;
        if(!o->mask || !*o->script) continue;
        unsigned line=0;
        if(!resource_path(file,e->scene.root,o->script) ||
           !script_check_scenes(file,p->excluded,e->project.count?e->project.count:1,&line)) {
            swprintf(error,160,L"Check %ls at line %u (script or missing scene)",o->script,line);
            notice(e,error);
            return false;
        }
    }
    return true;
}
bool build_data(Editor *e,const Profile *p,const wchar_t *root,bool *native) {
    Launch launch={.console=p->console,.hot_reload=p->debug && p->hot_reload};
    wcscpy(launch.title,p->title);
    wcscpy(launch.company,p->company);
    wcscpy(launch.version,p->version);
    Project out={0};
    wchar_t path[260];
    Arena a;
    if(p->excluded[e->project.startup] || !project_dirs(root) || !arena_init(&a,sizeof(Document))) return false;
    Document *d=TAKE(&a,Document,1);
    *native=false;
    for(unsigned i=0;i<(e->project.count?e->project.count:1);i++) {
        if(p->excluded[i]) continue;
        const wchar_t *name=e->project.count?e->project.maps[i]:L"Main.s3scene";
        if(i==e->active_map || !e->project.count) memcpy(d,e->doc,sizeof(*d));
        else if(!map_path(path,e->scene.root,name) || !stage_read(path,d)) goto fail;
        if(!check_scripts(e,p,d)) goto fail;
        if(d->generator) *native=true;
        if(!runtime_assets(e,d->generator,root,p->debug)) goto fail;
        if(p->debug?!dependencies(e,d,root,false):!cook_scene(e,d,root)) goto fail;
        for(unsigned j=0;j<OBJECTS;j++) *d->items[j].prefab=0;
        if(!map_path(path,root,name) || !stage_write(path,d)) goto fail;
        if(i==e->project.startup) out.startup=out.count;
        wcscpy(out.maps[out.count++],name);
        launch.scenes[i]=out.count;
    }
    arena_free(&a);
    return file_join(path,root,L"game.s3project") && manifest_write(path,&out) &&
        file_join(path,root,L"Settings\\Launch.s3config") && save_write(path,LAUNCH_VERSION,&launch,sizeof(launch));
fail:
    arena_free(&a);
    return false;
}
