#include "bytecode.h"
#include <string.h>

struct Fiber {
    Script *script;
    ScriptHost *host;
    World *world;
    Entity entity;
    Events *out;
    unsigned revision,pc,breakpoint,event;
    float delay,reg[8];
    ScriptStatus status;
    bool skip,step;
};
Fiber *script_start(Arena *a,Script *s,World *w,Entity entity,Events *output) {
    if(!a || !s || !s->count || !w || !alive(w,entity)) return NULL;
    Fiber *f=TAKE(a,Fiber,1);
    if(f) *f=(Fiber){.script=s,.world=w,.entity=entity,.out=output,.revision=s->revision};
    return f;
}
void script_host(Fiber *f,ScriptHost *host) { if(f) f->host=host; }
static float *slot(Fiber *f,unsigned index) {
    unsigned id=f->entity.id;
    Vec3 *p=&f->world->local[id].position,*v=&f->world->body[id].velocity;
    switch(index) {
        case FIELD_X: return &p->x;
        case FIELD_Y: return &p->y;
        case FIELD_Z: return &p->z;
        case FIELD_VX: return &v->x;
        case FIELD_VY: return &v->y;
        case FIELD_VZ: return &v->z;
        case FIELD_EMISSION: return &f->world->material[id].emission;
        case FIELD_CAM_X: return &f->host->camera.position.x;
        case FIELD_CAM_Y: return &f->host->camera.position.y;
        case FIELD_CAM_Z: return &f->host->camera.position.z;
        case FIELD_YAW: return &f->host->camera.yaw;
        case FIELD_PITCH: return &f->host->camera.pitch;
        default: return f->reg+index;
    }
}
static ScriptStatus execute(Fiber *f,Instruction op,float dt) {
    if(op.op==SOUND) {
        return f->host && f->host->sound && f->host->sound(f->host->context,
            f->script->sounds[op.target])?VM_RUNNING:VM_ERROR;
    }
    if(op.op==CONTROL) {
        if(!f->host) return VM_ERROR;
        f->host->controller=op.target;
        return VM_RUNNING;
    }
    if(op.op==SCENE || op.op==KEY) {
        if(!f->host) return VM_ERROR;
        if(op.op==KEY) { f->reg[op.dest]=f->host->keys[op.target]; return VM_RUNNING; }
        if(!f->host->next_scene) f->host->next_scene=op.target;
        return VM_DONE;
    }
    if(!f->host && (op.dest>=FIELD_CAM_X || (op.src>=FIELD_CAM_X && op.src<FIELD_DT))) return VM_ERROR;
    float x=op.src==FIELD_DT?dt:op.src==IMMEDIATE?op.value:*slot(f,op.src);
    if(!isfinite(x)) return VM_ERROR;
    if(op.op<=MUL) {
        float *dest=slot(f,op.dest);
        float y=op.op==SET?x:op.op==ADD?*dest+x:*dest*x;
        if(!isfinite(y)) return VM_ERROR;
        *dest=y;
    } else if(op.op==JUMP || op.op==POSITIVE) {
        if(op.op==JUMP || x>0) f->pc=op.target;
    } else if(op.op==WAIT) {
        f->delay=fmaxf(x,0);
        return VM_WAITING;
    } else if(op.op==AWAIT) {
        f->event=op.target;
        return VM_WAITING;
    } else if(op.op==EMIT) {
        if(!f->out || fabsf(x)>2147483520.f ||
           !event_send(f->out,(GameEvent){op.target,f->entity.id,(intptr_t)x})) return VM_ERROR;
    } else return VM_DONE;
    return VM_RUNNING;
}
ScriptStatus script_tick(Fiber *f,float dt,unsigned budget) {
    if(!f || !(dt>=0 && isfinite(dt)) || !alive(f->world,f->entity)) return VM_ERROR;
    Script *s=f->script;
    if(f->revision!=s->revision) {
        f->revision=s->revision;
        f->pc=f->event=0;
        f->status=VM_RUNNING;
        f->delay=0;
        f->skip=f->step=false;
    }
    if(f->status==VM_WAITING) {
        if(f->event || (f->delay-=dt)>0) return VM_WAITING;
        f->status=VM_RUNNING;
    }
    while(budget-- && f->status==VM_RUNNING) {
        if(f->pc>=s->count) return f->status=VM_DONE;
        Instruction op=s->code[f->pc];
        if(!f->skip && op.line==f->breakpoint) return f->status=VM_PAUSED;
        f->skip=false;
        f->pc++;
        f->status=execute(f,op,dt);
        if(f->status==VM_ERROR) f->pc--;
        if(f->step && f->status==VM_RUNNING) f->status=VM_PAUSED;
        f->step=false;
    }
    return f->status;
}
bool script_event(Fiber *f,GameEvent e) {
    if(!f || !f->event || f->event!=e.type || f->revision!=f->script->revision) return false;
    f->event=0;
    f->reg[0]=(float)e.value;
    f->reg[1]=(float)e.key;
    f->status=VM_RUNNING;
    return true;
}
void script_break(Fiber *f,unsigned line) { if(f) f->breakpoint=line; }
ScriptDebug script_inspect(const Fiber *f) {
    ScriptDebug d={.status=VM_ERROR};
    if(f) {
        d.status=f->status;
        if(f->pc<f->script->count) d.line=f->script->code[f->pc].line;
        memcpy(d.registers,f->reg,sizeof(f->reg));
    }
    return d;
}
ScriptStatus script_resume(Fiber *f,bool step) {
    if(!f || f->status!=VM_PAUSED) return VM_ERROR;
    f->step=step; f->skip=true;
    return f->status=VM_RUNNING;
}
