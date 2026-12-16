#if COMPUTE
struct SkinWeights { uint4 joints; float4 weights; };
struct BonePose { float3 x,y,z,origin; };
struct SkinJoint { uint node; BonePose bindPose,pose; };
StructuredBuffer<MeshVertex> restMesh : register(t30);
StructuredBuffer<SkinWeights> skinWeights : register(t31);
StructuredBuffer<SkinJoint> palette : register(t32);
RWStructuredBuffer<MeshVertex> skinned : register(u5);

[numthreads(64,1,1)]
void skinCS(uint3 thread:SV_DispatchThreadID) {
    uint i=thread.x+thread.y*2097152;
    uint count,stride;
    restMesh.GetDimensions(count,stride);
    if(i>=count) return;
    MeshVertex v=restMesh[i];
    SkinWeights w=skinWeights[i];
    float3 x=0,y=0,z=0,p=0;
    [unroll] for(uint k=0;k<4;k++) {
        float s=w.weights[k];
        if(s>0) {
            BonePose b=palette[w.joints[k]].pose;
            x+=s*b.x;
            y+=s*b.y;
            z+=s*b.z;
            p+=s*b.origin;
        }
    }
    v.pos=p+x*v.pos.x+y*v.pos.y+z*v.pos.z;
    v.normal=normalize(cross(y,z)*v.normal.x+cross(z,x)*v.normal.y+cross(x,y)*v.normal.z);
    skinned[i]=v;
}
#endif
