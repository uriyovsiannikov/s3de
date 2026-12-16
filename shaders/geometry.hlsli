float3 rotateY(float3 p,float a) {
    float s,c;
    sincos(a,s,c);
    return float3(c*p.x+s*p.z,p.y,c*p.z-s*p.x);
}
Vertex vsMain(uint v:SV_VertexID,uint i:SV_InstanceID) {
    Instance obj=objects[i];
    uint face=v/6;
    float3 n=float3(face/2==0,face/2==1,face/2==2)*(face%2 ? 1.0 : -1.0);
    uint k=v%6;
    float x=(k==1 || k==2 || k==4) ? 1 : -1;
    float y=(k==2 || k==4 || k==5) ? 1 : -1;
    float3 tangent=abs(n.yzx);
    float3 p=(n+x*tangent+y*cross(n,tangent))*obj.extent.xyz;
    Vertex o;
    o.pos=rotateY(p,obj.posYaw.w)+obj.posYaw.xyz;
    o.pos=mul(float4(o.pos,1),view).xyz;
    o.normal=mul(rotateY(n,obj.posYaw.w),(float3x3)view);
    o.color=obj.rgb.xyz;
    // Infinite far plane, near = 0.1, vertical field of view = 90 degrees.
    o.clip=float4(o.pos.x/aspect,o.pos.y,o.pos.z-0.1,o.pos.z);
    return o;
}
