#include "../build/build.h"
#include <string.h>

// A 16x16 BGRA icon with a one-bit transparency mask.
bool test_branding(Profile *p,const wchar_t *root) {
    if(!file_join(p->icon,root,L"sample.ico")) return false;
    wcscpy(p->company,L"S3DE Tests");
    wcscpy(p->version,L"2.4.7");
    FILE *f=_wfopen(p->icon,L"wb");
    if(!f) return false;
    BITMAPINFOHEADER h={.biSize=sizeof(h),.biWidth=16,.biHeight=32,.biPlanes=1,.biBitCount=32};
    DWORD pixels[256+16]={0};
    for(int i=0;i<256;i++) pixels[i]=0xff0099ff;
    WORD directory[]={0,1,1,0x1010,0,1,32,sizeof(h)+sizeof(pixels),0,22,0};
    bool ok=fwrite(directory,sizeof(directory),1,f)==1 && fwrite(&h,sizeof(h),1,f)==1 &&
        fwrite(pixels,sizeof(pixels),1,f)==1;
    return fclose(f)==0 && ok;
}
bool test_icon(const wchar_t *dir) {
    wchar_t file[260];
    if(!file_join(file,dir,L"Travel.exe")) return false;
    HMODULE module=LoadLibraryExW(file,NULL,LOAD_LIBRARY_AS_DATAFILE);
    if(!module) return false;
    HICON icon=LoadImageW(module,MAKEINTRESOURCEW(1),IMAGE_ICON,16,16,LR_DEFAULTCOLOR);
    if(icon) DestroyIcon(icon);
    FreeLibrary(module);
    return icon!=NULL;
}
