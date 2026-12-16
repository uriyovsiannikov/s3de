#if COMPUTE
RWByteAddressBuffer args : register(u1);
RWStructuredBuffer<uint> survivors : register(u2);

[numthreads(64,1,1)]
void filterCS(uint3 thread:SV_DispatchThreadID) {
    uint id=thread.x+thread.y*(32768*64);
    if(id>=batchSize) return;
    Instance obj=objects[offset+id];
    float3 c=mul(float4(obj.origin,1),view).xyz;
    float radius=obj.rgb.w;
    if(c.z+radius<.1 || abs(c.y)>c.z+1.414214*radius ||
       abs(c.x)>aspect*c.z+sqrt(1+aspect*aspect)*radius) return;
    if(useHiZ && hidden(c,radius)) return;
    uint slot;
    args.InterlockedAdd(4,1,slot);
    survivors[slot]=offset+id;
}
#endif
