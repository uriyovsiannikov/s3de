#include "project.h"
#include <string.h>

bool add_map(Editor *e,const wchar_t *leaf,bool duplicate) {
    Project next=e->project;
    wchar_t file[260];
    if(!next.count || next.count>=MAPS || wcslen(leaf)>=80 ||
       !map_path(file,e->scene.root,leaf) || GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES) return false;
    for(unsigned i=0;i<next.count;i++) if(!_wcsicmp(next.maps[i],leaf)) return false;
    if(e->dirty && !project_save(e,e->file)) return false;
    Arena a;
    if(!arena_init(&a,sizeof(Document))) return false;
    Document *d=TAKE(&a,Document,1);
    d->camera=(Camera){{0,3,-7},0,-.25f};
    d->sun=(Vec3){.5f,.8f,-.2f};
    d->items[0]=object_default(L"Cube",(Vec3){0,1,0});
    wcscpy(next.maps[next.count++],leaf);
    bool ok=stage_write(file,duplicate?e->doc:d) && manifest_write(e->file,&next);
    arena_free(&a);
    if(!ok) return false;
    e->project=next;
    return load_map(e,e->file,next.count-1);
}
bool make_startup(Editor *e) {
    Project p=e->project;
    p.startup=e->active_map;
    if(!manifest_write(e->file,&p)) return false;
    e->project=p;
    return true;
}
void maps_menu(Editor *e,int x,int y) {
    if(e->running) return;
    if(!e->project.count) {
        project_command(e,SAVE_AS);
        if(!e->project.count) return;
    }
    HMENU m=CreatePopupMenu();
    AppendMenuW(m,MF_STRING,1,L"New scene...");
    AppendMenuW(m,MF_STRING,2,L"Duplicate scene...");
    AppendMenuW(m,MF_STRING,3,L"Set current as startup");
    AppendMenuW(m,MF_SEPARATOR,0,NULL);
    for(unsigned i=0;i<e->project.count;i++) {
        wchar_t label[128];
        swprintf(label,128,L"%ls%ls",e->project.maps[i],i==e->project.startup?L"    [startup]":L"");
        AppendMenuW(m,MF_STRING|(e->active_map==i?MF_CHECKED:0),10+i,label);
    }
    POINT pt={MulDiv(x,e->dpi,96),MulDiv(y,e->dpi,96)};
    ClientToScreen(e->window,&pt);
    int id=TrackPopupMenu(m,TPM_RETURNCMD,pt.x,pt.y,0,e->window,NULL);
    DestroyMenu(m);
    if(!id) return;
    if(id==3) { notice(e,make_startup(e)?L"Startup scene changed":L"Could not update project"); return; }
    if(id>=10) {
        if((unsigned)(id-10)!=e->active_map && confirm_discard(e) && !load_map(e,e->file,id-10))
            notice(e,L"Could not open scene");
        return;
    }
    wchar_t file[260],root[260],expected[260];
    if(!map_path(file,e->scene.root,L"New Scene.s3scene") ||
       !choose_file(e,file,true,L"S3DE scene\0*.s3scene\0\0",L"s3scene")) return;
    const wchar_t *leaf=wcsrchr(file,L'\\');
    if(!leaf || !file_root(root,file) || !file_join(expected,e->scene.root,L"Scenes") ||
       _wcsicmp(root,expected) || !add_map(e,leaf+1,id==2))
        notice(e,L"Choose a new file in this project's Scenes directory");
}
