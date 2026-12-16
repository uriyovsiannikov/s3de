struct Placement { float3 pos; float size; float3 color; float yaw; };
StructuredBuffer<Placement> placements:register(t13);
struct ClusterBound { float4 sphere; float3 anchor; float error,parent; };
StructuredBuffer<ClusterBound> bounds:register(t14);
StructuredBuffer<MeshVertex> patches:register(t15);
StructuredBuffer<uint> clusterIDs:register(t16);

float3 turn(float3 p,float yaw) {
    float s,c;
    sincos(yaw,s,c);
    return float3(p.x*c+p.z*s,p.y,p.z*c-p.x*s);
}
bool isFoliage() { return outdoors && (compact & 0x80000000u)!=0; }
float3 patchPosition(Placement p,MeshVertex v) {
    float3 pos=p.pos+turn(v.pos,p.yaw)*p.size;
    if(isFoliage()) {
        float phase=dot(p.pos.xz,float2(.57,.34))-clockTime*1.95;
        float gust=.58*sin(phase)+.27*sin(phase*1.87+clockTime*.73)+.15*sin(p.yaw+clockTime*4);
        float bend=saturate(v.uv.y)*wind*gust;
        pos.xz+=float2(.85,.38)*bend;
        pos.y-=bend*bend*.23;
    }
    return pos;
}
bool selected(Placement obj,ClusterBound node) {
    if(node.parent==0 && node.error==0) return true;
    float3 anchor=obj.pos+turn(node.anchor,obj.yaw)*obj.size;
    float z=max(.1,mul(float4(anchor,1),view).z);
    float projected=.5*resolution.y*obj.size/z;
    return node.error*projected<=1 && (node.parent==0 || node.parent*projected>1);
}
#if COMPUTE
bool visibleSphere(Placement obj,float4 sphere) {
    float3 world=obj.pos+turn(sphere.xyz,obj.yaw)*obj.size;
    float radius=sphere.w*obj.size+(isFoliage()?wind*1.05:0);
    bool visible=true;
    if((compact & 0x40000000u)!=0) {
        float3 p=lightSpace(world,useHiZ);
        float extent=useHiZ==0?32:useHiZ==1?112:448;
        visible=max(abs(p.x),abs(p.y))<=1+radius/extent;
    } else {
        float3 c=mul(float4(world,1),view).xyz;
        visible=c.z+radius>=.1 && abs(c.y)<=c.z+1.414214*radius &&
                abs(c.x)<=aspect*c.z+sqrt(1+aspect*aspect)*radius;
        if(visible && useHiZ) visible=!hidden(c,radius);
    }
    return visible;
}
[numthreads(64,1,1)]
void meshletCS(uint id:SV_DispatchThreadID) {
    if(id>=batchSize) return;
    uint stride=offset<8?1:8;
    uint groups=(offset+stride-1)/stride;
    uint instance=id/groups;
    Placement obj=placements[instance];
    uint group=id%groups;
    if(stride==8 && !visibleSphere(obj,bounds[offset+group].sphere)) return;
    [loop] for(uint j=group*stride;j<min(offset,(group+1)*stride);j++) {
        ClusterBound node=bounds[j];
        if(!selected(obj,node) || !visibleSphere(obj,node.sphere)) continue;
        uint slot;
        args.InterlockedAdd(4,1,slot);
        survivors[slot]=instance*offset+j;
    }
}
#endif
Vertex patchVS(uint v:SV_VertexID,uint i:SV_InstanceID) {
    uint id=clusterIDs[i];
    Placement p=placements[id/offset];
    MeshVertex input=patches[(id%offset)*(compact & 0x3fffffffu)+v];
    float3 world=patchPosition(p,input);
    Vertex o=(Vertex)0;
    o.worldNormal=turn(input.normal,p.yaw);
    if(isFoliage()) {
        o.worldNormal=normalize(o.worldNormal+float3(0,.57,0));
        o.foliage=1;
    }
    o.shadow=(world+o.worldNormal*.012);
    o.pos=mul(float4(world,1),view).xyz;
    o.normal=mul(o.worldNormal,(float3x3)view);
    o.surface=float4(0,.84,0,0);
    o.color=p.color*(input.uv.x>0?input.uv.x:1);
    o.clip=float4(o.pos.x/aspect,o.pos.y,o.pos.z-.1,o.pos.z);
    o.clip.xy+=jitter.xy*float2(2,-2)/resolution*o.clip.w;
    return o;
}
float4 patchShadow(uint v:SV_VertexID,uint instance:SV_InstanceID):SV_Position {
    bool filtered=(compact & 0x40000000u)!=0;
    uint id=filtered?clusterIDs[instance]:instance;
    Placement p=placements[id/offset];
    if(!filtered && !selected(p,bounds[id%offset])) return float4(0,0,-1,1);
    MeshVertex input=patches[(id%offset)*(compact & 0x3fffffffu)+v];
    return float4(lightSpace(patchPosition(p,input),useHiZ),1);
}
