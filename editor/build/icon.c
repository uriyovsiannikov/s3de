#include "build.h"
#include <string.h>

bool version_resource(HANDLE,const Profile *);
static bool icons(HANDLE output,FILE *f) {
    WORD group[3+7*256];
    if(fread(group,6,1,f)!=1 || group[0] || group[1]!=1 || !group[2] || group[2]>256) return false;
    for(unsigned i=0;i<group[2];i++) {
        WORD *entry=group+3+i*7;
        DWORD bytes,offset;
        if(fseek(f,6+i*16,SEEK_SET) || fread(entry,12,1,f)!=1 || fread(&offset,4,1,f)!=1) return false;
        entry[6]=(WORD)(i+1);
        memcpy(&bytes,entry+4,4);
        Arena a;
        if(!bytes || bytes>16*1024*1024 || offset>INT_MAX || fseek(f,offset,SEEK_SET) ||
           !arena_init(&a,bytes)) return false;
        bool ok=fread(a.data,bytes,1,f)==1 &&
            UpdateResourceW(output,RT_ICON,MAKEINTRESOURCEW(i+1),0,a.data,bytes);
        arena_free(&a);
        if(!ok) return false;
    }
    return UpdateResourceW(output,RT_GROUP_ICON,MAKEINTRESOURCEW(1),0,group,6+14*group[2])!=0;
}
bool brand_game(const wchar_t *exe,const Profile *p) {
    HANDLE output=BeginUpdateResourceW(exe,FALSE);
    if(!output) return false;
    bool ok=version_resource(output,p);
    if(ok && *p->icon) {
        FILE *f=_wfopen(p->icon,L"rb");
        ok=f && icons(output,f);
        if(f) fclose(f);
    }
    return EndUpdateResourceW(output,!ok) && ok;
}
