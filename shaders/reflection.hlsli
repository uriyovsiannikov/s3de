float2 projectView(float3 p) {
    return .5+p.xy*float2(.5/aspect,-.5)/max(p.z,.001);
}
float3 reflectedColor(float3 start,float3 d,float3 fallback) {
    if(!reflections) return fallback;
    float3 pos=mul(float4(start,1),view).xyz;
    float3 stepDir=mul(d,(float3x3)view);
    float stride=max(.25,pos.z*.023);
    float previous=-1;
    [loop] for(int i=0;i<32;i++) {
        float3 last=pos;
        pos+=stepDir*stride;
        if(pos.z<=.12) break;
        float2 uv=projectView(pos)+jitter.xy/resolution;
        if(any(uv<=0) || any(uv>=1)) break;
        float delta=pos.z-sceneDepth(uv);
        if(delta>0 && previous<0 && delta<stride*2.7) {
            float3 hi=pos;
            [unroll] for(int k=0;k<5;k++) {
                float3 mid=(last+hi)*.5;
                float2 testUV=projectView(mid)+jitter.xy/resolution;
                if(mid.z>sceneDepth(testUV)) hi=mid; else last=mid;
            }
            uv=projectView(hi)+jitter.xy/resolution;
            float error=hi.z-sceneDepth(uv);
            float confidence=1-smoothstep(.06,max(.12,hi.z*.015),error);
            float edge=saturate(15*min(min(uv.x,uv.y),min(1-uv.x,1-uv.y)));
            return lerp(fallback,sourceImage.SampleLevel(clampUV,uv,0).rgb,edge*confidence);
        }
        previous=delta;
        stride*=1.14;
    }
    return fallback;
}
