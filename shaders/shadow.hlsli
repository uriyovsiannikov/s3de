Texture2D<float> shadowMap : register(t5);
SamplerComparisonState depthCompare : register(s1);
static const float3 sun=float3(.5,1,-.25);

// Project along the sun direction onto the XZ plane.
float3 lightSpace(float3 world) {
    float2 plane=world.xz-world.y*sun.xz-float2(0,14);
    return float3(plane.x/32,-plane.y/32,.5-world.y/64);
}
float visibility(float3 p) {
    if(any(abs(p.xy)>1) || p.z<0 || p.z>1) return 1;
    float2 uv=p.xy*float2(.5,-.5)+.5;
    return shadowMap.SampleCmpLevelZero(depthCompare,uv,p.z-.0015);
}
