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
float3 lake(float3 ray,float z,float2 uv) {
    float3 p=camera+ray*z;
    float2 w=p.xz*float2(.82,1.9);
    float2 wave=float2(sin(w.x+w.y+clockTime*1.6)+sin(w.y*2-clockTime),
                       cos(w.y+clockTime*1.3)+sin(w.x*2+w.y*.6-clockTime*1.2));
    wave*=.014+rain*.018;
    float3 n=normalize(float3(wave.x,1,wave.y));
    float3 d=normalize(ray);
    float3 reflected=reflect(d,n);
    float3 light=reflectedColor(p+.035*n,reflected,skyColor(reflected));
    float2 refractUV=uv+wave*.32;
    if(sceneDepth(refractUV)<z) refractUV=uv;
    float thickness=max(0,sceneDepth(refractUV)-z);
    float3 bottom=sourceImage.SampleLevel(clampUV,refractUV,0).rgb;
    float3 transmission=exp(-thickness*float3(.65,.21,.17));
    float3 body=lerp(float3(.012,.115,.118)*(.15+saturate(sun.y)),bottom,transmission);
    float fresnel=.035+.965*pow(1-saturate(dot(-d,n)),5);
    float3 highlight=pow(saturate(dot(reflected,normalize(sun))),420)*float3(4,3,2);
    return lerp(body,light,.17+.83*fresnel)+highlight;
}
