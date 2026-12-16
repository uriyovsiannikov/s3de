struct LineVertex { float3 pos,color; uint screen; };
StructuredBuffer<LineVertex> lines : register(t11);
struct LinePoint { float4 clip:SV_Position; float3 color:COLOR; };
LinePoint lineVS(uint id:SV_VertexID) {
    LineVertex v=lines[id];
    LinePoint o;
    float3 p=mul(float4(v.pos,1),view).xyz;
    o.clip=float4(p.x/aspect,p.y,p.z-.1,p.z);
    if(v.screen) o.clip=float4(v.pos.xy/resolution*float2(2,-2)+float2(-1,1),0,1);
    o.color=v.color;
    return o;
}
float4 linePS(LinePoint v):SV_Target { return float4(v.color,1); }
