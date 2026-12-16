Texture2D<float4> skyImage:register(t17);
float noiseHash(float2 v) { return frac(sin(dot(v,float2(41.37,63.69)))*43758.54); }
float noise2(float2 p) {
    float2 b=floor(p),u=frac(p);
    u=u*u*(3-2*u);
    return lerp(lerp(noiseHash(b),noiseHash(b+float2(1,0)),u.x),
        lerp(noiseHash(b+float2(0,1)),noiseHash(b+1),u.x),u.y);
}
float3 skyLight(float3 dir,float lod) {
    float2 uv=float2(atan2(dir.x,dir.z)/6.283185+.5,.5-asin(clamp(dir.y,-1,1))/3.141593);
    return skyImage.SampleLevel(clampUV,uv,lod).rgb;
}
// Heights and distances in kilometres. Exponential molecular and aerosol densities.
float2 density(float3 p) {
    return exp(-max(0,length(p)-6371)*float2(.125,.83333));
}
float exitDistance(float3 p,float3 d) {
    float b=dot(p,d);
    return sqrt(max(0,b*b+6471*6471-dot(p,p)))-b;
}
float3 scatter(float3 dir,float3 l) {
    float3 origin=float3(0,6371.4,0);
    float stepLen=exitDistance(origin,dir)/12;
    float2 depth=0;
    float3 ray=0,mie=0;
    float3 beta=float3(.0058,.0135,.0331);
    float aerosol=.004+clouds*.009;
    [loop] for(int i=0;i<12;i++) {
        float3 p=origin+dir*((i+.5)*stepLen);
        float2 local=density(p)*stepLen;
        depth+=local;
        float ds=exitDistance(p,l)/5;
        float2 path=depth-local*.5;
        [unroll] for(int j=0;j<5;j++) path+=density(p+l*((j+.5)*ds))*ds;
        float3 trans=exp(-beta*path.x-aerosol*path.y);
        ray+=trans*local.x;
        mie+=trans*local.y;
    }
    float mu=dot(dir,l),g=.76;
    float phase=.059683*(1+mu*mu);
    float haze=.07958*(1-g*g)/pow(max(.001,1+g*g-2*g*mu),1.5);
    return 17*(phase*beta*ray+haze*aerosol*mie);
}
float4 skyPS(Screen s):SV_Target {
    float a=(s.uv.x-.5)*6.283185,b=(.5-s.uv.y)*3.141593;
    float3 d=float3(sin(a)*cos(b),sin(b),cos(a)*cos(b));
    float3 light=normalize(sun);
    float3 sky=scatter(normalize(float3(d.x,max(.015,d.y),d.z)),light);
    sky+=float3(.002,.006,.02);
    float2 p=d.xz/max(.07,d.y)*1.8+clockTime*.012;
    float cloud=noise2(p)*.55+noise2(p*2.7)*.29+noise2(p*6.2)*.16;
    float cover=smoothstep(.87-clouds*.54,1.14-clouds*.54,cloud)*smoothstep(0,.15,d.y);
    sky=lerp(sky,float3(.91,.94,1)*(.015+max(light.y,0)*1.35)*(1-.6*rain),cover);
    sky=lerp(sky,float3(.055,.067,.062)*(.1+saturate(light.y)),smoothstep(0,.23,-d.y));
    return float4(sky,1);
}
