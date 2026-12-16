#include "assets.h"
#include "../ui/ui.h"
bool preview_asset(Editor *e,int index) {
    if(index<0 || index>=e->file_count || e->running) return false;
    e->asset=index;
    e->previewing=false;
    AssetFile *f=e->files+index;
    if(f->kind==SCRIPT_FILE) { notice(e,L"Double-click to attach, or open the sequence with Edit script"); return true; }
    if(f->kind!=MODEL_FILE && f->kind!=IMAGE_FILE) return true;
    if(!e->preview) e->preview=world_create_limit(&e->memory,8);
    if(!e->preview) return false;
    unsigned slot=stage_mesh(&e->scene,f->name,f->kind==IMAGE_FILE);
    if(slot==UINT32_MAX) { notice(e,L"Could not decode preview"); return false; }
    world_reset(e->preview);
    unsigned i=spawn(e->preview,(Vec3){0,1.35f,0}).id;
    e->preview->mask[i]|=BOX;
    if(f->kind==MODEL_FILE) e->preview->mesh[i]=slot;
    else e->preview->material[i].texture=slot;
    e->previewing=true;
    notice(e,L"Preview   /   Double-click to apply, Esc to return");
    return true;
}
void asset_panel(Editor *e,Area a) {
    button(e,(Area){a.x+10,a.y+7,80,26},L"+ Import",IMPORT_ASSET,0,false);
    button(e,(Area){a.x+96,a.y+7,75,26},L"Refresh",REFRESH,0,false);
    if(a.w>320) button(e,(Area){a.x+178,a.y+7,113,26},L"Open folder",PROJECT_FOLDER,0,false);
    if(a.w>440 && e->asset>=0 && e->files[e->asset].kind==SCRIPT_FILE)
        button(e,(Area){a.x+300,a.y+7,111,26},L"Edit script",OPEN_FILE,e->asset,false);
    if(a.w>530) label(e,(Area){a.x+420,a.y+7,a.w-432,26},e->scene.root,DIM,e->small,DT_RIGHT);
    int cols=max(1,(a.w-12)/119);
    static const wchar_t *types[]={L"",L"Mesh",L"Texture",L"Material",L"Script",L"Project / Scene",L"Prefab",L"WAV"};
    static const unsigned inks[]={0,ACCENT,GREEN,AMBER,0xc19aff,BLUE,0x68dcd8,0x68dcd8};
    for(int i=0;i<e->file_count;i++) {
        int x=a.x+10+i%cols*119,y=a.y+43+(i/cols-e->scroll[PROJECT])*100;
        if(y<a.y+43 || y+85>a.y+a.h) continue;
        AssetFile *f=e->files+i;
        Area item={x,y,111,88};
        round_box(e,item,e->asset==i?ACTIVE:inside(item,e->mx,e->my)?HOVER:RAISED,5);
        int k=f->kind;
        if(k!=IMAGE_FILE || !thumbnail(e,f,x+39,y+5))
            icon(e,k==MODEL_FILE || k==PREFAB_FILE?LOGO_ICON:k==IMAGE_FILE?LAND_ICON:k==MATERIAL_FILE?BULB:PAGE_ICON,x+55,y+20,inks[k]);
        label(e,(Area){x+5,y+36,101,24},f->name,TEXT,e->font,DT_CENTER);
        label(e,(Area){x+2,y+60,107,20},types[k],inks[k],e->small,DT_CENTER);
        hit(e,item,ASSET,i);
    }
    if(!e->file_count) text_at(e,a.x+14,a.y+55,a.w-22,L"Drop assets here",DIM);
}
