struct MeshVertex { float3 pos; float3 normal; float2 uv; };
StructuredBuffer<MeshVertex> vertices : register(t3);
cbuffer Batch : register(b1) { uint offset,batchSize,compact,useHiZ; };
StructuredBuffer<uint> visibleIDs : register(t9);
float3 worldPoint(Instance obj,float3 p) {
    return obj.origin+p.x*obj.x+p.y*obj.y+p.z*obj.z;
}
// Cofactors implement inverse transpose up to positive scale.
float3 worldNormal(Instance obj,float3 n) {
    return normalize(n.x*cross(obj.y,obj.z)+n.y*cross(obj.z,obj.x)+n.z*cross(obj.x,obj.y));
}
Vertex vsMain(uint v:SV_VertexID,uint i:SV_InstanceID) {
    Instance obj=objects[compact?visibleIDs[i]:i+offset];
    MeshVertex input=vertices[v];
    Vertex o;
    o.foliage=0;
    o.pos=worldPoint(obj,input.pos);
    o.worldNormal=worldNormal(obj,input.normal);
    float slope=1-saturate(dot(o.worldNormal,normalize(sun)));
    o.shadow=(o.pos+o.worldNormal*(.008+.06*slope));
    o.pos=mul(float4(o.pos,1),view).xyz;
    o.normal=mul(o.worldNormal,(float3x3)view);
    o.material=float4(input.uv*obj.repeatUV,obj.layer,obj.emission);
    o.surface=float4(obj.metallic,obj.roughness,obj.normalMap,obj.normalScale);
    o.orm=obj.pad;
    o.color=obj.rgb.xyz;
    // Infinite far plane, near = 0.1, vertical field of view = 90 degrees.
    o.clip=float4(o.pos.x/aspect,o.pos.y,o.pos.z-0.1,o.pos.z);
    o.clip.xy+=jitter.xy*float2(2,-2)/resolution*o.clip.w;
    return o;
}

float4 shadowMain(uint v:SV_VertexID,uint i:SV_InstanceID):SV_Position {
    Instance obj=objects[i+offset];
    return float4(lightSpace(worldPoint(obj,vertices[v].pos),useHiZ),1);
}
