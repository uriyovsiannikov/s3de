#pragma once
#include "scene.h"
#include <windows.h>
#include <wchar.h>

static inline bool snapshot(World *w,Camera *camera,bool save) {
    wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!length || length>=MAX_PATH) return false;
    wchar_t *leaf=wcsrchr(path,L'\\');
    const wchar_t name[]=L"quick.s3scene";
    if(!leaf || (size_t)(leaf+1-path)+sizeof(name)/sizeof(*name)>MAX_PATH) return false;
    wcscpy(leaf+1,name);
    if(save) return scene_save(path,w,*camera);
    return scene_load(path,w,camera,NULL);
}
