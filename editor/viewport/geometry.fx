cbuffer Scene : register(b0) {
    row_major float4x4 view;
    float3 eye; float ortho;
    float2 dimensions; float grid; float dpi;
};
cbuffer Shape : register(b1) {
    float3 axisX; uint code;
    float3 axisY; float emission;
    float3 axisZ; float unused;
    float3 origin; float reserved;
    float3 tint; float pad;
};
struct Vertex { float3 pos; float3 normal; float2 uv; };
StructuredBuffer<Vertex> vertices : register(t0);
struct Fragment { float4 clip:SV_Position; float3 normal:NORMAL; float z:DEPTH; };
Fragment shapeVS(uint i:SV_VertexID) {
    Vertex v=vertices[i];
    float3 world=origin+axisX*v.pos.x+axisY*v.pos.y+axisZ*v.pos.z;
    float3 p=mul(float4(world,1),view).xyz;
    Fragment o;
    float aspect=dimensions.x/dimensions.y;
    o.clip=ortho>0?float4(p.x/aspect/ortho,p.y/ortho,(p.z-.1)/50000,1)
                  :float4(p.x/aspect,p.y,p.z-.1,p.z);
    o.normal=v.normal.x*cross(axisY,axisZ)+v.normal.y*cross(axisZ,axisX)+v.normal.z*cross(axisX,axisY);
    o.z=p.z;
    return o;
}
struct Targets { float2 id:SV_Target0; float4 solid:SV_Target1; };
Targets shapePS(Fragment p) {
    Targets t;
    t.id=float2(code,p.z);
    float diffuse=saturate(dot(normalize(p.normal),normalize(float3(.45,.9,-.35))));
    t.solid=float4(sqrt(saturate(tint*(.24+.76*diffuse+emission))),1);
    return t;
}
