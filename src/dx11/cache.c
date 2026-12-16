#include "cache.h"
#include "s3de/archive.h"
#include "s3de/saves.h"
#include "../io/container.h"
#include <wchar.h>

unsigned shader_digest(WCHAR path[MAX_PATH]) {
    DWORD n=GetModuleFileNameW(NULL,path,MAX_PATH);
    if(!n || n>=MAX_PATH) return 0;
    WCHAR *leaf=wcsrchr(path,L'\\');
    if(!leaf || ++leaf-path>MAX_PATH-48) return 0;
    wcscpy(leaf,L"Shaders.s3index");
    if(project_mounted() || GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES) {
        unsigned digest;
        if(!save_read(path,1,&digest,sizeof(digest))) return 0;
        wcscpy(leaf,L"forward.hlsl");
        return digest;
    }
    wcscpy(leaf,L"*.hlsl*");
    WIN32_FIND_DATAW data;
    HANDLE files=FindFirstFileW(path,&data);
    if(files==INVALID_HANDLE_VALUE) return 0;
    unsigned hash=2166136261u;
    do {
        if(data.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
        if(wcslen(data.cFileName)+(leaf-path)>=MAX_PATH) continue;
        wcscpy(leaf,data.cFileName);
        FILE *f=_wfopen(path,L"rb");
        if(!f) { hash=0; break; }
        hash=hash_block(hash,(Block){leaf,wcslen(leaf)*2});
        char chunk[4096];
        size_t bytes;
        while((bytes=fread(chunk,1,sizeof(chunk),f))) hash=hash_block(hash,(Block){chunk,bytes});
        if(ferror(f)) hash=0;
        fclose(f);
    } while(hash && FindNextFileW(files,&data));
    FindClose(files);
    wcscpy(leaf,L"forward.hlsl");
    return hash;
}
bool bytecode(const WCHAR *path,const char *entry,const char *profile,unsigned hash,ID3DBlob **out,const void **mapped) {
    WCHAR cache[MAX_PATH];
    wcscpy(cache,path);
    WCHAR *name=wcsrchr(cache,L'\\')+1;
    swprintf(name,48,L"%hs.s3c",entry);
    const Header *h=map_binary(cache,5);
    unsigned key=hash_block(hash,(Block){profile,strlen(profile)});
    key=hash_block(key,(Block){entry,strlen(entry)});
    if(h && h->count==key && h->bytes) {
        *mapped=h;
        return true;
    }
    close_binary(h);
    if(project_mounted()) return false;
    const D3D_SHADER_MACRO macros[]={{"COMPUTE",profile[0]=='c'?"1":"0"},{NULL,NULL}};
    ID3DBlob *errors=NULL;
    HRESULT hr=D3DCompileFromFile(path,macros,D3D_COMPILE_STANDARD_FILE_INCLUDE,entry,profile,
                                  D3DCOMPILE_OPTIMIZATION_LEVEL3,0,out,&errors);
    if(errors) fprintf(stderr,"%s: %s\n",entry,(char*)ID3D10Blob_GetBufferPointer(errors));
    DROP(errors);
    if(FAILED(hr)) return false;
    Block block={ID3D10Blob_GetBufferPointer(*out),ID3D10Blob_GetBufferSize(*out)};
    write_binary(cache,5,key,0,block,(Block){0});
    return true;
}
