float4 psMain(Vertex v):SV_Target {
    uint2 bits=tileMask.Load(int3(uint2(v.clip.xy)/16,0));
    float3 sum=0.075+0.18*saturate(v.normal.y);
    [unroll] for(uint j=0;j<2;j++) {
        uint b=bits[j];
        while(b) {
            uint i=firstbitlow(b)+32*j;
            b &= b-1;
            Lamp l=lights[i];
            float3 delta=l.posRadius.xyz-v.pos;
            float dist=max(length(delta),0.0001);
            float falloff=saturate(1-dist/l.posRadius.w);
            sum+=l.rgb.xyz*saturate(dot(v.normal,delta)/dist)*falloff*falloff;
        }
    }
    return float4(sqrt(saturate(sum*v.color)),1);
}
