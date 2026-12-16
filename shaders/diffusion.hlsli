float4 diffusionPS(Screen s):SV_Target {
    int2 pixel=int2(s.pos.xy);
    float4 center=sourceImage.Load(int3(pixel,0));
    if(center.a>=0) return center;
    float z=.1/max(.000001,1-depthTex.Load(int3(pixel,0)));
    float3 sum=center.rgb,weight=1;
    [unroll] for(int i=0;i<12;i++) {
        float a=i*2.399963;
        float radius=1+(i%3)*1.5;
        int2 delta=int2(round(float2(cos(a),sin(a))*radius));
        int2 p=clamp(pixel+delta,0,int2(resolution)-1);
        float4 tap=sourceImage.Load(int3(p,0));
        float distance=.1/max(.000001,1-depthTex.Load(int3(p,0)));
        float3 w=exp(-radius*radius*float3(.12,.3,.55));
        w*=tap.a<0?saturate(1-abs(distance-z)*20/max(z,.1)):0;
        sum+=w*tap.rgb;
        weight+=w;
    }
    return float4(lerp(center.rgb,sum/weight,-center.a),0);
}
