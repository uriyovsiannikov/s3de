#include "archive.h"
#include "mount.h"

static const Archive *mounted;
static wchar_t package[260];
static size_t prefix;

bool project_mounted(void) { return mounted!=NULL; }
bool project_mount(const wchar_t *path) {
    if(mounted || !path || wcslen(path)>=260) return false;
    const wchar_t *leaf=wcsrchr(path,L'\\');
    if(!leaf) return false;
    const Archive *a=archive_open(path);
    if(!a || a->header.extra) { archive_close(a); return false; }
    prefix=leaf-path+1;
    wcscpy(package,path);
    mounted=a;
    return true;
}
void project_unmount(void) {
    const Archive *a=mounted;
    mounted=NULL;
    archive_close(a);
}
const void *project_member(const wchar_t *path,size_t *size) {
    if(!mounted || _wcsnicmp(package,path,prefix)) return NULL;
    return archive_find(mounted,path+prefix,size);
}
bool project_borrowed(const void *p) {
    return mounted && (uintptr_t)p-(uintptr_t)mounted<sizeof(Header)+(size_t)mounted->header.bytes;
}
bool project_range(const wchar_t **path,uint64_t *at,unsigned n) {
    size_t size;
    const void *member=project_member(*path,&size);
    if(!member) return true;
    if(*at>size || n>size-*at) return false;
    *at+=(uintptr_t)member-(uintptr_t)mounted;
    *path=package;
    return true;
}
