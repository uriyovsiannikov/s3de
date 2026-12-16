float3 terrainColor(float3 p,float3 normal) {
    float variation=noise2(p.xz*.19)*.6+noise2(p.xz*1.2)*.4;
    float slope=1-saturate(normal.y);
    float3 grass=lerp(float3(.095,.16,.046),float3(.37,.39,.09),variation);
    float3 stone=lerp(float3(.12,.136,.145),float3(.38,.34,.29),variation);
    float3 base=lerp(grass,stone,smoothstep(.04,.31,slope+variation*.09));
    base=lerp(float3(.46,.37,.22),base,smoothstep(.1,2.4,p.y+variation));
    float snow=smoothstep(52,71,p.y-48*slope+13*variation);
    return lerp(base,float3(.85,.89,.97),snow)*(1-.32*rain);
}
