float lakeSun(float3 p,float distance) {
    uint slice=distance<30?0:distance<105?1:2;
    float3 q=lightSpace(p,slice);
    if(any(abs(q.xy)>1)) return 1;
    float2 uv=q.xy*float2(.5,-.5)+.5;
    float extent=slice==0?32:slice==1?112:448;
    float radius=clamp(.004*distance,.12,1.3)/(2*extent);
    float lit=0;
    [unroll] for(int y=-1;y<=1;y++) [unroll] for(int x=-1;x<=1;x++) {
        float2 tap=uv+float2(x,y)*radius;
        lit+=shadowMap.SampleCmpLevelZero(depthCompare,float3(tap,slice),q.z-.00008)
             *(2-abs(x))*(2-abs(y))*.0625;
    }
    return lit;
}
float3 lake(float3 ray,float z,float2 uv) {
    float3 p=camera+ray*z;
    float3 d=normalize(ray);
    float footprint=2*z/resolution.y;
    float3 wave=waveField(p.xz,footprint);
    float2 ripple=sin(p.xz*17+p.zx*8+clockTime*float2(5,-7));
    ripple*=waveHeight*(.21+rain*.65)*(1-smoothstep(.034,.18,footprint));
    float3 n=normalize(float3(-wave.y+ripple.x,1,-wave.z+ripple.y));
    float3 reflected=reflect(d,n);
    float3 light=reflectedColor(p+.035*n,reflected,skyColor(reflected));

    float column=max(0,(sceneDepth(uv)-z)*-ray.y);
    float3 bent=refract(d,n,1/1.333);
    float3 q=p+bent*min(5,column/max(.1,-bent.y));
    float2 lookup=projectView(mul(float4(q,1),view).xyz)+jitter.xy/resolution;
    float2 edge=min(lookup,1-lookup);
    float3 floorPoint=camera+worldRay(lookup)*sceneDepth(lookup);
    float weight=smoothstep(0,.06,min(edge.x,edge.y))*smoothstep(.01,.5,p.y-floorPoint.y);
    float3 clearBottom=sourceImage.SampleLevel(clampUV,uv,0).rgb;
    float3 bentBottom=sourceImage.SampleLevel(clampUV,lookup,0).rgb;
    float3 attenuation=float3(.88,.29,.23)/max(.1,-bent.y);
    float3 trans=exp(-column*attenuation);
    float3 bentTrans=exp(-max(0,p.y-floorPoint.y)*attenuation);
    float daylight=saturate(sun.y*3);
    float lit=lakeSun(p,length(ray)*z)*daylight*(1-.82*clouds);
    float3 deep=float3(.009,.109,.137)*(.055+.52*daylight+.43*lit);
    float3 body=lerp(lerp(deep,clearBottom,trans),lerp(deep,bentBottom,bentTrans),weight);
    float fresnel=.0204+.9796*pow(1-saturate(dot(-d,n)),5);
    float spec=pow(saturate(dot(reflected,normalize(sun))),lerp(640,125,rain));
    float3 color=lerp(body,light,fresnel)+lit*spec*float3(3.8,3.1,2.3);
    float foam=(1-smoothstep(.015,.23,column))*smoothstep(.2,.8,noise2(p.xz*3+clockTime*.42));
    return lerp(color,float3(.72,.86,.84)*(.07+.38*daylight+.5*lit),foam*.72);
}
