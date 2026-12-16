#include "internal.h"
#include <dxgi1_4.h>

bool renderer_video_memory(Renderer *r,VideoMemory *out) {
    if(!r || !out) return false;
    IDXGIDevice *device=NULL;
    IDXGIAdapter *adapter=NULL;
    IDXGIAdapter3 *modern=NULL;
    DXGI_QUERY_VIDEO_MEMORY_INFO info={0};
    bool ok=SUCCEEDED(ID3D11Device_QueryInterface(r->d,&IID_IDXGIDevice,(void**)&device)) &&
        SUCCEEDED(IDXGIDevice_GetAdapter(device,&adapter)) &&
        SUCCEEDED(IDXGIAdapter_QueryInterface(adapter,&IID_IDXGIAdapter3,(void**)&modern)) &&
        SUCCEEDED(IDXGIAdapter3_QueryVideoMemoryInfo(modern,0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&info)) &&
        info.Budget>0;
    DROP(modern); DROP(adapter); DROP(device);
    if(ok) *out=(VideoMemory){info.Budget,info.CurrentUsage};
    return ok;
}
void budget_apply(Resources *r,VideoMemory info) {
    // Reserve 1/8 for transient targets and other users of the adapter.
    size_t target=info.budget-info.budget/8;
    size_t external=info.usage>r->resident?info.usage-r->resident:0;
    size_t available=target>external?target-external:0;
    r->budget=available<r->ceiling?available:r->ceiling;
    make_room(r,0);
}
void budget_refresh(Resources *r) {
    if(!r->ceiling || GetTickCount64()<r->next_poll) return;
    r->next_poll=GetTickCount64()+250;
    VideoMemory info;
    if(renderer_video_memory(r->renderer,&info)) budget_apply(r,info);
}
bool resources_auto_budget(Resources *r,size_t ceiling) {
    VideoMemory info;
    if(!r || !ceiling || !renderer_video_memory(r->renderer,&info)) return false;
    r->ceiling=ceiling;
    budget_apply(r,info);
    r->next_poll=GetTickCount64()+250;
    return true;
}
size_t resources_limit(const Resources *r) { return r?r->budget:0; }
