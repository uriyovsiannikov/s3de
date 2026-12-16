#include "s3de/runtime.h"

void generated_close(Stage *s) {
    if(s->generated) s->driver->close(s);
    s->generated=NULL;
    s->base=NULL;
    s->first=s->end=0;
}
void generated_key(Stage *s,unsigned key) {
    if(s->generated && s->driver->key) s->driver->key(s,key);
}
void generated_look(Stage *s,int dx,int dy) {
    if(s->generated && s->driver->look) s->driver->look(s,dx,dy);
}
bool scene_render(Stage *s,const Document *d,Simulation *sim,Camera camera,float dt,bool controlled,bool game) {
    if(s->generated) return s->driver->frame(s,sim,camera,dt,controlled,game);
    Environment env=environment(d,sim?sim->tick*PHYSICS_DT:0);
    return renderer_environment(s->gpu,&env) && render_camera(s->gpu,s->world,s->jobs,camera);
}
