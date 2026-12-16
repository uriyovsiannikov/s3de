float noise3D(float3 p) {
    float z=floor(p.z),t=frac(p.z);
    float2 q=p.xy+float2(13,71)*z;
    return lerp(noise2(q),noise2(q+float2(13,71)),t*t*(3-2*t));
}
float cloudField(float3 p) {
    float profile=smoothstep(1.2,1.55,p.y)*(1-smoothstep(1.75,2.4,p.y));
    p.xz+=clockTime*float2(.009,.004);
    float field=.57*noise3D(p)+.29*noise3D(p*2.7)+.14*noise3D(p*6.2);
    return profile*saturate((field-.84+clouds*.61)*4);
}
float3 cloudLayer(float3 sky,float3 dir,float3 light) {
    if(dir.y<.02 || !clouds) return sky;
    float ds=.1/max(.08,dir.y);
    float3 start=float3(camera.x*.001,0,camera.z*.001)+dir*(1.2/dir.y);
    float3 sum=0;
    float trans=1;
    [loop] for(int i=0;i<12 && trans>.01;i++) {
        float3 p=start+dir*((i+.5)*ds);
        float mass=cloudField(p);
        if(mass<=0) continue;
        float shade=exp(-2.2*cloudField(p+.35*light)-cloudField(p+.7*light));
        float scatter=1-exp(-mass*ds*5);
        float3 tint=lerp(float3(1,.33,.13),float3(1,.97,.94),smoothstep(.01,.38,light.y));
        float3 incoming=.013+sky*.26+tint*shade*smoothstep(-.08,.32,light.y)*1.6;
        sum+=trans*scatter*incoming*(1-.55*rain);
        trans*=1-scatter;
    }
    return lerp(sky,sky*trans+sum,smoothstep(.02,.12,dir.y));
}
float3 nightSky(float3 d) {
    float night=smoothstep(.01,.23,-normalize(sun).y)*smoothstep(0,.15,d.y);
    if(!night) return 0;
    float2 p=d.xz/(1+d.y)*540;
    float seed=noiseHash(floor(p));
    float stars=step(.994,seed)*saturate(1-length(frac(p)-.5)*3)*seed;
    float3 moon=normalize(float3(.26,.41,.83));
    float3 east=normalize(cross(float3(0,1,0),moon));
    float2 uv=float2(dot(d,east),dot(d,cross(moon,east)))/.019;
    float disk=dot(uv,uv),light=0;
    if(disk<1 && dot(moon,d)>0) {
        float phase=moonPhase*6.283185;
        light=.012+.92*saturate(uv.x*sin(phase)-sqrt(1-disk)*cos(phase));
        stars=0;
    }
    return night*(1-clouds)*float3(.88,.93,1)*(stars+light);
}
