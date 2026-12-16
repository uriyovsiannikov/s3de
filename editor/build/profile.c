#include "build.h"

enum { PROFILE_VERSION=0x53334202 };
bool profile_valid(const Profile *p) {
    if(p->packed && (!p->compile_scripts || !p->compile_shaders)) return false;
    if(p->hot_reload && p->compile_scripts) return false;
    if(!*p->title || p->title[47] || p->company[47] || p->icon[259] || p->version[23] ||
       wcspbrk(p->title,L"\\/:*?\"<>|") || wcschr(L". ",p->title[wcslen(p->title)-1])) return false;
    for(const wchar_t *c=p->title;*c;c++) if(*c<32) return false;
    unsigned a,b,c;
    wchar_t extra;
    return swscanf(p->version,L"%u.%u.%u%lc",&a,&b,&c,&extra)==3 && a<=65535 && b<=65535 && c<=65535;
}
static bool location(const wchar_t *root,const wchar_t *project,wchar_t *file) {
    wchar_t folder[260],name[120];
    if(!*project || !file_join(folder,root,L"Settings")) return false;
    const wchar_t *leaf=wcsrchr(project,L'\\');
    if(!leaf || wcslen(leaf)>100) return false;
    swprintf(name,120,L"%ls.build",leaf+1);
    return file_join(file,folder,name);
}
bool profile_read(Editor *e,Profile *p) {
    *p=(Profile){.title=L"Game",.version=L"1.0.0",.packed=1,.compile_scripts=1,.compile_shaders=1,.prune=1};
    wchar_t file[260];
    if(!*e->file) return true;
    if(!location(e->scene.root,e->file,file)) return false;
    if(GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) return true;
    if(!save_read(file,PROFILE_VERSION,p,sizeof(*p))) {
        if(!save_read(file,0x53334201,p,offsetof(Profile,packed))) return false;
        p->packed=p->compile_scripts=p->compile_shaders=!p->debug;
        p->hot_reload&=p->debug;
    }
    return profile_valid(p);
}
bool profile_save(Editor *e,const Profile *p) {
    wchar_t file[260];
    return profile_valid(p) && location(e->scene.root,e->file,file) && save_write(file,PROFILE_VERSION,p,sizeof(*p));
}

bool profile_copy(Editor *e,const wchar_t *root,const wchar_t *project) {
    wchar_t file[260],out[260];
    if(!*e->file || !_wcsicmp(e->file,project)) return true;
    if(!location(e->scene.root,e->file,file) || GetFileAttributesW(file)==INVALID_FILE_ATTRIBUTES) return true;
    return location(root,project,out) && (CopyFileW(file,out,TRUE) || GetLastError()==ERROR_FILE_EXISTS);
}
