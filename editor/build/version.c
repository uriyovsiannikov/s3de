#include "build.h"
#include <winver.h>
#include <string.h>

// VERSIONINFO blocks start on a DWORD boundary. Text lengths count UTF-16 units.
typedef struct { WORD words[2048]; unsigned n; } Version;
static unsigned block(Version *v,const wchar_t *key,WORD bytes,WORD type) {
    v->n+=v->n&1;
    unsigned start=v->n;
    v->words[start+1]=bytes;
    v->words[start+2]=type;
    wcscpy(v->words+start+3,key);
    v->n+=4+wcslen(key);
    v->n+=v->n&1;
    return start;
}
static void finish(Version *v,unsigned start) { v->words[start]=(WORD)((v->n-start)*2); }
static void field(Version *v,const wchar_t *name,const wchar_t *value) {
    WORD n=(WORD)(wcslen(value)+1);
    unsigned start=block(v,name,n,1);
    wcscpy(v->words+v->n,value);
    v->n+=n;
    finish(v,start);
}
bool version_resource(HANDLE output,const Profile *p) {
    unsigned a,b,c;
    if(swscanf(p->version,L"%u.%u.%u",&a,&b,&c)!=3) return false;
    Version v={0};
    VS_FIXEDFILEINFO fixed={.dwSignature=0xfeef04bd,.dwStrucVersion=0x10000,
        .dwFileVersionMS=(a<<16)|b,.dwFileVersionLS=c<<16,
        .dwProductVersionMS=(a<<16)|b,.dwProductVersionLS=c<<16,
        .dwFileFlagsMask=VS_FFI_FILEFLAGSMASK,.dwFileFlags=p->debug?VS_FF_DEBUG:0,
        .dwFileOS=VOS_NT_WINDOWS32,.dwFileType=VFT_APP};
    unsigned root=block(&v,L"VS_VERSION_INFO",sizeof(fixed),0);
    memcpy(v.words+v.n,&fixed,sizeof(fixed));
    v.n+=sizeof(fixed)/2;
    unsigned info=block(&v,L"StringFileInfo",0,1);
    unsigned table=block(&v,L"040904B0",0,1);
    field(&v,L"CompanyName",p->company);
    field(&v,L"ProductName",p->title);
    field(&v,L"FileDescription",p->title);
    field(&v,L"ProductVersion",p->version);
    field(&v,L"FileVersion",p->version);
    finish(&v,table);
    finish(&v,info);
    unsigned var=block(&v,L"VarFileInfo",0,1);
    unsigned pair=block(&v,L"Translation",4,0);
    v.words[v.n++]=0x409;
    v.words[v.n++]=1200;
    finish(&v,pair);
    finish(&v,var);
    finish(&v,root);
    return UpdateResourceW(output,RT_VERSION,MAKEINTRESOURCEW(1),0x409,v.words,v.n*2)!=0;
}
