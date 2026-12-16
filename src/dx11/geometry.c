#include "internal.h"
#include "../assets/geometry.h"
struct GeometryStream {
    IoQueue *io;
    Header header;
    GeoDirectory dir;
    wchar_t path[MAX_PATH];
    Arena storage;
    unsigned char *data;
    const Placement *items;
    unsigned count,levels,bytes,total;
    float pixels;
    bool failed;
};
_Static_assert(offsetof(GeometryStream,dir)==offsetof(GeometryStream,header)+sizeof(Header),"disk layout");
void geometry_close(GeometryStream *s) {
    if(!s || !s->io) return;
    io_close(s->io);
    if(s->storage.data) arena_free(&s->storage);
    s->io=NULL;
}
GeometryStream *geometry_open(Arena *a,const wchar_t *path,const Placement *items,unsigned n,float pixels) {
    if(!a || !path || wcslen(path)>=MAX_PATH || !items || !n || !(pixels>0) || !isfinite(pixels)) return NULL;
    GeometryStream *s=TAKE(a,GeometryStream,1);
    if(!s) return NULL;
    *s=(GeometryStream){.io=io_create(a,1),.items=items,.count=n,.pixels=pixels,
                        .bytes=sizeof(Header)+sizeof(GeoDirectory)};
    wcscpy(s->path,path);
    if(!io_read(s->io,path,0,&s->header,s->bytes)) { geometry_close(s); return NULL; }
    return s;
}
static bool directory(GeometryStream *s) {
    Header h=s->header;
    if(h.magic!=S3_MAGIC || h.version!=S3_VERSION || h.type!=GEO_TYPE || !h.count ||
       h.count>GEO_LEVELS || s->dir.hash!=geo_hash(&s->dir,offsetof(GeoDirectory,hash))) return false;
    unsigned total=0;
    for(unsigned i=0;i<h.count;i++) {
        GeoPage p=s->dir.pages[i];
        if(!p.vertices || p.vertices%3 || p.vertices>GEO_LIMIT || !isfinite(p.error) ||
           (i+1==h.count?p.error!=0:p.error<=0) || (i && p.error>=s->dir.pages[i-1].error)) return false;
        total+=p.vertices;
    }
    if(total>GEO_LIMIT*3 || h.bytes!=sizeof(s->dir)+total*sizeof(MeshVertex) ||
       !arena_init(&s->storage,1)) return false;
    s->data=arena_column(&s->storage,total*sizeof(MeshVertex));
    return s->data!=NULL;
}
static bool upload(GeometryStream *s,Renderer *r,unsigned slot) {
    unsigned clusters=0;
    for(unsigned i=0;i<=s->levels;i++) clusters+=(s->dir.pages[i].vertices+GEO_WIDTH-1)/GEO_WIDTH;
    if((uint64_t)clusters*s->count>65535*64) return false;
    Arena a;
    if(!arena_init(&a,clusters*(sizeof(ClusterBound)+GEO_WIDTH*sizeof(MeshVertex)))) return false;
    ClusterBound *bounds=TAKE(&a,ClusterBound,clusters);
    MeshVertex *flat=TAKE(&a,MeshVertex,GEO_WIDTH*clusters);
    if(!bounds || !flat) { arena_free(&a); return false; }
    const MeshVertex *src=(const MeshVertex*)s->data;
    unsigned k=0;
    for(unsigned i=0;i<=s->levels;i++) {
        GeoPage p=s->dir.pages[i];
        for(unsigned j=0;j<p.vertices;j+=GEO_WIDTH,k++) {
            MeshVertex *dst=flat+k*GEO_WIDTH;
            for(unsigned t=0;t<GEO_WIDTH;t++) dst[t]=src[min(j+t,p.vertices-1)];
            cluster_measure(bounds+k,dst,GEO_WIDTH);
            bounds[k].anchor=s->dir.center;
            bounds[k].error=i==s->levels?0:p.error/s->pixels;
            bounds[k].parent=i?s->dir.pages[i-1].error/s->pixels:0;
        }
        src+=p.vertices;
    }
    bool ok=population_upload(r,slot,flat,bounds,clusters,GEO_WIDTH,s->items,s->count);
    arena_free(&a);
    return ok;
}
int geometry_pump(GeometryStream *s,Renderer *r,unsigned slot,unsigned target) {
    if(!s || !s->io || !r || slot>=POPULATIONS || s->failed) return -1;
    if(s->bytes) {
        IoResult done;
        if(!io_poll(s->io,0,&done)) return s->levels;
        if(done.error || done.bytes!=s->bytes) goto fail;
        if(!s->storage.data) {
            if(!directory(s)) goto fail;
        } else {
            if(geo_hash(s->data+s->total,s->bytes)!=s->dir.pages[s->levels].hash ||
               !upload(s,r,slot)) goto fail;
            s->total+=s->bytes;
            s->levels++;
        }
        s->bytes=0;
    }
    if(s->levels<target && s->levels<s->header.count) {
        s->bytes=s->dir.pages[s->levels].vertices*sizeof(MeshVertex);
        if(!column_commit(s->data,s->total+s->bytes)) goto fail;
        if(!io_read(s->io,s->path,sizeof(Header)+sizeof(GeoDirectory)+s->total,
                    s->data+s->total,s->bytes)) goto fail;
    }
    return s->levels;
fail:
    s->failed=true;
    return -1;
}
