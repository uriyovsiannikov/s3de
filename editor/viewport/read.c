#include "pass.h"

static unsigned read_ids(Editor *e,Area rect,bool *seen) {
    SelectionPass *p=e->pass;
    Renderer *r=e->scene.gpu;
    if(!p || !p->image) return NO_ID;
    int x=max(0,MulDiv(rect.x,e->dpi,96)),y=max(0,MulDiv(rect.y,e->dpi,96));
    int right=min((int)p->w,MulDiv(rect.x+rect.w,e->dpi,96));
    int bottom=min((int)p->h,MulDiv(rect.y+rect.h,e->dpi,96));
    if(x>=right || y>=bottom) return NO_ID;
    D3D11_BOX src={x,y,0,right,bottom,1};
    CTX(CopySubresourceRegion,(ID3D11Resource*)p->read,0,0,0,0,(ID3D11Resource*)p->image,0,&src);
    D3D11_MAPPED_SUBRESOURCE m;
    if(FAILED(CTX(Map,(ID3D11Resource*)p->read,0,D3D11_MAP_READ,0,&m))) return NO_ID;
    unsigned first=NO_ID;
    for(int row=0;row<bottom-y;row++) {
        const float *data=(const float*)((BYTE*)m.pData+row*m.RowPitch);
        for(int col=0;col<right-x;col++) {
            unsigned id=((unsigned)data[col*2]&32767u)-1;
            if(id>=OBJECTS || !e->doc->items[id].mask) continue;
            if(first==NO_ID) first=id;
            if(seen) seen[id]=true;
        }
    }
    CTX(Unmap,(ID3D11Resource*)p->read,0);
    return first;
}
unsigned pick_object(Editor *e,int x,int y) {
    return read_ids(e,(Area){x,y,1,1},NULL);
}
Area marquee(Editor *e,int x,int y) {
    x-=e->viewport.x; y-=e->viewport.y;
    return (Area){min(x,e->sx),min(y,e->sy),abs(x-e->sx)+1,abs(y-e->sy)+1};
}
void select_region(Editor *e,Area rect,bool multi) {
    if(rect.w<5 && rect.h<5) {
        select_item(e,pick_object(e,e->sx,e->sy),multi);
        return;
    }
    bool seen[OBJECTS]={0};
    read_ids(e,rect,seen);
    if(!multi) select_item(e,NO_ID,false);
    for(unsigned i=0;i<OBJECTS;i++) if(seen[i]) select_item(e,i,true);
}
