#include "s3de.h"
#include <stdio.h>
#include <string.h>
#undef NDEBUG
#include <assert.h>

typedef struct {
    Vec3 points[3],normals[3];
    unsigned short joints[3][4];
    float weights[3][4],time[2];
    Vec3 translations[2];
} Data;
_Static_assert(sizeof(Data)==176,"GLB fixture layout");

static void write_glb(Data data,unsigned child) {
    char text[2048];
    int n=snprintf(text,sizeof(text),
        "{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":176}],"
        "\"bufferViews\":[{\"buffer\":0,\"byteLength\":176}],\"accessors\":["
        "{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":0,\"byteOffset\":36,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
        "{\"bufferView\":0,\"byteOffset\":72,\"componentType\":5123,\"count\":3,\"type\":\"VEC4\"},"
        "{\"bufferView\":0,\"byteOffset\":96,\"componentType\":5126,\"count\":3,\"type\":\"VEC4\"},"
        "{\"bufferView\":0,\"byteOffset\":144,\"componentType\":5126,\"count\":2,\"type\":\"SCALAR\"},"
        "{\"bufferView\":0,\"byteOffset\":152,\"componentType\":5126,\"count\":2,\"type\":\"VEC3\"}],"
        "\"nodes\":[{\"mesh\":0,\"skin\":0},{\"children\":[%u]},"
        "{\"translation\":[1,0,0]},{\"mesh\":0}],"
        "\"skins\":[{\"joints\":[2]}],"
        "\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"NORMAL\":1,"
        "\"JOINTS_0\":2,\"WEIGHTS_0\":3}}]}],\"animations\":["
        "{\"samplers\":[{\"input\":4,\"output\":5,\"interpolation\":\"STEP\"}],"
        "\"channels\":[{\"sampler\":0,\"target\":{\"node\":1,\"path\":\"translation\"}}]},"
        "{\"samplers\":[{\"input\":4,\"output\":5}],"
        "\"channels\":[{\"sampler\":0,\"target\":{\"node\":3,\"path\":\"scale\"}}]}]}",child);
    assert(n>0 && n<2044);
    while(n%4) text[n++]=' ';
    unsigned header[]={0x46546c67,2,28+n+sizeof(data),n,0x4e4f534a};
    unsigned chunk[]={sizeof(data),0x004e4942};
    FILE *f=fopen("out/animated.glb","wb");
    assert(f && fwrite(header,sizeof(header),1,f) && fwrite(text,n,1,f));
    assert(fwrite(chunk,sizeof(chunk),1,f) && fwrite(&data,sizeof(data),1,f) && !fclose(f));
}
void test_glb(Arena *a) {
    const wchar_t *path=L"out/animated.glb";
    size_t mark=a->used;
    Data data={.points={{0,0,0},{1,0,0},{0,1,0}},.normals={{0,0,1},{0,0,1},{0,0,1}},
        .weights={{1},{1},{1}},.time={0,1},.translations={{1,1,1},{3,2,5}}};
    write_glb(data,1);
    assert(!animation_load(a,path,0) && a->used==mark);
    data.joints[0][0]=1;
    write_glb(data,2);
    assert(!animation_load(a,path,0) && a->used==mark);
    data.joints[0][0]=0;
    data.time[1]=0;
    write_glb(data,2);
    assert(!animation_load(a,path,0) && a->used==mark);
    data.time[1]=1;
    write_glb(data,2);
    AnimatedModel *m=animation_load(a,path,0);
    assert(m && animation_count(m)==2);
    const MeshVertex *v=animation_vertices(m,NULL);
    assert(animation_sample(m,0,.99f,false) && v->position.x==2 && v->position.z==-1);
    assert(animation_sample(m,0,2,false) && v->position.x==4 && v->position.z==-5);
    assert(animation_sample(m,1,0,false) && v->position.x==1 && v->position.z==0);
    AnimatedModel *rigid=animation_load(a,path,3);
    assert(rigid && animation_sample(rigid,1,.5f,true));
    assert(animation_vertices(rigid,NULL)[1].position.x==2);
    a->used=mark;
    puts("Animated GLB, STEP, scale, hierarchy and rejection checks OK");
}
