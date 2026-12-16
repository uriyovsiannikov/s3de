struct Lamp { float4 posRadius; float4 rgb; };
struct Instance { float4 posYaw; float4 extent; float4 rgb; };
cbuffer Frame : register(b0) {
    float2 resolution;
    float aspect;
    uint lightCount;
    Lamp lights[64];
};
StructuredBuffer<Instance> objects : register(t0);
Texture2D<float> depthTex : register(t1);
RWTexture2D<uint2> outputMask : register(u0);
Texture2D<uint2> tileMask : register(t2);

struct Vertex {
    float4 clip : SV_Position;
    float3 pos : POSITION;
    float3 normal : NORMAL;
    float3 color : COLOR;
};
float3 rotateY(float3 p,float a) {
    float s,c;
    sincos(a,s,c);
    return float3(c*p.x+s*p.z,p.y,c*p.z-s*p.x);
}
Vertex vsMain(uint v:SV_VertexID,uint i:SV_InstanceID) {
    Instance obj=objects[i];
    uint face=v/6;
    float3 n=float3(face/2==0,face/2==1,face/2==2)*(face%2 ? 1.0 : -1.0);
    uint k=v%6;
    float x=(k==1 || k==2 || k==4) ? 1 : -1;
    float y=(k==2 || k==4 || k==5) ? 1 : -1;
    float3 tangent=abs(n.yzx);
    float3 p=(n+x*tangent+y*cross(n,tangent))*obj.extent.xyz;
    Vertex o;
    o.pos=rotateY(p,obj.posYaw.w)+obj.posYaw.xyz;
    o.normal=rotateY(n,obj.posYaw.w);
    o.color=obj.rgb.xyz;
    // Infinite far plane, near = 0.1, vertical field of view = 90 degrees.
    o.clip=float4(o.pos.x/aspect,o.pos.y,o.pos.z-0.1,o.pos.z);
    return o;
}

#if COMPUTE
groupshared uint minZ,maxZ;
[numthreads(16,16,1)]
void csMain(uint3 pixel:SV_DispatchThreadID,uint3 tile:SV_GroupID,uint lane:SV_GroupIndex) {
    if(lane==0) { minZ=0xffffffff; maxZ=0; }
    GroupMemoryBarrierWithGroupSync();
    if(all(pixel.xy<uint2(resolution))) {
        float d=depthTex.Load(int3(pixel.xy,0));
        if(d<1) {
            uint z=asuint(0.1/(1-d));
            InterlockedMin(minZ,z);
            InterlockedMax(maxZ,z);
        }
    }
    GroupMemoryBarrierWithGroupSync();
    if(lane!=0) return;
    uint2 mask=0;
    float2 lo=float2(tile.xy)*32/resolution-1;
    float2 hi=lo+32/resolution;
    lo.x*=aspect;
    hi.x*=aspect;
    // Test a sphere against four side planes and the visible depth interval.
    for(uint i=0;i<lightCount && maxZ!=0;i++) {
        float4 l=lights[i].posRadius;
        float r=l.w;
        if(l.z+r<asfloat(minZ) || l.z-r>asfloat(maxZ)) continue;
        float2 p=float2(l.x,-l.y);
        if(any(p-lo*l.z < -r*sqrt(1+lo*lo))) continue;
        if(any(hi*l.z-p < -r*sqrt(1+hi*hi))) continue;
        if(i<32) mask.x |= 1u<<i;
        else mask.y |= 1u<<(i-32);
    }
    outputMask[tile.xy]=mask;
}
#endif
float4 psMain(Vertex v):SV_Target {
    uint2 bits=tileMask.Load(int3(uint2(v.clip.xy)/16,0));
    float3 sum=0.075+0.18*saturate(v.normal.y);
    [unroll] for(uint j=0;j<2;j++) {
        uint b=bits[j];
        while(b) {
            uint i=firstbitlow(b)+32*j;
            b &= b-1;
            Lamp l=lights[i];
            float3 delta=l.posRadius.xyz-v.pos;
            float dist=max(length(delta),0.0001);
            float falloff=saturate(1-dist/l.posRadius.w);
            sum+=l.rgb.xyz*saturate(dot(v.normal,delta)/dist)*falloff*falloff;
        }
    }
    return float4(sqrt(saturate(sum*v.color)),1);
}
