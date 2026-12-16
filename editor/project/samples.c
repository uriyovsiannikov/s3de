#include "project.h"
#include "../../demo/runtime/generated.h"

bool samples(Editor *e,const wchar_t *folder) {
    return sample_project(&e->scene,e->doc,e->exe,folder);
}
bool runtime_assets(Editor *e,unsigned kind,const wchar_t *dir,bool debug) {
    if(!kind || kind==ALPINE) return true;
    if(kind!=HARBOR && kind!=MERIDIAN) return false;
    const wchar_t *files[]={L"demo.s3pak",L"pine.s3geo",L"beacon.s3s"};
    wchar_t src[260],dst[260],a[260],b[260];
    if(!file_join(a,e->exe,L"assets") || !file_join(b,dir,L"Assets")) return false;
    for(int i=0;i<(kind==HARBOR?3:1);i++) {
        if(!file_join(src,a,files[i]) || !file_join(dst,b,files[i])) return false;
        if(i==2 && !debug) {
            if(!file_join(dst,b,L"beacon.s3bc") || !script_cook(src,dst,NULL)) return false;
            continue;
        }
        if(!CopyFileW(src,dst,TRUE) && GetLastError()!=ERROR_FILE_EXISTS) return false;
    }
    return true;
}
