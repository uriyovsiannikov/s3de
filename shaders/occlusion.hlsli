Texture2D<float2> aoDepth : register(t8);

float3 reconstruct(int2 p) {
    p=clamp(p,0,int2(resolution)-1);
    float d=sourceImage.Load(int3(p,0)).x;
    float z=.1/max(1-d,.000002);
    float2 xy=((p+.5)/resolution*2-1)*float2(aspect,-1);
    return float3(xy,1)*z;
}
float3 derivativeAt(int2 p,float3 center,int2 offset) {
    float3 a=reconstruct(p+offset)-center,b=center-reconstruct(p-offset);
    return abs(a.z)<abs(b.z)?a:b;
}
float2 aoPS(Screen s):SV_Target {
    int2 pixel=int2(s.pos.xy)*2;
    float3 center=reconstruct(pixel);
    if(center.z>100) return float2(1,center.z);
    float3 dx=derivativeAt(pixel,center,int2(1,0));
    float3 dy=derivativeAt(pixel,center,int2(0,1));
    float3 n=cross(dx,dy);
    n*=rsqrt(max(dot(n,n),1e-16));
    float radius=clamp(.65*resolution.y/(2*center.z),2,40);
    float occ=0;
    float2 axis=float2(1,0);
    [unroll] for(int i=0;i<12;i++) {
        float2 offset=round(axis*radius*((i+1)/12.0));
        float3 delta=reconstruct(pixel+int2(offset))-center;
        float dist=max(.0001,length(delta));
        occ+=saturate(dot(n,delta)/dist-.08)*saturate(1-dist/.65);
        axis=mul(float2x2(-.73737,-.67549,.67549,-.73737),axis);
    }
    return float2(1-saturate(occ*.32),center.z);
}
float ambientVisibility(float2 pixel,float z) {
    float2 uv=(pixel-.5)*.5;
    int2 base=int2(floor(uv));
    float2 f=frac(uv);
    float weighted=0,total=0;
    [unroll] for(int j=0;j<4;j++) {
        int2 d=int2(j&1,j>>1);
        int2 coord=min(base+d,(int2(resolution)-1)>>1);
        float2 sampleAO=aoDepth.Load(int3(coord,0));
        float2 w=lerp(1-f,f,float2(d));
        float weight=w.x*w.y*saturate(1-abs(sampleAO.y-z)/max(.08,.02*z));
        weighted+=weight*sampleAO.x;
        total+=weight;
    }
    return lerp(1,total>.001?weighted/max(total,.001):1,aoStrength);
}
