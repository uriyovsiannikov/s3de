float3 lensColor(Screen s,float4 center) {
    float z=max(.1,center.a);
    float radius=focus>0?min(blurPixels,blurPixels*abs(1-focus/z)):0;
    float2 motion=0;
    if(sequence && shutterFraction>0) {
        float2 ndc=((s.uv-jitter.xy/resolution)*2-1)*float2(aspect,-1);
        float3 world=camera+mul((float3x3)view,float3(ndc,1)*z);
        float3 old=mul(float4(world,1),previousView).xyz;
        if(old.z>.1) motion=clamp(.5+.5*old.xy/old.z*float2(1/aspect,-1)-s.uv,-.06,.06)*shutterFraction;
    }
    float3 sum=center.rgb;
    float total=1;
    float2 span=motion*resolution;
    int samples=radius<.5 && dot(span,span)<4?4:12;
    [loop] for(int i=0;i<samples;i++) {
        float a=i*2.399963,phase=(i+.5)/samples;
        float2 disk=float2(cos(a),sin(a))*sqrt(phase);
        float2 uv=s.uv+disk*radius/resolution+motion*(phase-.5);
        float4 tap=sourceImage.SampleLevel(clampUV,uv,0);
        float weight=saturate(1+(tap.a-z)*4/z);
        sum+=tap.rgb*weight;
        total+=weight;
    }
    return sum/total;
}
