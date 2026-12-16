#include "grid.h"

static unsigned edge(unsigned side,unsigned i) {
    switch(side) {
    case 0: return i;
    case 1: return SIDE+ROW*i;
    case 2: return GRID-1-i;
    default: return ROW*(SIDE-i);
    }
}
static void quad(unsigned *out,unsigned a,unsigned b,unsigned c,unsigned d) {
    out[0]=a; out[1]=b; out[2]=c;
    out[3]=b; out[4]=d; out[5]=c;
}
void terrain_indices(unsigned *out) {
    for(unsigned z=0;z<SIDE;z++) for(unsigned x=0;x<SIDE;x++) {
        unsigned i=z*ROW+x;
        quad(out,i,i+ROW,i+1,i+ROW+1);
        out+=6;
    }
    for(unsigned side=0;side<4;side++) for(unsigned i=0;i<SIDE;i++) {
        unsigned k=GRID+side*ROW+i;
        quad(out,edge(side,i),edge(side,i+1),k,k+1);
        out+=6;
    }
}
void terrain_build(void *context,unsigned index) {
    Terrain *t=context;
    Patch *p=t->pending+index;
    Tile tile=p->tile;
    float step=(float)tile.size/SIDE;
    float heights[ROW+2][ROW+2];
    for(int z=-1;z<=ROW;z++) for(int x=-1;x<=ROW;x++)
        heights[z+1][x+1]=t->height(tile.x+x*step,tile.z+z*step,t->context);
    for(int z=0;z<ROW;z++) for(int x=0;x<ROW;x++) {
        Vec3 n={heights[z+1][x]-heights[z+1][x+2],2*step,heights[z][x+1]-heights[z+2][x+1]};
        Vec3 pos={x*step-tile.size*.5f,heights[z+1][x+1],z*step-tile.size*.5f};
        p->vertices[z*ROW+x]=(MeshVertex){pos,unit3(n),tile.x+x*step,tile.z+z*step};
    }
    for(unsigned side=0;side<4;side++) for(unsigned i=0;i<ROW;i++) {
        MeshVertex v=p->vertices[edge(side,i)];
        v.position.y-=step*1.5f;
        p->vertices[GRID+side*ROW+i]=v;
    }
}
