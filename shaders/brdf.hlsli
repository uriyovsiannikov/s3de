static const float PI=3.14159265;
struct Shading {
    float3 n,eye,base,f0;
    float metal,alpha2,nv;
};
Shading prepareSurface(float3 n,float3 pos,float3 base,float2 params) {
    Shading s;
    s.n=n;
    s.eye=normalize(-pos);
    s.base=base;
    s.metal=params.x;
    s.f0=lerp(.04,base,s.metal);
    float rough=max(.08,params.y);
    s.alpha2=rough*rough*rough*rough;
    s.nv=max(.001,dot(n,s.eye));
    return s;
}
float3 directLight(Shading s,float3 l) {
    float nl=saturate(dot(s.n,l));
    if(nl<=0) return 0;
    float3 h=normalize(l+s.eye);
    float nh=saturate(dot(s.n,h));
    float vh=saturate(dot(s.eye,h));
    float3 fresnel=s.f0+(1-s.f0)*pow(1-vh,5);
    float d=nh*nh*(s.alpha2-1)+1;
    float distribution=s.alpha2/(PI*d*d);
    // Height-correlated Smith visibility, including the 1/(4 N.V N.L) factor.
    float gv=nl*sqrt(s.nv*s.nv*(1-s.alpha2)+s.alpha2);
    float gl=s.nv*sqrt(nl*nl*(1-s.alpha2)+s.alpha2);
    float visibilityTerm=.5/max(gv+gl,.00001);
    float3 specular=fresnel*distribution*visibilityTerm;
    float3 diffuse=(1-fresnel)*(1-s.metal)*s.base/PI;
    return (diffuse+specular)*nl;
}
