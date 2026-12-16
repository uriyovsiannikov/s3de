float3 worldRay(float2 uv) {
    return mul((float3x3)view,float3(((uv-jitter.xy/resolution)*2-1)*float2(aspect,-1),1));
}
float sceneDepth(float2 uv) {
    return .1/max(.000001,1-depthTex.SampleLevel(clampUV,uv,0));
}
float3 skyColor(float3 d) {
    float sunDisk=smoothstep(.99982,.99997,dot(d,normalize(sun)));
    float3 disk=float3(10,7,3)*sunDisk*saturate(sun.y*10)*(1-clouds);
    return skyLight(d,0)+disk+nightSky(d);
}
#include "reflection.hlsli"
#include "volume.hlsli"
#include "lake.hlsli"
float4 outdoorPS(Screen s):SV_Target {
    float3 ray=worldRay(s.uv);
    float depth=sceneDepth(s.uv);
    float3 dir=normalize(ray);
    float4 opaque=sourceImage.SampleLevel(clampUV,s.uv,0);
    float3 color=depth>9000?skyColor(dir):opaque.rgb;
    float3 world=camera+ray*depth;
    float3 n=normalize(cross(ddy(world),ddx(world)));
    if(reflections && depth<9000 && opaque.a>.001) {
        float3 reflected=reflect(dir,n);
        float3 light=reflectedColor(world+reflected*.08,reflected,skyLight(reflected,1));
        color=lerp(color,light,opaque.a);
    }
    if(waterEnabled && ray.y<-.00001 && camera.y>waterLevel) {
        float z=lakeDepth(ray);
        if(z<depth) {
            color=lake(ray,z,s.uv);
            depth=z;
        }
    }
    [loop] for(uint i=0;i<projectionCount;i++) {
        Projection glass=projections[i];
        if(!glass.bend) continue;
        float3 inv=sign(ray+1e-10)/max(abs(ray),1e-6);
        float3 a=(glass.center-glass.extent-camera)*inv;
        float3 b=(glass.center+glass.extent-camera)*inv;
        float3 lo=min(a,b),hi=max(a,b);
        float nearZ=max(max(lo.x,lo.y),max(lo.z,.1));
        float farZ=min(min(hi.x,hi.y),min(hi.z,depth));
        if(farZ<=nearZ) continue;
        float3 local=(camera+ray*nearZ-glass.center)/glass.extent;
        float2 offset=local.xy*glass.bend*.055;
        float2 bent=s.uv+offset;
        float3 through=sceneDepth(bent)>9000?skyColor(normalize(worldRay(bent))):
            sourceImage.SampleLevel(clampUV,bent,0).rgb;
        float3 pane=lerp(through,glass.tint,glass.opacity);
        color=lerp(color,pane,saturate((farZ-nearZ)*16));
    }
    if(fogDensity>0 && depth<9000) color=applyVolume(color,depth,s.pos.xy);
    if(rain>0) {
        float2 p=float2(s.pos.x+s.pos.y*.16,s.pos.y-clockTime*700)/float2(5,37);
        float streak=step(.93,noiseHash(floor(p)))*saturate(1-abs(frac(p.x)-.5)*12)*frac(p.y);
        color+=rain*streak*.095;
    }
    return float4(color,min(60000,depth));
}
