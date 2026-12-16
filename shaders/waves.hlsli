// Four deep water waves. Return elevation and its horizontal derivatives.
float3 waveField(float2 p,float footprint) {
    float4 k=float4(.83,1.63,3.8,8.2);
    float4 x=float4(.8,.25,-.6,.96),z=float4(.6,.968,.8,-.28);
    float4 phase=k*(p.x*x+p.y*z)-sqrt(9.81*k)*clockTime;
    float4 a=waveHeight*float4(.55,.28,.12,.05)*(1-smoothstep(.55,2.7,k*footprint));
    float4 slope=a*k*cos(phase);
    return float3(dot(a,sin(phase)),dot(slope,x),dot(slope,z));
}
float lakeDepth(float3 ray) {
    float z=(waterLevel-camera.y)/ray.y;
    if(waveHeight<=0) return z;
    float h=waveField(camera.xz+ray.xz*z,2*z/resolution.y).x;
    return z+h*smoothstep(.06,.32,-ray.y/length(ray))/ray.y;
}
