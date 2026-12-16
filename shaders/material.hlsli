struct Detail {
    uint base,normalMap,orm,rock;
    float height,worldScale,coat,rough;
    float aniso,scatter,slope,blend;
};
StructuredBuffer<Detail> details:register(t21);
Texture2DArray<float4> hd:register(t22);
float3 tangentAxis(Vertex v) {
    float3 n=normalize(v.normal);
    float3 t=ddx(v.pos)*ddy(v.material.y)-ddy(v.pos)*ddx(v.material.y);
    t-=dot(t,n)*n;
    if(dot(t,t)<1e-12) t=cross(n,abs(n.x)<.8?float3(1,0,0):float3(0,1,0));
    return normalize(t);
}
float2 parallaxUV(Vertex v,Detail d,float3 t) {
    float2 uv=v.material.xy,dx=ddx(uv),dy=ddy(uv);
    float3 eye=normalize(-v.pos),n=normalize(v.normal);
    float3 b=cross(n,t);
    float det=dx.x*dy.y-dx.y*dy.x;
    t*=sign(det);
    b*=sign(dot(b,(ddy(v.pos)*dx.x-ddx(v.pos)*dy.x)*sign(det)));
    float facing=max(.12,dot(eye,n));
    float steps=ceil(lerp(24,8,facing));
    float2 delta=float2(dot(eye,t),dot(eye,b))*d.height/(steps*facing);
    float last=1;
    [loop] for(int i=0;i<=steps;i++) {
        float gap=1-hd.SampleGrad(wrapUV,float3(uv,d.base-1),dx,dy).a-i/steps;
        if(gap<=0) return uv+delta*saturate(-gap/max(.00001,last-gap));
        last=gap;
        uv-=delta;
    }
    return uv;
}
float3 projectMap(float3 world,float3 n,uint layer) {
    float3 w=pow(abs(n),4);
    w/=max(dot(w,1),.0001);
    return hd.Sample(wrapUV,float3(world.zy,layer-1)).rgb*w.x+
           hd.Sample(wrapUV,float3(world.xz,layer-1)).rgb*w.y+
           hd.Sample(wrapUV,float3(world.xy,layer-1)).rgb*w.z;
}
float3 detailColor(Vertex v,Detail d,float3 t) {
    float3 p=(camera+mul((float3x3)view,v.pos))*d.worldScale;
    float3 n=normalize(v.worldNormal);
    float3 rgb=albedo.Sample(wrapUV,v.material.xyz).rgb;
    if(d.base) {
        if(d.worldScale>0) rgb=projectMap(p,n,d.base);
        else rgb=hd.Sample(wrapUV,float3(v.material.xy,d.base-1)).rgb;
    }
    if(d.rock) {
        float k=smoothstep(d.slope,d.slope+max(.001,d.blend),1-abs(n.y));
        float3 rock=d.worldScale>0?projectMap(p,n,d.rock):hd.Sample(wrapUV,float3(v.material.xy,d.rock-1)).rgb;
        rgb=lerp(rgb,rock,k);
    }
    return rgb;
}
