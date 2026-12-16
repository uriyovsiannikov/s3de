#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "generated.h"
void starter(Document *);

bool sample_project(Stage *stage,Document *d,const wchar_t *base,const wchar_t *folder) {
    starter(d);
    wchar_t root[260],file[260],path[260];
    Project p={.count=4,.maps={L"Beacon Island.s3scene",L"Alpine Valley.s3scene",
        L"Harbor.s3scene",L"Meridian.s3scene"}};
    if(!file_join(root,base,folder) || !file_join(file,root,L"Examples.s3project")) return false;
    if(GetFileAttributesW(file)!=INVALID_FILE_ATTRIBUTES) return true;
    if(!CreateDirectoryW(root,NULL) && GetLastError()!=ERROR_ALREADY_EXISTS) return false;
    if(!project_dirs(root)) return false;
    for(unsigned i=0;i<p.count;i++) {
        if(!map_path(path,root,p.maps[i])) return false;
        if(GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES) continue;
        if(i && !generated_capture(stage,i,d)) return false;
        if(!stage_write(path,d)) return false;
    }
    return manifest_write(file,&p);
}
