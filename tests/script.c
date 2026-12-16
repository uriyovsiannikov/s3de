#include "effects.h"
static void replace_source(const char *text) {
    FILE *f=fopen("out/test.s3s","wb");
    assert(f && fputs(text,f)>=0 && !fclose(f));
}
void test_script(World *w) {
    world_reset(w);
    Arena a;
    assert(arena_init(&a,65536));
    Script *s=script_create(&a);
    unsigned error;
    const wchar_t *path=L"out/test.s3s";
    replace_source("# movement\nset r2 4\nmul r2 dt\nadd x r2\nwait .5\nawait 7\nemit 9 r0\nend");
    assert(script_refresh(s,path,&error));
    Entity e=spawn(w,(Vec3){0});
    Events events={0};
    Fiber *f=script_start(&a,s,w,e,&events);
    script_break(f,3);
    assert(script_tick(f,.25f,20)==VM_PAUSED && script_inspect(f).line==3);
    assert(script_resume(f,true)==VM_RUNNING && script_tick(f,.25f,20)==VM_PAUSED);
    assert(script_inspect(f).registers[2]==1 && script_resume(f,false)==VM_RUNNING);
    assert(script_tick(f,.25f,20)==VM_WAITING && w->local[e.id].position.x==1);
    assert(script_refresh(s,path,&error));
    assert(script_tick(f,.25f,20)==VM_WAITING && !script_event(f,(GameEvent){7,0,0}));
    assert(script_tick(f,.25f,20)==VM_WAITING);
    replace_source("jump missing");
    assert(!script_refresh(s,path,&error) && error==1);
    assert(script_event(f,(GameEvent){7,0,42}) && script_tick(f,0,20)==VM_DONE);
    GameEvent ev;
    assert(event_receive(&events,&ev) && ev.type==9 && ev.value==42);
    replace_source("label again\nadd y r2\njump again");
    script_break(f,0);
    assert(script_refresh(s,path,&error) && script_tick(f,0,10)==VM_RUNNING);
    assert(w->local[e.id].position.y==5);
    assert(!script_compile(s,"sound ../test.wav",&error));
    ScriptHost host={0};
    host.keys['W']=true;
    script_host(f,&host);
    assert(!script_compile(s,"key x W",&error) && !script_compile(s,"scene 0",&error));
    assert(script_compile(s,"key r0 W\nset cam_z r0\nadd yaw .5\nscene 2",&error));
    assert(script_tick(f,0,10)==VM_DONE && host.next_scene==2);
    assert(host.camera.position.z==1 && host.camera.yaw==.5f);
    replace_source("control fly\nset x 15\nscene 3");
    unsigned excluded[]={0,0,1};
    assert(!script_check_scenes(path,excluded,3,&error) && error==3);
    excluded[2]=0;
    assert(script_check_scenes(path,excluded,3,&error));
    assert(script_cook(path,L"out/test.s3bc",&error));
    assert(script_load(s,L"out/test.s3bc"));
    host.next_scene=0;
    assert(script_tick(f,0,10)==VM_DONE && host.controller==1 && host.next_scene==3 && w->local[e.id].position.x==15);
    despawn(w,e);
    assert(script_tick(f,0,10)==VM_ERROR);
    arena_free(&a);
    puts("Script bytecode, reload rollback, breakpoint and coroutine OK");
}
