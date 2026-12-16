#include "model.h"
#include "s3de/animation.h"

unsigned animation_count(const AnimatedModel *m) { return m?m->clip_count:0; }
float animation_duration(const AnimatedModel *m,unsigned i) {
    return i<animation_count(m)?m->clips[i].duration:0;
}
const MeshVertex *animation_vertices(const AnimatedModel *m,unsigned *count) {
    if(count) *count=m?m->mesh.nv:0;
    return m?m->output:NULL;
}
bool animation_skin(AnimatedModel *m) { return animation_morph(m,NULL,0); }
bool animation_morph(AnimatedModel *m,const MorphTarget *targets,unsigned count) {
    if(!m || (count && !targets)) return false;
    for(unsigned i=0;i<count;i++)
        if(targets[i].count!=m->mesh.nv || !isfinite(targets[i].weight)) return false;
    for(unsigned i=0;i<m->mesh.nv;i++) {
        const Influence *inf=m->influences+i;
        Affine a={0};
        for(unsigned k=0;k<4;k++) {
            float w=inf->weight[k];
            if(!w) continue;
            Affine b=m->joints[inf->joint[k]].pose;
            a.x=vadd(a.x,vscale(b.x,w));
            a.y=vadd(a.y,vscale(b.y,w));
            a.z=vadd(a.z,vscale(b.z,w));
            a.position=vadd(a.position,vscale(b.position,w));
        }
        MeshVertex v=m->mesh.vertices[i];
        for(unsigned j=0;j<count;j++) {
            MorphTarget t=targets[j];
            if(t.positions) v.position=vadd(v.position,vscale(t.positions[i],t.weight));
            if(t.normals) v.normal=vadd(v.normal,vscale(t.normals[i],t.weight));
        }
        v.position=vadd(a.position,affine_vector(a,v.position));
        Affine normal={cross3(a.y,a.z),cross3(a.z,a.x),cross3(a.x,a.y),{0}};
        v.normal=unit3(affine_vector(normal,v.normal));
        if(!finite3(v.position) || !finite3(v.normal) || !dot3(v.normal,v.normal)) return false;
        m->output[i]=v;
    }
    return true;
}
bool animation_pose(AnimatedModel *m,unsigned index,float time,bool loop) {
    if(index>=animation_count(m) || !isfinite(time)) return false;
    Clip clip=m->clips[index];
    if(loop && clip.duration>0) {
        time=fmodf(time,clip.duration);
        if(time<0) time+=clip.duration;
    }
    for(unsigned i=0;i<m->node_count;i++) m->nodes[i].local=m->nodes[i].rest;
    for(unsigned i=0;i<clip.count;i++) {
        Track *t=clip.tracks+i;
        Transform *local=&m->nodes[t->node].local;
        Quat q=sample_track(t,time);
        if(t->path==ROTATION) local->rotation=q;
        else if(t->path==TRANSLATION) local->position=q.v;
        else local->scale=q.v;
    }
    return pose_world(m);
}
bool pose_world(AnimatedModel *m) {
    for(unsigned i=0;i<m->node_count;i++) {
        Node *node=m->nodes+m->order[i];
        if(node->fixed) node->world=node->matrix;
        else if(!affine_local(node->local,&node->world)) return false;
        if(node->parent!=UINT32_MAX)
            node->world=affine_join(m->nodes[node->parent].world,node->world);
    }
    for(unsigned i=0;i<m->joint_count;i++) {
        Joint *j=m->joints+i;
        j->pose=affine_join(m->nodes[j->node].world,j->bind);
    }
    return true;
}
bool animation_sample(AnimatedModel *m,unsigned index,float time,bool loop) {
    return animation_pose(m,index,time,loop) && animation_skin(m);
}
bool animation_socket(const AnimatedModel *m,unsigned node,Transform offset,Affine *out) {
    Affine local;
    if(!m || node>=m->node_count || !out || !affine_local(offset,&local)) return false;
    *out=affine_join(m->nodes[node].world,local);
    return true;
}
