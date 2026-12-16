float3 mappedNormal(Vertex v) {
    float3 n=normalize(v.normal);
    float3 dx=ddx(v.pos),dy=ddy(v.pos);
    float2 du=ddx(v.material.xy),dv=ddy(v.material.xy);
    float det=du.x*dv.y-du.y*dv.x;
    if(v.surface.z==0 || abs(det)<1e-12) return n;
    float3 tangent=(dx*dv.y-dy*du.y)*sign(det);
    tangent-=n*dot(n,tangent);
    if(dot(tangent,tangent)<1e-20) return n;
    tangent=normalize(tangent);
    float3 bitangent=cross(n,tangent);
    float3 increasingV=(dy*du.x-dx*dv.x)*sign(det);
    if(dot(bitangent,increasingV)<0) bitangent=-bitangent;
    float3 map=albedo.SampleGrad(wrapUV,float3(v.material.xy,v.surface.z),du,dv).xyz*2-1;
    map.xy*=v.surface.w;
    return normalize(tangent*map.x+bitangent*map.y+n*max(.001,map.z));
}
