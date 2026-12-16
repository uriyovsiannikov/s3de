#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "s3de/project.h"
#include "s3de/archive.h"
#include <wchar.h>

const wchar_t *resource_dir(const wchar_t *name) {
    const wchar_t *ext=wcsrchr(name,L'.');
    if(!ext) return L"";
#define IS(s) (!_wcsicmp(ext,L##s))
    if(IS(".wav")) return L"Assets\\Audio";
    if(IS(".s3s") || IS(".s3bc")) return L"Scripts";
    if(IS(".s3mat") || IS(".s3surface")) return L"Assets\\Materials";
    if(IS(".s3prefab")) return L"Assets\\Prefabs";
    if(IS(".obj") || IS(".gltf") || IS(".glb") || IS(".s3mesh")) return L"Assets\\Models";
    if(IS(".jpg") || IS(".jpeg") || IS(".bmp") || IS(".png") || IS(".s3tex")) return L"Assets\\Textures";
    if(IS(".s3scene")) return L"Scenes";
    return L"";
}
bool resource_target(wchar_t *out,const wchar_t *root,const wchar_t *name) {
    wchar_t folder[260];
    const wchar_t *dir=resource_dir(name);
    if(!*dir || !file_join(folder,root,dir) || (!project_mounted() && GetFileAttributesW(folder)==INVALID_FILE_ATTRIBUTES))
        return file_join(out,root,name);
    return file_join(out,folder,name);
}
bool resource_path(wchar_t *out,const wchar_t *root,const wchar_t *name) {
    wchar_t old[260];
    if(!resource_target(out,root,name)) return false;
    if(!project_mounted() && GetFileAttributesW(out)==INVALID_FILE_ATTRIBUTES && file_join(old,root,name) &&
       GetFileAttributesW(old)!=INVALID_FILE_ATTRIBUTES) wcscpy(out,old);
    return true;
}
