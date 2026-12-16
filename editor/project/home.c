#include "../ui/ui.h"
#include "project.h"

static void page(Editor *e,int next) {
    e->page=next;
    e->binding=0;
    if(!e->smoke) {
        ShowWindow(e->view,next?SW_HIDE:SW_SHOWNA);
        for(int i=0;i<PANEL_COUNT;i++) if(e->floating[i])
            ShowWindow(e->floating[i],next?SW_HIDE:SW_SHOWNA);
    }
    InvalidateRect(e->window,NULL,FALSE);
}
void home(Editor *e,int cmd,int value) {
    if(cmd==HOME_PAGE || cmd==PREFERENCES || cmd==RESUME) {
        page(e,cmd==RESUME?0:cmd);
        return;
    }
    if(cmd==EXAMPLE_MAP) {
        wchar_t examples[260];
        if(e->running || !confirm_discard(e)) return;
        if(file_join(examples,e->exe,L"Samples\\Examples.s3project") && load_map(e,examples,value))
            page(e,0);
        else notice(e,L"Could not open sample project");
        return;
    }
    if(cmd==THEME) e->prefs.theme=value;
    if(cmd==BIND_KEY) e->binding=value+1;
    if(cmd==DEFAULT_KEYS) reset_keys(e);
    if(cmd==THEME || cmd==DEFAULT_KEYS) preferences_save(e);
    if(cmd!=RECENT && cmd!=CREATE_PROJECT && cmd!=OPEN_PROJECT && cmd!=NEW_PROJECT) return;
    if(e->running || !confirm_discard(e)) return;
    wchar_t file[260]={0};
    bool create=cmd==CREATE_PROJECT || cmd==NEW_PROJECT;
    if(cmd==RECENT) wcscpy(file,e->prefs.recent[value]);
    else if(!choose_file(e,file,create,create?L"S3DE project\0*.s3project\0\0":L"S3DE projects and scenes\0*.s3project;*.s3scene\0\0",L"s3project")) return;
    if(create) {
        Arena a;
        if(!arena_init(&a,sizeof(Document))) return;
        Document *d=TAKE(&a,Document,1);
        d->camera=(Camera){{0,3,-7},0,-.25f};
        d->sun=(Vec3){.5f,.8f,-.2f};
        d->items[0]=object_default(L"Cube",(Vec3){0,1,0});
        wchar_t root[260],map[260];
        Project p={.count=1};
        bool ok=file_root(root,file) && project_dirs(root);
        for(unsigned i=0;ok;i++) {
            if(i) swprintf(p.maps[0],80,L"Main-%u.s3scene",i);
            else wcscpy(p.maps[0],L"Main.s3scene");
            ok=map_path(map,root,p.maps[0]);
            if(ok && GetFileAttributesW(map)==INVALID_FILE_ATTRIBUTES) break;
        }
        ok=ok && stage_write(map,d) && manifest_write(file,&p);
        arena_free(&a);
        if(!ok) { notice(e,L"Could not create project"); return; }
    }
    if(!project_load(e,file)) { notice(e,L"Project unavailable or missing resources"); return; }
    if(create) select_item(e,0,false);
    page(e,0);
}
static void projects(Editor *e,int x,int y) {
    cover(e,x,y);
    int left=x+374;
    label(e,(Area){left,y+22,220,38},L"Projects",TEXT,e->title,0);
    button(e,(Area){left+288,y+26,86,32},L"Open…",OPEN_PROJECT,0,false);
    button(e,(Area){left+383,y+26,129,32},L"+  New project",CREATE_PROJECT,0,true);
    const wchar_t *names[]={L"Beacon Island",L"Alpine Valley",L"Harbor",L"Meridian"};
    for(int i=0;i<4;i++) button(e,(Area){left+i*130,y+84,122,35},names[i],EXAMPLE_MAP,i,false);
    text_at(e,left,y+136,350,L"Recent projects",DIM);
    for(int i=0;i<5;i++) {
        const wchar_t *path=e->prefs.recent[i];
        if(!*path) {
            if(!i) {
                text_at(e,left,y+182,450,L"Open a project or start with the island scene.",TEXT);
                text_at(e,left,y+210,450,L"Saved projects will appear here.",DIM);
            }
            break;
        }
        Area a={left,y+165+57*i,512,52};
        round_box(e,a,inside(a,e->mx,e->my)?HOVER:RAISED,6);
        icon(e,FOLDER_ICON,left+22,a.y+28,ACCENT);
        const wchar_t *base=wcsrchr(path,L'\\');
        label(e,(Area){left+46,a.y+4,456,24},base?base+1:path,TEXT,e->bold,0);
        label(e,(Area){left+46,a.y+26,456,23},path,DIM,e->small,0);
        hit(e,a,RECENT,i);
    }
    button(e,(Area){left,y+458,165,34},L"Editor preferences",PREFERENCES,0,false);
    label(e,(Area){left+176,y+458,336,34},e->status,DIM,e->small,DT_RIGHT);
}
void home_draw(Editor *e) {
    int x=(e->width-920)/2,y=(e->height-520)/2;
    round_box(e,(Area){x-1,y-1,922,522},LINE,13);
    round_box(e,(Area){x,y,920,520},PANEL,12);
    if(e->page==HOME_PAGE) projects(e,x,y);
    else settings_draw(e,x,y);
}
