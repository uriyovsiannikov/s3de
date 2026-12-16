struct MeshVertex { float3 pos; float3 normal; float2 uv; };
StructuredBuffer<MeshVertex> vertices : register(t3);
cbuffer Batch : register(b1) { uint offset; };
float3 rotateY(float3 p,float a) {
    float s,c;
    sincos(a,s,c);
    return float3(c*p.x+s*p.z,p.y,c*p.z-s*p.x);
}
Vertex vsMain(uint v:SV_VertexID,uint i:SV_InstanceID) {
    Instance obj=objects[i+offset];
    MeshVertex input=vertices[v];
    float3 p=input.pos*obj.extent.xyz;
    float3 n=normalize(input.normal/max(obj.extent.xyz,0.00001));
    Vertex o;
    o.pos=rotateY(p,obj.posYaw.w)+obj.posYaw.xyz;
    o.worldNormal=rotateY(n,obj.posYaw.w);
    o.shadow=lightSpace(o.pos+o.worldNormal*.065);
    o.pos=mul(float4(o.pos,1),view).xyz;
    o.normal=mul(rotateY(n,obj.posYaw.w),(float3x3)view);
    o.material=float4(input.uv*obj.repeatUV,obj.layer,obj.emission);
    o.color=obj.rgb.xyz;
    // Infinite far plane, near = 0.1, vertical field of view = 90 degrees.
    o.clip=float4(o.pos.x/aspect,o.pos.y,o.pos.z-0.1,o.pos.z);
    return o;
}

float4 shadowMain(uint v:SV_VertexID,uint i:SV_InstanceID):SV_Position {
    Instance obj=objects[i+offset];
    float3 p=vertices[v].pos*obj.extent.xyz;
    return float4(lightSpace(rotateY(p,obj.posYaw.w)+obj.posYaw.xyz),1);
}
