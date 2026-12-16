cbuffer Scene : register(b0) {
    row_major float4x4 view;
    float3 eye; float ortho;
    float2 dimensions; float grid; float dpi;
};
Texture2D<float2> identity : register(t0);
float4 screenVS(uint i:SV_VertexID):SV_Position {
    return float4(i==2?3:-1,i==1?3:-1,0,1);
}
float lines(float2 planeUV,float spacing) {
    float2 f=planeUV/spacing;
    float2 coverage=abs(frac(f-.5)-.5)/max(fwidth(f),1e-6);
    return 1-saturate(min(coverage.x,coverage.y)/dpi);
}
float4 floorGrid(float2 xy,float depth) {
    float2 ndc=(xy-dimensions*.5)*float2(2,-2)/dimensions.y;
    float3 origin=eye+mul((float3x3)view,float3(ndc*ortho,0));
    float3 dir=mul((float3x3)view,float3(ortho>0?float2(0,0):ndc,1));
    float z=(.285-origin.y)/(abs(dir.y)<1e-6?1e-6:dir.y);
    float2 planeUV=origin.xz+z*dir.xz;
    float scale=log10(max(1e-5,(ortho>0?ortho:z)*100/dimensions.y));
    float spacing=pow(10,floor(scale));
    float fine=lines(planeUV,spacing),medium=lines(planeUV,spacing*10),major=lines(planeUV,spacing*100);
    float alpha=lerp(.24*fine+.42*medium,.24*medium+.42*major,frac(scale));
    float2 axes=abs(planeUV)/max(fwidth(planeUV),1e-6);
    float3 color=axes.x<1?float3(.22,.58,1):axes.y<1?float3(.95,.33,.31):float3(.71,.81,.94);
    if(min(axes.x,axes.y)<1) alpha=.85;
    if(z<.1 || (depth>0 && z>depth+.002) || abs(dir.y)<.0001) alpha=0;
    return float4(color,alpha*saturate(abs(dir.y)*8));
}
float4 screenPS(float4 p:SV_Position):SV_Target {
    int2 at=int2(p.xy);
    float2 center=identity.Load(int3(at,0));
    float4 color=grid>0?floorGrid(p.xy,center.y):0;
    int r=max(1,int(round(1.7*dpi)));
    int2 u=int2(r,0);
    float edge=max(max(identity.Load(int3(at+u,0)).x,identity.Load(int3(at-u,0)).x),
                   max(identity.Load(int3(at+u.yx,0)).x,identity.Load(int3(at-u.yx,0)).x));
    if(center.x<32768 && edge>=32768) return float4(1,.66,.16,1);
    return color;
}
