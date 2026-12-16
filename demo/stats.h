#pragma once
#include <windows.h>
#include <wchar.h>
#include "s3de/profile.h"

static inline void update_title(HWND window,FrameStats frame,double dt) {
    static double elapsed,gather,submit,present;
    static unsigned frames;
    elapsed+=dt;
    gather+=frame.gather_ms;
    submit+=frame.submit_ms;
    present+=frame.present_ms;
    frames++;
    if(elapsed<.5) return;
    WCHAR title[256];
    swprintf(title,256,L"S3DE  |  %.0f FPS  |  %u/%u visible  |  %u draws  |  %u lights"
        L"  |  CPU gather %.2f ms  submit %.2f ms  present %.2f ms",
        frames/elapsed,frame.visible,frame.submitted,frame.draws,frame.lights,
        gather/frames,submit/frames,present/frames);
    SetWindowTextW(window,title);
    elapsed=gather=submit=present=0;
    frames=0;
}
