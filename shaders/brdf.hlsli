static const float PI=3.14159265;
struct Shading {
    float3 n,eye,base,f0;
    float3 t;
    float4 extra;
    float metal,alpha2,nv;
};
Shading prepareSurface(float3 n,float3 pos,float3 base,float2 params) {
    Shading s=(Shading)0;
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
    float3 through=s.extra.w*s.base*(1-s.metal)*saturate(.35-dot(s.n,l))/PI;
    if(nl<=0) return through;
    float3 h=normalize(l+s.eye);
    float nh=saturate(dot(s.n,h));
    float vh=saturate(dot(s.eye,h));
    float3 fresnel=s.f0+(1-s.f0)*pow(1-vh,5);
    float d=nh*nh*(s.alpha2-1)+1;
    float distribution=s.alpha2/(PI*d*d);
    if(s.extra.z!=0) {
        float aspectRatio=sqrt(1-.9*abs(s.extra.z));
        float2 axes=sqrt(s.alpha2)*float2(1/aspectRatio,aspectRatio);
        if(s.extra.z<0) axes=axes.yx;
        float3 b=cross(s.n,s.t);
        float2 q=float2(dot(h,cross(b,s.n)),dot(h,b))/axes;
        float denom=dot(q,q)+nh*nh;
        distribution=1/max(.000001,PI*axes.x*axes.y*denom*denom);
    }
    // Height-correlated Smith visibility, including the 1/(4 N.V N.L) factor.
    float gv=nl*sqrt(s.nv*s.nv*(1-s.alpha2)+s.alpha2);
    float gl=s.nv*sqrt(nl*nl*(1-s.alpha2)+s.alpha2);
    float visibilityTerm=.5/max(gv+gl,.00001);
    float3 specular=fresnel*distribution*visibilityTerm;
    float3 diffuse=(1-fresnel)*(1-s.metal)*s.base/PI;
    float3 result=(diffuse+specular)*nl+through;
    if(s.extra.x>0) {
        float a2=pow(max(.1,s.extra.y),4);
        float f=s.extra.x*(.04+.96*pow(1-vh,5));
        float k=nh*nh*(a2-1)+1;
        result=result*(1-f)+f*a2*nl/(PI*k*k*4*max(.1,s.nv)*max(.1,nl));
    }
    return result;
}
