#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include <stdbool.h>

static bool current(const wchar_t *output,wchar_t **inputs,int count) {
    WIN32_FILE_ATTRIBUTE_DATA out,src;
    if(!GetFileAttributesExW(output,GetFileExInfoStandard,&out) || !out.nFileSizeLow) return false;
    for(int i=0;i<count;i++) {
        if(!GetFileAttributesExW(inputs[i],GetFileExInfoStandard,&src) ||
           CompareFileTime(&src.ftLastWriteTime,&out.ftLastWriteTime)>0) return false;
    }
    return true;
}
int wmain(int argc,wchar_t **argv) {
    if(argc<3) return 2;
    return current(argv[1],argv+2,argc-2)?0:1;
}
