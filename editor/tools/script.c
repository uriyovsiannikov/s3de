#include "../assets/assets.h"
#include "../ui/ui.h"
#include <string.h>
static const char *names[]={"set","add","mul","wait","emit","await"};
static const char *fields[]={"x","y","z","vx","vy","vz","emission","r0","cam_x","cam_y","cam_z","yaw","pitch"};
static const wchar_t *verbs[]={L"Set",L"Add",L"Multiply",L"Wait",L"Emit",L"Await",L"Camera",L"Load scene"};
static const char *modes[]={"script","fly","walk"};
void script_open(Editor *e,const wchar_t *file) {
    wchar_t path[260];
    if(!resource_path(path,e->scene.root,file)) return;
    FILE *f=_wfopen(path,L"rb");
    if(!f) return;
    char line[256];
    bool visual=fgets(line,sizeof(line),f) && !strcmp(line,"# S3DE sequence 1\n");
    unsigned n=0;
    NodeEdit nodes[STEPS];
    while(visual && fgets(line,sizeof(line),f)) {
        if(strncmp(line,"# node ",7)) continue;
        NodeEdit node;
        if(n==STEPS || sscanf(line+7,"%u%u%f",&node.opcode,&node.field,&node.value)!=3 ||
           node.opcode>=8 || node.field>=13 || !isfinite(node.value)) { visual=false; break; }
        nodes[n++]=node;
    }
    fclose(f);
    if(!visual) {
        notice(e,L"Text script. Use New sequence to create a visual script.");
        return;
    }
    memcpy(e->nodes,nodes,n*sizeof(*nodes));
    e->node_count=n;
    wcscpy(e->script,file);
    set_tab(e,SCRIPT);
}
static void emit(FILE *f,NodeEdit node) {
    unsigned op=node.opcode;
    fprintf(f,"# node %u %u %.9g\n",op,node.field,node.value);
    if(op<3) fprintf(f,"%s %s %.9g\n",names[op],fields[node.field],node.value);
    else if(op==3) fprintf(f,"wait %.9g\n",node.value);
    else if(op==4) fprintf(f,"emit %u %.9g\n",node.field+1,node.value);
    else if(op==5) fprintf(f,"await %u\n",node.field+1);
    else if(op==6) fprintf(f,"control %s\n",modes[node.field%3]);
    else fprintf(f,"scene %.0f\n",node.value);
}
void script_save(Editor *e) {
    if(!e->node_count || e->running) return;
    for(unsigned i=0;i<e->node_count;i++) if(e->nodes[i].opcode==7) {
        float scene=e->nodes[i].value;
        if(!isfinite(scene) || scene<1 || scene>e->project.count || scene!=floorf(scene)) {
            notice(e,L"Enter a scene number from the Maps list");
            return;
        }
    }
    wchar_t path[260],tmp[260],name[80];
    if(*e->script) wcscpy(name,e->script);
    else {
        for(int i=1;;i++) {
            swprintf(name,80,L"Sequence-%02d.s3s",i);
            if(!resource_path(path,e->scene.root,name)) return;
            if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES) break;
        }
    }
    if(!resource_path(path,e->scene.root,name) || wcslen(path)>248) return;
    swprintf(tmp,260,L"%ls.tmp",path);
    FILE *f=_wfopen(tmp,L"wbx");
    if(!f) { notice(e,L"Cannot create script temporary file"); return; }
    fputs("# S3DE sequence 1\nlabel cycle\n",f);
    for(unsigned i=0;i<e->node_count;i++) emit(f,e->nodes[i]);
    fputs("wait 0\njump cycle\n",f);
    bool ok=!ferror(f);
    if(fclose(f) || !ok || !MoveFileExW(tmp,path,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp); notice(e,L"Script save failed"); return;
    }
    wcscpy(e->script,name);
    if(current(e)) { wcscpy(current(e)->script,name); checkpoint(e); }
    refresh_files(e);
    notice(e,L"Visual sequence saved");
}
void script_panel(Editor *e,Area a) {
    int x=a.x+11,y=a.y+8;
    button(e,(Area){x,y,68,26},L"New",NEW_SCRIPT,0,false);
    button(e,(Area){x+74,y,84,26},L"+ Node",ADD_STEP,0,false);
    button(e,(Area){x+164,y,122,26},L"Save + attach",SAVE_SCRIPT,0,true);
    text_at(e,x+300,y,a.w-315,*e->script?e->script:L"Loop   /   Click a node to change its operation",DIM);
    if(!e->node_count) { text_at(e,x,y+44,a.w-24,L"Create a sequence or open a visual script from Assets.",DIM); return; }
    int cols=max(1,(a.w-12)/151);
    for(unsigned i=0;i<e->node_count;i++) {
        int left=x+i%cols*151,top=y+36+((int)i/cols-e->scroll[SCRIPT])*91;
        if(top<y+36 || top+85>a.y+a.h) continue;
        NodeEdit n=e->nodes[i];
        round_box(e,(Area){left,top,135,81},RAISED,5);
        button(e,(Area){left+4,top+3,101,23},verbs[n.opcode],EDIT_STEP,i,true);
        button(e,(Area){left+106,top+3,24,23},L"×",DROP_STEP,i,false);
        wchar_t key[30];
        if(n.opcode==6) swprintf(key,30,L"%hs",modes[n.field%3]);
        else if(n.opcode==7) wcscpy(key,L"Scene number");
        else if(n.opcode>=4) swprintf(key,30,L"Event %u",n.field+1);
        else swprintf(key,30,L"%hs",n.opcode==3?"seconds":fields[n.field]);
        button(e,(Area){left+5,top+27,123,23},key,EDIT_STEP,100+i,false);
        if(n.opcode!=5 && n.opcode!=6) numeric_field(e,(Area){left+7,top+52,120,23},50+i,n.value,ACCENT);
        if(i+1<e->node_count) icon(e,RIGHT_ICON,left+143,top+41,DIM);
    }
}
