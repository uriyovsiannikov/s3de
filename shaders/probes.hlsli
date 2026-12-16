StructuredBuffer<float4> radianceGrid:register(t23);
float4 directionalSample(uint base,float3 d) {
    float3 w=d*d;
    return radianceGrid[base+(d.x<0?1:0)]*w.x+
           radianceGrid[base+(d.y<0?3:2)]*w.y+
           radianceGrid[base+(d.z<0?5:4)]*w.z;
}
float3 indirectProbe(Shading s,float3 position) {
    float4 origin=radianceGrid[0];
    if(origin.w<=0) return 0;
    float4 shape=radianceGrid[1];
    float3 n=mul((float3x3)view,s.n);
    float3 reflected=mul((float3x3)view,reflect(-s.eye,s.n));
    float3 cell=(position-origin.xyz)/origin.w+.04*n;
    if(any(cell<-.5) || any(cell>shape.xyz-.5)) return 0;
    float3 f=frac(cell);
    float total=0;
    float3 result=0;
    [loop] for(uint j=0;j<8;j++) {
        float3 corner=float3(j&1,(j>>1)&1,j>>2);
        float3 index=clamp(floor(cell)+corner,0,shape.xyz-1);
        uint base=3+6*(uint)(index.x+shape.x*(index.y+shape.y*index.z));
        float3 delta=cell-index;
        float len=max(.0001,length(delta));
        float reach=directionalSample(base,delta/len).w;
        float visibility=saturate(1+(reach/origin.w-len)*5);
        float3 w=lerp(1-f,f,corner);
        float weight=w.x*w.y*w.z*visibility*saturate(.6-.55*dot(n,delta/len));
        float3 diffuse=directionalSample(base,n).rgb;
        float3 mirror=directionalSample(base,reflected).rgb;
        result+=weight*(shape.w*diffuse*s.base*(1-s.metal)+
            radianceGrid[2].x*lerp(mirror,diffuse,sqrt(s.alpha2))*s.f0);
        total+=weight;
    }
    return result/max(.02,total);
}
