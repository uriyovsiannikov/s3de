Texture2D<float2> aoDepth : register(t8);
float3 inspect(Screen s,float3 hdr) {
    uint2 pixel=uint2(s.pos.xy);
    if(debugMode==1 || debugMode==8) return hdr;
    if(debugMode==2) return .1/max(1e-6,1-depthTex.Load(int3(pixel,0)))/50;
    if(debugMode==3) {
        uint2 bits=tileMask.Load(int3(pixel/16,0));
        float n=(countbits(bits.x)+countbits(bits.y))/12.0;
        return saturate(float3(n*n,n,.2*(1-n)));
    }
    if(debugMode==4) return shadowMap.SampleLevel(clampUV,float3(s.uv,0),0);
    if(debugMode==5) return aoStrength>0?aoDepth.Load(int3(pixel/2,0)).x:1;
    if(debugMode==6) return bloomStrength>0?encodeSRGB(filmic(glow.SampleLevel(clampUV,s.uv,0).rgb)):0;
    uint width,height,levels;
    pyramid.GetDimensions(0,width,height,levels);
    uint mip=min(3u,levels-1);
    float z=pyramid.Load(int3(pixel>>(mip+1),mip));
    return gpuVisibility?.1/max(1e-6,1-z)/50:0;
}
