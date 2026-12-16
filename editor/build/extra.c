#include "build.h"

bool cook_one(Editor *,const Profile *,const wchar_t *,wchar_t *,unsigned);
bool cook_extra(Editor *e,const Profile *p,const wchar_t *root) {
    const wchar_t *dirs[]={L"Assets\\Models",L"Assets\\Textures",L"Scripts",L"Assets\\Materials",L"Assets\\Prefabs",L"Assets\\Audio",L""};
    for(unsigned i=0;i<7;i++) {
        wchar_t folder[260],search[260];
        if(!file_join(folder,e->scene.root,dirs[i]) || !file_join(search,folder,L"*")) return false;
        WIN32_FIND_DATAW f;
        HANDLE h=FindFirstFileW(search,&f);
        if(h==INVALID_HANDLE_VALUE) continue;
        bool ok=true;
        do {
            if(f.dwFileAttributes&(FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_REPARSE_POINT)) continue;
            const wchar_t *dir=resource_dir(f.cFileName);
            unsigned k=0;
            while(k<6 && _wcsicmp(dir,dirs[k])) k++;
            if(k==6 || (i!=6 && i!=k)) continue;
            wchar_t name[80];
            if(wcslen(f.cFileName)>=80) { ok=false; break; }
            wcscpy(name,f.cFileName);
            ok=cook_one(e,p,root,name,k);
        } while(ok && FindNextFileW(h,&f));
        FindClose(h);
        if(!ok) return false;
    }
    return true;
}
