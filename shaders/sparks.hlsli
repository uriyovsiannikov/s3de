struct Spark { float3 pos; float radius; float3 color; float fade; };
StructuredBuffer<Spark> sparks : register(t12);
struct Glow { float4 clip:SV_Position; float2 uv:TEXCOORD0; float3 color:COLOR; };

Glow sparkVS(uint id:SV_VertexID,uint instance:SV_InstanceID) {
    static const float2 corners[6]={
        float2(-1,1),float2(1,1),float2(-1,-1),
        float2(-1,-1),float2(1,1),float2(1,-1)
    };
    Spark s=sparks[instance];
    float3 p=mul(float4(s.pos,1),view).xyz;
    Glow o;
    o.uv=corners[id];
    p.xy+=o.uv*s.radius;
    o.clip=float4(p.x/aspect,p.y,p.z-.1,p.z);
    o.color=s.color*s.fade;
    return o;
}
float4 sparkPS(Glow v):SV_Target {
    float a=saturate(1-dot(v.uv,v.uv));
    return float4(v.color*a*a*a,0);
}
