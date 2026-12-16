Texture2DArray<float> shadowMap : register(t5);
SamplerComparisonState depthCompare : register(s1);
float3 lightSpace(float3 world,uint cascade) {
    if(outdoors) {
        float3 l=normalize(sun);
        float3 x=normalize(cross(abs(l.y)>.99?float3(0,0,1):float3(0,1,0),l));
        float3 y=cross(l,x);
        float extent=cascade==0?32:cascade==1?112:448;
        float unit=extent/512;
        float2 center=round(float2(dot(camera,x),dot(camera,y))/unit)*unit;
        float2 plane=float2(dot(world,x),dot(world,y))-center;
        return float3(plane/extent,.5-dot(world-camera,l)/1400);
    }
    float2 plane=world.xz-world.y*sun.xz-float2(0,14);
    return float3(plane.x/32,plane.y/32,.5-world.y/64);
}
float visibility(float3 world) {
    float dist=length(world-camera);
    uint slice=outdoors?(dist<30?0:dist<105?1:2):0;
    float3 p=lightSpace(world,slice);
    float2 uv=p.xy*float2(.5,-.5)+.5;
    float3 coord=float3(uv,p.z);
    float3 a=ddx(coord),b=ddy(coord);
    float det=a.x*b.y-b.x*a.y;
    float2 gradient=0;
    if(abs(det)>1e-12)
        gradient=clamp(float2(a.z*b.y-b.z*a.y,a.x*b.z-b.x*a.z)/det,-5,5);
    float edge=max(abs(p.x),abs(p.y));
    if(edge>=1 || p.z<0 || p.z>1) return 1;
    uint width,height,layers;
    shadowMap.GetDimensions(width,height,layers);
    float2 texel=1.0/float2(width,height);
    float bias=(outdoors?.00006:.00025)+.55*dot(texel,abs(gradient));
    float result=0;
    if(shadowSoftness==0) {
        result=shadowMap.SampleCmpLevelZero(depthCompare,float3(uv,slice),p.z-bias);
    } else {
        [unroll] for(int y=-1;y<=1;y++) {
            [unroll] for(int x=-1;x<=1;x++) {
                float2 offset=float2(x,y)*texel*shadowSoftness;
                float depth=p.z+dot(gradient,offset)-bias;
                float weight=(2-abs(x))*(2-abs(y))*.0625;
                result+=weight*shadowMap.SampleCmpLevelZero(depthCompare,float3(uv+offset,slice),depth);
            }
        }
    }
    return lerp(result,1,smoothstep(.94,1,edge));
}
