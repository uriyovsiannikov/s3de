Texture2D<float4> mist : register(t20);

float volumeDepth(int2 pixel,bool displaced) {
    float z=.1/max(.000001,1-depthTex.Load(int3(pixel,0)));
    float3 ray=worldRay((pixel+.5)/resolution);
    if(waterEnabled && ray.y<-.00001 && camera.y>waterLevel)
        z=min(z,displaced?lakeDepth(ray):(waterLevel-camera.y)/ray.y);
    return z;
}
float volumeShadow(float3 p,float distance) {
    uint slice=distance<30?0:distance<105?1:2;
    float3 q=lightSpace(p,slice);
    if(any(abs(q.xy)>1)) return 1;
    return shadowMap.SampleCmpLevelZero(depthCompare,float3(q.xy*float2(.5,-.5)+.5,slice),q.z-.00008);
}
float4 volumePS(Screen s):SV_Target {
    int2 pixel=int2(s.pos.xy)*2;
    float3 ray=worldRay((pixel+.5)/resolution);
    float3 dir=normalize(ray);
    float len=min(500,volumeDepth(pixel,true)*length(ray));
    float3 light=normalize(sun);
    float mu=dot(dir,light);
    float g=.63;
    float phase=(1-g*g)/pow(max(.01,1+g*g-2*g*mu),1.5);
    float daylight=smoothstep(-.02,.16,light.y)*(1-.83*clouds);
    float3 tint=lerp(float3(1,.38,.12),float3(1,.89,.73),smoothstep(.02,.53,light.y));
    float3 direct=tint*daylight*scattering*(.12+.135*phase);
    float3 ambient=skyLight(normalize(float3(dir.x,.24,dir.z)),2)*.61;
    float offset=frac(52.982*.01+52.982*frac(dot(s.pos.xy,float2(.06711,.00584)))+
                      (taaEnabled?sequence%8*.618:0));
    float3 viewRay=mul(dir,(float3x3)view);
    uint activeLights=0;
    [loop] for(uint j=0;j<min(8u,lightCount);j++) {
        float4 lamp=lights[j].posRadius;
        float3 nearest=viewRay*clamp(dot(viewRay,lamp.xyz),0,len);
        float3 delta=lamp.xyz-nearest;
        if(dot(delta,delta)<=lamp.w*lamp.w+.001) activeLights|=1u<<j;
    }
    float trans=1,previous=0;
    float3 radiance=0;
    [loop] for(int i=1;i<=20;i++) {
        float end=len*i*i/400;
        float t=lerp(previous,end,offset);
        float3 p=camera+dir*t;
        float densityAtPoint=fogDensity*exp(-max(0,p.y-waterLevel)*.032);
        float absorb=1-exp(-densityAtPoint*(end-previous));
        float3 incoming=ambient+direct*volumeShadow(p,t);
        float3 viewPos=viewRay*t;
        uint remaining=activeLights;
        [loop] while(remaining) {
            uint j=firstbitlow(remaining);
            remaining&=remaining-1;
            float3 v=lights[j].posRadius.xyz-viewPos;
            float radius=lights[j].posRadius.w;
            float fade=saturate(1-dot(v,v)/max(.001,radius*radius));
            incoming+=scattering*lights[j].rgb.xyz*fade*fade/(1+dot(v,v));
        }
        radiance+=trans*absorb*incoming;
        trans*=1-absorb;
        previous=end;
        if(trans<.005) break;
    }
    return float4(radiance,trans);
}
float3 applyVolume(float3 color,float z,float2 pixel) {
    float2 uv=(pixel-.5)*.5;
    int2 base=int2(floor(uv));
    float4 value=0;
    float total=0;
    [unroll] for(int i=0;i<4;i++) {
        int2 d=int2(i&1,i>>1);
        int2 coord=clamp(base+d,0,(int2(resolution)-1)>>1);
        float depth=volumeDepth(coord*2,false);
        float2 blend=lerp(1-frac(uv),frac(uv),float2(d));
        float weight=blend.x*blend.y/(1+abs(depth-z)*12/max(.5,z));
        value+=mist.Load(int3(coord,0))*weight;
        total+=weight;
    }
    return (color*value.a+value.rgb)/max(total,1e-6);
}
