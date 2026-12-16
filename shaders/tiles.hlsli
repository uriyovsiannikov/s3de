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
