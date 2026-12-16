#include "bytecode.h"
#include "../io/container.h"
#include <string.h>

enum { SCRIPT_TYPE=0x53335342, SCRIPT_VERSION=1 };
bool script_check_scenes(const wchar_t *path,const unsigned *excluded,unsigned count,unsigned *line) {
    Script s={0};
    if(!script_refresh(&s,path,line)) return false;
    for(unsigned i=0;i<s.count;i++) {
        const Instruction *op=s.code+i;
        if(op->op==SCENE && (op->target>count || excluded[op->target-1])) {
            if(line) *line=op->line;
            return false;
        }
    }
    return true;
}
bool script_sounds(const wchar_t *path,bool (*visit)(void *,const wchar_t *),void *context) {
    Script s={0};
    if(!script_refresh(&s,path,NULL)) return false;
    for(unsigned i=0;i<s.clips;i++) if(!visit(context,s.sounds[i])) return false;
    return true;
}
bool script_cook(const wchar_t *source,const wchar_t *output,unsigned *error) {
    Script s={0};
    return script_refresh(&s,source,error) &&
        write_binary(output,SCRIPT_TYPE,s.count,SCRIPT_VERSION,
            (Block){s.code,s.count*sizeof(Instruction)},(Block){s.sounds,s.clips*sizeof(s.sounds[0])});
}
static bool valid(Instruction op,unsigned count) {
    if(!op.line || op.op>SOUND || !isfinite(op.value) ||
       (op.src>FIELD_DT && op.src!=IMMEDIATE)) return false;
    if(op.op<=MUL) return op.dest<FIELD_DT;
    if(op.op==JUMP || op.op==POSITIVE) return op.target<count;
    if(op.op==KEY) return op.dest<8 && op.target && op.target<256;
    if(op.op==CONTROL) return op.target<3;
    if(op.op==SCENE) return op.target && op.target<=128;
    if(op.op==EMIT || op.op==AWAIT) return op.target && op.target<=65535;
    return true;
}
bool script_load(Script *s,const wchar_t *path) {
    if(!s) return false;
    const Header *h=map_binary(path,SCRIPT_TYPE);
    if(!h) return false;
    size_t bytes=(size_t)h->count*sizeof(Instruction);
    bool ok=h->extra==SCRIPT_VERSION && h->count && h->count<=CODE_SIZE &&
            h->bytes>=bytes && h->bytes-bytes<=sizeof(s->sounds) &&
            (h->bytes-bytes)%sizeof(s->sounds[0])==0;
    const Instruction *ops=(const Instruction*)(h+1);
    unsigned clips=ok?(h->bytes-bytes)/sizeof(s->sounds[0]):0;
    for(unsigned i=0;ok && i<h->count;i++)
        ok=valid(ops[i],h->count) && (ops[i].op!=SOUND || ops[i].target<clips);
    if(ok) {
        const wchar_t *names=(const wchar_t *)(ops+h->count);
        for(unsigned i=0;i<clips;i++) if(!sound_name(names+32*i)) ok=false;
    }
    if(ok) {
        memcpy(s->code,ops,bytes);
        memcpy(s->sounds,ops+h->count,h->bytes-bytes);
        s->clips=clips;
        s->count=h->count;
        s->revision++;
        s->digest=0;
    }
    close_binary(h);
    return ok;
}
