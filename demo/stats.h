#pragma once
#include <windows.h>
#include <wchar.h>
#include "s3de.h"

static inline void update_title(HWND window,FrameStats frame,double dt,const Physics *physics,
                                Camera camera,bool walking) {
    static double elapsed,gather,submit,present;
    static unsigned frames;
    elapsed+=dt;
    gather+=frame.gather_ms;
    submit+=frame.submit_ms;
    present+=frame.present_ms;
    frames++;
    if(elapsed<.5) return;
    RayHit hit;
    WCHAR range[48]=L"no hit";
    Vec3 forward=rotate3(orientation(camera),(Vec3){0,0,1});
    if(raycast(physics,camera.position,forward,250,&hit))
        swprintf(range,48,L"#%u  %.2f m",hit.entity.id,hit.distance);
    WCHAR title[256];
    swprintf(title,256,L"S3DE  |  %ls [F]  |  %ls  |  %.0f FPS  |  %u/%u visible  |  %u+%u draws  |  %u lights"
        L"  |  CPU gather %.2f ms  submit %.2f ms  present %.2f ms",
        walking?L"Walk":L"Fly",range,frames/elapsed,frame.visible,frame.submitted,frame.draws,frame.post_draws,frame.lights,
        gather/frames,submit/frames,present/frames);
    SetWindowTextW(window,title);
    elapsed=gather=submit=present=0;
    frames=0;
}
