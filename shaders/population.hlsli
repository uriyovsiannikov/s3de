struct Placement { float3 pos; float size; float3 color; float yaw; };
StructuredBuffer<Placement> placements:register(t13);
StructuredBuffer<float4> bounds:register(t14);
StructuredBuffer<MeshVertex> patches:register(t15);
StructuredBuffer<uint> clusterIDs:register(t16);

float3 turn(float3 p,float yaw) {
    float s,c;
    sincos(yaw,s,c);
    return float3(p.x*c+p.z*s,p.y,p.z*c-p.x*s);
}
#if COMPUTE
[numthreads(64,1,1)]
void meshletCS(uint id:SV_DispatchThreadID) {
    if(id>=batchSize) return;
    Placement obj=placements[id/offset];
    float4 sphere=bounds[id%offset];
    float3 c=mul(float4(obj.pos+turn(sphere.xyz,obj.yaw)*obj.size,1),view).xyz;
    float radius=sphere.w*obj.size;
    if(c.z+radius<.1 || abs(c.y)>c.z+1.414214*radius ||
       abs(c.x)>aspect*c.z+sqrt(1+aspect*aspect)*radius) return;
    if(useHiZ && hidden(c,radius)) return;
    uint slot;
    args.InterlockedAdd(4,1,slot);
    survivors[slot]=id;
}
#endif
Vertex patchVS(uint v:SV_VertexID,uint i:SV_InstanceID) {
    uint id=clusterIDs[i];
    Placement p=placements[id/offset];
    MeshVertex input=patches[(id%offset)*compact+v];
    float3 world=p.pos+turn(input.pos,p.yaw)*p.size;
    if(outdoors && p.size<1) world.x+=input.pos.y*.12*sin(clockTime*2+p.pos.x+p.pos.z*.7);
    Vertex o=(Vertex)0;
    o.worldNormal=turn(input.normal,p.yaw);
    o.shadow=(world+o.worldNormal*.012);
    o.pos=mul(float4(world,1),view).xyz;
    o.normal=mul(o.worldNormal,(float3x3)view);
    o.surface=float4(0,.84,0,0);
    o.color=p.color*(input.uv.x>0?input.uv.x:1);
    o.clip=float4(o.pos.x/aspect,o.pos.y,o.pos.z-.1,o.pos.z);
    o.clip.xy+=jitter.xy*float2(2,-2)/resolution*o.clip.w;
    return o;
}
float4 patchShadow(uint v:SV_VertexID,uint id:SV_InstanceID):SV_Position {
    Placement p=placements[id/offset];
    float3 local=patches[(id%offset)*compact+v].pos;
    if(outdoors && p.size<1) p.pos.x+=local.y*.12*sin(clockTime*2+p.pos.x+p.pos.z*.7);
    return float4(lightSpace(p.pos+turn(local,p.yaw)*p.size,useHiZ),1);
}
