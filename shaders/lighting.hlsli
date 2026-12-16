Texture2DArray<float4> albedo : register(t4);
SamplerState wrapUV : register(s0);
float4 psMain(Vertex v):SV_Target {
    uint2 bits=tileMask.Load(int3(uint2(v.clip.xy)/16,0));
    float diffuse=saturate(dot(normalize(v.worldNormal),normalize(sun)));
    float3 sum=0.075+0.32*diffuse*visibility(v.shadow);
    [unroll] for(uint j=0;j<2;j++) {
        uint b=bits[j];
        while(b) {
            uint i=firstbitlow(b)+32*j;
            b &= b-1;
            Lamp l=lights[i];
            float3 delta=l.posRadius.xyz-v.pos;
            float dist=max(length(delta),0.0001);
            float falloff=saturate(1-dist/l.posRadius.w);
            sum+=l.rgb.xyz*saturate(dot(normalize(v.normal),delta)/dist)*falloff*falloff;
        }
    }
    float3 base=albedo.Sample(wrapUV,v.material.xyz).rgb*v.color;
    return float4(sqrt(saturate((sum+v.material.w)*base)),1);
}
