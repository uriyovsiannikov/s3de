float contactVisibility(float3 p,float3 n,float3 light) {
    if(contactDistance<=0 || p.z>40 || dot(n,light)<=0) return 1;
    float texel=2*p.z/resolution.y;
    float bias=max(.003,.45*texel);
    float thickness=max(.035,contactDistance*.16);
    float3 start=p+n*bias;
    float visibility=1;
    float2 pixel=(.5+p.xy*float2(.5/aspect,-.5)/p.z)*resolution;
    float phase=taaEnabled && !debugMode?frac(sequence*.618+dot(floor(pixel),float2(.25,.5))):.5;
    [loop] for(int i=1;i<=12;i++) {
        float t=(i-1+phase)/12.0;
        float3 q=start+light*(contactDistance*t);
        if(q.z<=.1) break;
        float2 uv=.5+q.xy*float2(.5/aspect,-.5)/q.z+jitter.xy/resolution;
        if(any(uv<=0) || any(uv>=1)) break;
        float z=.1/max(1e-6,1-depthTex.Load(int3(int2(uv*resolution),0)));
        float delta=q.z-z;
        if(delta>bias && delta<thickness) {
            float edge=min(min(uv.x,uv.y),min(1-uv.x,1-uv.y));
            float hit=smoothstep(bias,2*bias,delta)*(1-smoothstep(thickness*.68,thickness,delta));
            visibility=min(visibility,1-hit*saturate(edge*24)*(1-smoothstep(.45,1,t)));
            if(visibility<.025) break;
        }
    }
    return lerp(visibility,1,smoothstep(18,40,p.z));
}
