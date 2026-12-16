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
