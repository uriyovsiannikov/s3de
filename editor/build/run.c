#include "build.h"

bool build_launch(Editor *e,const wchar_t *dir,const wchar_t *file) {
    wchar_t cmd[320];
    swprintf(cmd,320,L"\"%ls\"%ls",file,e->smoke?L" --smoke":L"");
    STARTUPINFOW si={.cb=sizeof(si)};
    PROCESS_INFORMATION process;
    if(e->smoke) { si.dwFlags=STARTF_USESHOWWINDOW; si.wShowWindow=SW_HIDE; }
    if(!CreateProcessW(file,cmd,NULL,NULL,FALSE,0,NULL,dir,&si,&process)) return false;
    CloseHandle(process.hThread);
    DWORD code=0;
    bool ok=!e->smoke || (WaitForSingleObject(process.hProcess,30000)==WAIT_OBJECT_0 &&
        GetExitCodeProcess(process.hProcess,&code) && !code);
    CloseHandle(process.hProcess);
    return ok;
}
