Texture2D<float4> glow : register(t7);

float4 brightPS(Screen s):SV_Target {
    float3 sum=0;
    int2 base=int2(s.pos.xy)*4;
    [unroll] for(int y=0;y<4;y++) {
        [unroll] for(int x=0;x<4;x++) {
            int2 pixel=min(base+int2(x,y),int2(resolution)-1);
            float3 c=sourceImage.SampleLevel(clampUV,(pixel+.5)/resolution,0).rgb;
            sum+=max(c-1,0);
        }
    }
    return float4(sum/16,1);
}
float4 gaussian(float2 uv,float2 direction) {
    float2 stepUV=direction/ceil(resolution*.25);
    float3 c=sourceImage.SampleLevel(clampUV,uv,0).rgb*.227027;
    float2 a=stepUV*1.384615,b=stepUV*3.230769;
    c+=.316216*(sourceImage.SampleLevel(clampUV,uv+a,0).rgb+
                sourceImage.SampleLevel(clampUV,uv-a,0).rgb);
    c+=.070270*(sourceImage.SampleLevel(clampUV,uv+b,0).rgb+
                sourceImage.SampleLevel(clampUV,uv-b,0).rgb);
    return float4(c,1);
}
float4 blurX(Screen s):SV_Target { return gaussian(s.uv,float2(1,0)); }
float4 blurY(Screen s):SV_Target { return gaussian(s.uv,float2(0,1)); }
