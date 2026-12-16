Texture2D<float> pyramid : register(t10);
#if COMPUTE
RWTexture2D<float> reducedZ : register(u3);
[numthreads(8,8,1)]
void reduceCS(uint3 id:SV_DispatchThreadID) {
    uint w,h;
    reducedZ.GetDimensions(w,h);
    if(id.x>=w || id.y>=h) return;
    pyramid.GetDimensions(w,h);
    uint2 base=id.xy*2;
    float z=0;
    [unroll] for(uint j=0;j<4;j++) {
        uint2 p=base+uint2(j&1,j>>1);
        if(w==1) p.x=0;
        if(h==1) p.y=0;
        z=max(z,(p.x>=w || p.y>=h)?1:pyramid.Load(int3(p,0)));
    }
    reducedZ[id.xy]=z;
}
#endif

bool hidden(float3 center,float radius) {
    if(center.z-radius<=.1) return false;
    float2 xy=float2(center.x,-center.y);
    float2 lo=xy-radius,hi=xy+radius;
    float nearZ=center.z-radius,farZ=center.z+radius;
    lo=min(lo/nearZ,lo/farZ);
    hi=max(hi/nearZ,hi/farZ);
    float2 scale=.5*float2(1/aspect,1);
    uint2 a=uint2(clamp((lo*scale+.5)*resolution-1,0,resolution-1));
    uint2 b=uint2(clamp((hi*scale+.5)*resolution+1,0,resolution-1));
    uint span=max(b.x-a.x,b.y-a.y);
    uint mip=span<2?0:firstbithigh(span);
    a>>=mip+1;
    b>>=mip+1;
    float z=max(pyramid.Load(int3(a,mip)),pyramid.Load(int3(b,mip)));
    z=max(z,pyramid.Load(int3(a.x,b.y,mip)));
    z=max(z,pyramid.Load(int3(b.x,a.y,mip)));
    return 1-.1/nearZ>z+.000002;
}
