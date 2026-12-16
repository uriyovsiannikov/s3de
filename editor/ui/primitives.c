#include "canvas.h"

static ID2D1Brush *ink(Editor *e,unsigned c) {
    c=palette(e,c);
    D2D1_COLOR_F color={((c>>16)&255)/255.f,((c>>8)&255)/255.f,(c&255)/255.f,1};
    ID2D1SolidColorBrush_SetColor(e->canvas->brush,&color);
    return (ID2D1Brush*)e->canvas->brush;
}
static D2D1_RECT_F bounds(Area a) {
    return (D2D1_RECT_F){a.x,a.y,a.x+a.w,a.y+a.h};
}
void fill(Editor *e,Area a,unsigned c) {
    D2D1_RECT_F rect=bounds(a);
    ID2D1RenderTarget_FillRectangle(e->canvas->target,&rect,ink(e,c));
}
void round_box(Editor *e,Area a,unsigned c,int radius) {
    D2D1_ROUNDED_RECT rect={bounds(a),radius,radius};
    ID2D1RenderTarget_FillRoundedRectangle(e->canvas->target,&rect,ink(e,c));
}
void stroke(Editor *e,int x,int y,int u,int v,unsigned c) {
    D2D1_POINT_2F a={x+.5f,y+.5f},b={u+.5f,v+.5f};
    ID2D1RenderTarget_DrawLine(e->canvas->target,a,b,ink(e,c),1,NULL);
}
void polygon(Editor *e,POINT *p,int n,unsigned color) {
    ID2D1PathGeometry *path=NULL;
    ID2D1GeometrySink *sink=NULL;
    CHECK(ID2D1Factory_CreatePathGeometry(e->canvas->factory,&path));
    CHECK(ID2D1PathGeometry_Open(path,&sink));
    D2D1_POINT_2F start={p[0].x,p[0].y};
    ID2D1GeometrySink_BeginFigure(sink,start,D2D1_FIGURE_BEGIN_FILLED);
    for(int i=1;i<n;i++) {
        D2D1_POINT_2F next={p[i].x,p[i].y};
        ID2D1GeometrySink_AddLine(sink,next);
    }
    ID2D1GeometrySink_EndFigure(sink,D2D1_FIGURE_END_CLOSED);
    CHECK(ID2D1GeometrySink_Close(sink));
    ID2D1RenderTarget_FillGeometry(e->canvas->target,(ID2D1Geometry*)path,ink(e,color),NULL);
fail:
    FREE_UI(sink); FREE_UI(path);
}
void label(Editor *e,Area a,const wchar_t *s,unsigned c,HFONT font,int flags) {
    if(a.w<=0 || a.h<=0) return;
    D2D1_RECT_F rect=bounds(a);
    IDWriteTextFormat *face=e->canvas->faces[font==e->title?3:font==e->small?2:font==e->bold?1:0];
    IDWriteTextFormat_SetTextAlignment(face,flags&DT_CENTER?DWRITE_TEXT_ALIGNMENT_CENTER:
        flags&DT_RIGHT?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING);
    ID2D1RenderTarget_DrawText(e->canvas->target,s,(UINT32)wcslen(s),face,&rect,ink(e,c),
        D2D1_DRAW_TEXT_OPTIONS_CLIP,DWRITE_MEASURING_MODE_NATURAL);
}
void clip_begin(Editor *e,Area d) {
    D2D1_RECT_F rect=bounds(d);
    ID2D1RenderTarget_PushAxisAlignedClip(e->canvas->target,&rect,D2D1_ANTIALIAS_MODE_ALIASED);
}
void clip_end(Editor *e) {
    ID2D1RenderTarget_PopAxisAlignedClip(e->canvas->target);
}
void bitmap(Editor *e,int x,int y,const uint32_t *pixels) {
    ID2D1Bitmap *pic=NULL;
    D2D1_SIZE_U size={32,32};
    D2D1_BITMAP_PROPERTIES props={{DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_IGNORE},96,96};
    if(FAILED(ID2D1RenderTarget_CreateBitmap(e->canvas->target,size,pixels,128,&props,&pic))) return;
    D2D1_RECT_F rect={x,y,x+32,y+32};
    ID2D1RenderTarget_DrawBitmap(e->canvas->target,pic,&rect,1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,NULL);
    FREE_UI(pic);
}
