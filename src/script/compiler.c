#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "bytecode.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
Script *script_create(Arena *a) {
    Script *s=a?TAKE(a,Script,1):NULL;
    if(s) *s=(Script){0};
    return s;
}
static int field(const char *s) {
    static const char *names[]={"r0","r1","r2","r3","r4","r5","r6","r7",
        "x","y","z","vx","vy","vz","emission","cam_x","cam_y","cam_z","yaw","pitch","dt"};
    for(unsigned i=0;i<sizeof(names)/sizeof(*names);i++) if(!strcmp(names[i],s)) return i;
    return IMMEDIATE;
}
static bool operand(Instruction *op,const char *s) {
    op->src=field(s);
    if(op->src!=IMMEDIATE) return true;
    char *end;
    op->value=strtof(s,&end);
    return end!=s && !*end && isfinite(op->value);
}
typedef struct { char name[32]; unsigned pc; } Label;
bool sound_name(const wchar_t *name) {
    if(name[31] || wcspbrk(name,L"\\/:*?\"<>|")) return false;
    const wchar_t *ext=wcsrchr(name,L'.');
    return ext && ext!=name && !_wcsicmp(ext,L".wav");
}
static bool parse(Script *script,Instruction *op,int n,char words[4][32],char *jump) {
    static const char *names[]={"set","add","mul","jump","positive","wait","await","emit","end","key","scene","control","sound"};
    static const int arity[]={3,3,3,2,3,2,2,3,1,3,2,2,2};
    unsigned i=0;
    while(i<=SOUND && strcmp(words[0],names[i])) i++;
    if(i>SOUND || n!=arity[i]) return false;
    op->op=i;
    if(i==SOUND) {
        wchar_t name[32]={0};
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,words[1],-1,name,32) || !sound_name(name)) return false;
        for(unsigned j=0;j<script->clips;j++)
            if(!_wcsicmp(script->sounds[j],name)) { op->target=j; return true; }
        if(script->clips>=32) return false;
        op->target=script->clips++;
        wcscpy(script->sounds[op->target],name);
        return true;
    }
    if(i==CONTROL) {
        const char *modes[]={"script","fly","walk"};
        for(unsigned j=0;j<3;j++) if(!strcmp(words[1],modes[j])) { op->target=j; return true; }
        return false;
    }
    if(i==KEY || i==SCENE) {
        const char *arg=words[n-1];
        if(i==KEY) {
            op->dest=field(words[1]);
            if(op->dest>=8) return false;
            if(*arg>='A' && *arg<='Z' && !arg[1]) { op->target=*arg; return true; }
        }
        char *end;
        long value=strtol(arg,&end,10);
        if(*end || value<1 || value>(i==KEY?255:128)) return false;
        op->target=(unsigned)value;
        return true;
    }
    if(i<=MUL) {
        op->dest=field(words[1]);
        return op->dest<FIELD_DT && operand(op,words[2]);
    }
    if(i==JUMP || i==POSITIVE) {
        strcpy(jump,words[n-1]);
        return i==JUMP || operand(op,words[1]);
    }
    if(i==AWAIT || i==EMIT) {
        char *end;
        long type=strtol(words[1],&end,10);
        if(*end || type<1 || type>65535) return false;
        op->target=(unsigned)type;
        return i==AWAIT || operand(op,words[2]);
    }
    return i==END || operand(op,words[1]);
}
bool script_compile(Script *s,const char *source,unsigned *error) {
    if(error) *error=0;
    if(!s || !source) return false;
    Script tmp={.revision=s->revision+1};
    Label labels[128];
    char refs[CODE_SIZE][32]={0};
    unsigned count=0,line=0;
    while(*source) {
        line++;
        size_t len=strcspn(source,"\n");
        if(len>=256) goto fail;
        char buf[256],words[4][32];
        memcpy(buf,source,len); buf[len]=0;
        source+=len;
        if(*source) source++;
        buf[strcspn(buf,"#")]=0;
        int n=sscanf(buf,"%31s %31s %31s %31s",words[0],words[1],words[2],words[3]);
        if(n<=0) continue;
        if(!strcmp(words[0],"label")) {
            if(n!=2 || count==128) goto fail;
            for(unsigned i=0;i<count;i++) if(!strcmp(labels[i].name,words[1])) goto fail;
            strcpy(labels[count].name,words[1]);
            labels[count++].pc=tmp.count;
            continue;
        }
        if(tmp.count==CODE_SIZE) goto fail;
        Instruction *op=tmp.code+tmp.count;
        op->line=line;
        if(!parse(&tmp,op,n,words,refs[tmp.count])) goto fail;
        tmp.count++;
    }
    if(!tmp.count) goto fail;
    for(unsigned i=0;i<tmp.count;i++) if(*refs[i]) {
        unsigned j=0;
        while(j<count && strcmp(labels[j].name,refs[i])) j++;
        line=tmp.code[i].line;
        if(j==count || labels[j].pc>=tmp.count) goto fail;
        tmp.code[i].target=labels[j].pc;
    }
    *s=tmp;
    return true;
fail:
    if(error) *error=line;
    return false;
}
