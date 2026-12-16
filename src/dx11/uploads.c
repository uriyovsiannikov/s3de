#include "internal.h"
#include "s3de/uploads.h"

void uploads_begin(Renderer *r,UploadScope *scope) {
    for(unsigned i=1;i<MAX_MESHES;i++) scope->meshes[i]=!r->meshes[i].vertices;
    for(unsigned i=1;i<MAX_TEXTURES;i++) scope->textures[i]=!r->occupied[i];
}
void uploads_end(Renderer *r,UploadScope *scope) {
    for(unsigned i=1;i<MAX_MESHES;i++) scope->meshes[i]&=r->meshes[i].vertices!=NULL;
    for(unsigned i=1;i<MAX_TEXTURES;i++) scope->textures[i]&=r->occupied[i];
}
void uploads_release(Renderer *r,UploadScope *scope) {
    for(unsigned i=1;i<MAX_MESHES;i++) if(scope->meshes[i] && r->meshes[i].vertices) release_slot(r,true,i);
    for(unsigned i=1;i<MAX_TEXTURES;i++) if(scope->textures[i] && r->occupied[i]) release_slot(r,false,i);
    *scope=(UploadScope){0};
}
void renderer_clear_particles(Renderer *r) { r->sparks.count=0; }
