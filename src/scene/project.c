#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/project.h"
#include "s3de/saves.h"
#include <wchar.h>

enum { MANIFEST=0x53335004 };
bool project_dirs(const wchar_t *root) {
    const wchar_t *dirs[]={L"Scenes",L"Assets",L"Assets\\Audio",L"Assets\\Models",L"Assets\\Textures",
        L"Assets\\Materials",L"Assets\\Prefabs",L"Scripts",L"Settings",L"Builds"};
    for(unsigned i=0;i<sizeof(dirs)/sizeof(*dirs);i++) {
        wchar_t path[260];
        if(!file_join(path,root,dirs[i]) || (!CreateDirectoryW(path,NULL) &&
            (GetLastError()!=ERROR_ALREADY_EXISTS || !(GetFileAttributesW(path)&FILE_ATTRIBUTE_DIRECTORY)))) return false;
    }
    return true;
}
bool map_path(wchar_t *out,const wchar_t *root,const wchar_t *name) {
    wchar_t scenes[260];
    const wchar_t *ext=wcsrchr(name,L'.');
    return ext && ext!=name && !_wcsicmp(ext,L".s3scene") && !wcspbrk(name,L"\\/:*?\"<>|") &&
        file_join(scenes,root,L"Scenes") && file_join(out,scenes,name);
}
static bool valid(const Project *p) {
    if(p->count>MAPS || p->startup>=p->count) return false;
    wchar_t path[260];
    for(unsigned i=0;i<p->count;i++) {
        if(p->maps[i][79] || !map_path(path,L".",p->maps[i])) return false;
        for(unsigned j=0;j<i;j++) if(!_wcsicmp(p->maps[i],p->maps[j])) return false;
    }
    return true;
}
bool manifest_read(const wchar_t *path,Project *p) {
    return save_read(path,MANIFEST,p,sizeof(*p)) && valid(p);
}
bool manifest_write(const wchar_t *path,const Project *p) {
    return valid(p) && save_write(path,MANIFEST,p,sizeof(*p));
}
bool open_document(const wchar_t *path,Project *p,unsigned *active,Document *d) {
    wchar_t root[260],file[260];
    if(!manifest_read(path,p)) {
        *p=(Project){0};
        *active=0;
        return stage_read(path,d);
    }
    if(*active>=p->count) *active=p->startup;
    return file_root(root,path) && map_path(file,root,p->maps[*active]) && stage_read(file,d);
}
