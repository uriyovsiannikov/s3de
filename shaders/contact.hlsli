float contactVisibility(float3 p,float3 n,float3 light) {
    if(contactDistance<=0 || p.z>40 || dot(n,light)<=0) return 1;
    float texel=2*p.z/resolution.y;
    float bias=max(.003,.45*texel);
    float thickness=max(.035,contactDistance*.16);
    float3 start=p+n*bias;
    float visibility=1;
    [loop] for(int i=1;i<=12;i++) {
        float t=i/12.0;
        float3 q=start+light*(contactDistance*t);
        if(q.z<=.1) break;
        float2 uv=.5+q.xy*float2(.5/aspect,-.5)/q.z+jitter.xy/resolution;
        if(any(uv<=0) || any(uv>=1)) break;
        float z=.1/max(1e-6,1-depthTex.Load(int3(int2(uv*resolution),0)));
        float delta=q.z-z;
        if(delta>bias && delta<thickness) {
            float edge=min(min(uv.x,uv.y),min(1-uv.x,1-uv.y));
            visibility=1-saturate(edge*24)*(1-smoothstep(.55,1,t));
            break;
        }
    }
    return lerp(visibility,1,smoothstep(18,40,p.z));
}
