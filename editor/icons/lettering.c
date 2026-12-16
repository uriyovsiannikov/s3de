#include "../ui/ui.h"

void wordmark(Editor *e,int x,int y) {
    static const unsigned char glyphs[][7]={
        {15,16,16,14,1,1,30}, {30,1,1,14,1,1,30},
        {30,17,17,17,17,17,30}, {31,16,16,30,16,16,31}
    };
    for(int g=0;g<4;g++) for(int row=0;row<7;row++) for(int col=0;col<5;col++)
        if(glyphs[g][row]&(16>>col)) fill(e,(Area){x+12*g+2*col,y+2*row,2,2},TEXT);
}
