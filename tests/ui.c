#include "s3de.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>

static void overlay(UI *u,void *context,float w,float h) {
    Pointer *mouse=context;
    assert(w==128 && h==128);
    Panel p=ui_panel(u,mouse,(Rect){0,0,w,h});
    const wchar_t *names[]={L"Тени",L"Свет"};
    unsigned selection=1;
    assert(ui_list(&p,names,2,&selection) && !selection);
    ui_fill(u,(Rect){56,56,16,16},0xff00ff00);
}
void test_console(Renderer *);
void test_ui(Renderer *r,World *w) {
    test_console(r);
    Pointer pointer={.focus=1,.x=22,.y=19,.clicked=true};
    wchar_t entry[4]={0};
    assert(ui_char(&pointer,1,entry,4,L'Я'));
    assert(!ui_char(&pointer,1,entry,4,0xd83d));
    assert(ui_char(&pointer,1,entry,4,0xde00));
    assert(ui_char(&pointer,1,entry,4,8) && entry[0]==L'Я' && !entry[1]);
    world_reset(w);
    for(unsigned i=1;i<=2;i++) {
        assert(renderer_resize(r,128*i,128*i));
        ui_overlay(r,overlay,&pointer,96*i);
        unsigned pixel;
        assert(render(r,w,NULL,(Vec3){0}) && renderer_probe(r,&pixel));
        assert((pixel&0xffffff)==0xff00);
    }
    ui_overlay(r,NULL,NULL,96);
    puts("DirectWrite, UI and DPI OK");
}
