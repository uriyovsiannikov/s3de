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
bool script_cook(const wchar_t *source,const wchar_t *output,unsigned *error) {
    Script s={0};
    return script_refresh(&s,source,error) &&
        write_binary(output,SCRIPT_TYPE,s.count,SCRIPT_VERSION,
            (Block){s.code,s.count*sizeof(Instruction)},(Block){0});
}
static bool valid(Instruction op,unsigned count) {
    if(!op.line || op.op>CONTROL || !isfinite(op.value) ||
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
    bool ok=h->extra==SCRIPT_VERSION && h->count && h->count<=CODE_SIZE &&
            h->bytes==h->count*sizeof(Instruction);
    const Instruction *ops=(const Instruction*)(h+1);
    for(unsigned i=0;ok && i<h->count;i++) ok=valid(ops[i],h->count);
    if(ok) {
        memcpy(s->code,ops,h->bytes);
        s->count=h->count;
        s->revision++;
        s->digest=0;
    }
    close_binary(h);
    return ok;
}
