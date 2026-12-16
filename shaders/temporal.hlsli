Texture2D<float4> history:register(t18);
float4 temporalPS(Screen s):SV_Target {
    float4 now=sourceImage.SampleLevel(clampUV,s.uv,0);
    now.a=sourceImage.Load(int3(int2(s.uv*resolution),0)).a;
    if(!sequence) return now;
    float3 pos=camera+worldRay(s.uv)*now.a;
    float3 old=mul(float4(pos,1),previousView).xyz;
    float2 uv=projectView(old)+jitter.zw/resolution;
    if(old.z<=.1 || any(uv<0) || any(uv>=1)) return now;
    float4 prev=history.SampleLevel(clampUV,uv,0);
    if(abs(prev.a-old.z)>.03*old.z) return now;
    float3 lo=now.rgb,hi=now.rgb;
    [unroll] for(int y=-1;y<=1;y++) [unroll] for(int x=-1;x<=1;x++) {
        float3 v=sourceImage.SampleLevel(clampUV,s.uv+float2(x,y)/resolution,0).rgb;
        lo=min(lo,v); hi=max(hi,v);
    }
    return float4(lerp(now.rgb,clamp(prev.rgb,lo,hi),.78),now.a);
}
float exposurePS(Screen s):SV_Target {
    float sum=0;
    [loop] for(uint i=0;i<256;i++) {
        float2 uv=(float2(i%16,i/16)+.5)/16;
        float3 c=sourceImage.SampleLevel(clampUV,uv,0).rgb;
        sum+=log2(max(.001,dot(c,float3(.2126,.7152,.0722))));
    }
    float target=clamp(.24/exp2(sum/256),.35,4);
    return sequence?lerp(metering.Load(int3(0,0,0)),target,.045):target;
}
