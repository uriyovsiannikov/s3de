#include "../ui/ui.h"

void cover(Editor *e,int x,int y) {
    x+=12; y+=12;
    round_box(e,(Area){x,y,329,496},0x122741,9);
    icon(e,LOGO_ICON,x+34,y+33,0x93d4ff);
    wordmark(e,x+54,y+26);
    label(e,(Area){x+112,y+19,200,28},L"EDITOR   /   0.4",0xbad9fc,e->bold,0);
    round_box(e,(Area){x+92,y+97,160,160},0x214577,80);
    round_box(e,(Area){x+107,y+112,130,130},0x2961a2,65);
    POINT beam[]={{x+171,y+169},{x+329,y+111},{x+329,y+196}};
    polygon(e,beam,3,0x467ebb);
    for(int i=0;i<10;i++) fill(e,(Area){x+16+i*13,y+262+i*6,290-i*21,2},0x356094);
    POINT rock[]={{x+29,y+284},{x+102,y+245},{x+205,y+239},{x+300,y+284}};
    polygon(e,rock,4,0x081a30);
    for(int i=0;i<5;i++) fill(e,(Area){x+158-i*2,y+183+i*15,28+4*i,15},i%2?0xef705e:0xe9f3ff);
    fill(e,(Area){x+151,y+180,42,5},0x0d213d);
    fill(e,(Area){x+160,y+159,24,21},0xffdf8c);
    POINT cap[]={{x+152,y+159},{x+172,y+143},{x+192,y+159}};
    polygon(e,cap,3,0xf25e54);
    label(e,(Area){x+24,y+328,280,42},L"Scene workspace",0xf4f8ff,e->title,0);
    text_at(e,x+25,y+373,280,*e->file?L"Return to your current project":L"Explore the scene and try Play",0xbad9fc);
    button(e,(Area){x+24,y+427,281,43},*e->file || e->dirty?L"Continue editing":L"Explore Beacon Island",RESUME,0,true);
}
