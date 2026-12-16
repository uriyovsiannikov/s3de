#include "brdf.hlsli"
#include "probes.hlsli"
#include "contact.hlsli"
#include "terrain.hlsli"
Texture2DArray<float4> albedo : register(t4);
SamplerState wrapUV : register(s0);
#include "material.hlsli"
#include "normals.hlsli"
float4 shadeSurface(Vertex v,bool advanced) {
    uint2 bits=tileMask.Load(int3(uint2(v.clip.xy)/16,0));
    Detail d=(Detail)0;
    if(advanced) d=details[(uint)v.material.z];
    float3 t=tangentAxis(v);
    if(d.height>0 && d.worldScale==0) v.material.xy=parallaxUV(v,d,t);
    float3 encoded=detailColor(v,d,t);
    float3 base=lerp(encoded/12.92,pow(saturate((encoded+.055)/1.055),2.4),step(.04045,encoded))*v.color;
    if(outdoors && v.material.w<0 && !d.base)
        base=terrainColor(camera+mul((float3x3)view,v.pos),normalize(v.worldNormal));
    if(v.material.w< -1.5) {
        float3 biome=lerp(float3(.55,.35,.13),float3(.047,.23,.055),v.material.x);
        float3 p=camera+mul((float3x3)view,v.pos);
        float3 ground=lerp(biome,base,.54);
        base=lerp(ground,float3(.34,.24,.14),saturate(v.material.y*1.6));
        base*=.69+.48*noise2(p.xz*1.8);
    }
    [loop] for(uint decal=0;decal<projectionCount;decal++) {
        Projection p=projections[decal];
        float3 local=(camera+mul((float3x3)view,v.pos)-p.center)/p.extent;
        if(!p.bend && all(abs(local)<1)) {
            float4 texel=albedo.SampleLevel(wrapUV,float3(local.xz*.5+.5,p.layer),0);
            base=lerp(base,texel.rgb*p.tint,texel.a*p.opacity);
        }
    }
    float3 orm=v.orm>0?albedo.Sample(wrapUV,float3(v.material.xy,v.orm)).rgb:1;
    if(d.orm) orm=hd.Sample(wrapUV,float3(v.material.xy,d.orm-1)).rgb;
    float3 normal=mappedNormal(v);
    if(d.normalMap) {
        float3 map=hd.Sample(wrapUV,float3(v.material.xy,d.normalMap-1)).xyz*2-1;
        normal=normalize(t*map.x+cross(normal,t)*map.y+normal*max(.001,map.z));
    }
    Shading s=prepareSurface(normal,v.pos,saturate(base),v.surface.xy*orm.bg);
    s.t=t;
    s.extra=float4(d.coat,d.rough,d.aniso,d.scatter);
    if(debugMode==1) return float4(s.n*.5+.5,1);
    float3 sunDir=mul(normalize(sun),(float3x3)view);
    float contact=contactVisibility(v.pos,normalize(v.normal),sunDir);
    if(debugMode==8) return float4(contact.xxx,1);
    float3 sum=(.075*s.base*(1-s.metal)+.035*s.f0)*orm.r;
    if(outdoors) {
        sum*=.09+.91*saturate(sun.y*5);
        float3 n=mul((float3x3)view,s.n);
        float3 reflected=mul((float3x3)view,reflect(-s.eye,s.n));
        float3 fresnel=s.f0+(1-s.f0)*pow(1-s.nv,5);
        sum+=orm.r*(skyLight(n,5)*s.base*(1-s.metal)*.34+skyLight(reflected,5*v.surface.y)*fresnel);
    }
    if(advanced) sum+=orm.r*indirectProbe(s,camera+mul((float3x3)view,v.pos));
    if(aoStrength>0) sum*=ambientVisibility(v.clip.xy,v.pos.z);
    float sunVisibility=min(visibility(v.shadow),contact);
    if(v.foliage) {
        float back=saturate(dot(-s.n,sunDir));
        float scatter=.13+.63*back+.31*pow(saturate(dot(-s.eye,sunDir)),4);
        sum+=base*scatter*float3(.95,1,.58)*saturate(sun.y*5)*(.35+.65*sunVisibility);
    }
    sum+=directLight(s,sunDir)*sunVisibility*(outdoors?4*smoothstep(-.03,.22,normalize(sun).y)*(1-.66*clouds):1.1);
    [unroll] for(uint j=0;j<2;j++) {
        uint b=bits[j];
        while(b) {
            uint i=firstbitlow(b)+32*j;
            b &= b-1;
            Lamp l=lights[i];
            float3 delta=l.posRadius.xyz-v.pos;
            float dist=max(length(delta),0.0001);
            float falloff=saturate(1-dist/l.posRadius.w);
            sum+=directLight(s,delta/dist)*l.rgb.xyz*PI*falloff*falloff;
        }
    }
    float gloss=(1-smoothstep(.08,.47,v.surface.y*orm.g))*(.04+.76*s.metal);
    return float4(clamp(sum+max(0,v.material.w)*base,0,65504),d.scatter>0?-d.scatter:(outdoors?gloss:1));
}

float4 psMain(Vertex v):SV_Target { return shadeSurface(v,false); }
float4 psDetail(Vertex v):SV_Target { return shadeSurface(v,true); }
