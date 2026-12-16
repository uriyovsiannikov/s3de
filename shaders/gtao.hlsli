// Integrate cos(theta - normalAngle) * sin(theta) between the eye and horizon.
float arcIntegral(float angle,float normalAngle) {
    return .25*(cos(normalAngle)-cos(2*angle-normalAngle)+2*angle*sin(normalAngle));
}
float horizonCos(int2 pixel,float3 p,float3 eye,float2 stepDir,float radius,float limit) {
    float base=cos(limit),h=base;
    [unroll] for(int i=1;i<=4;i++) {
        float t=i*.25;
        int2 delta=int2(round(stepDir*max(1,radius*t*t)));
        float3 v=reconstruct(pixel+delta)-p;
        float d2=dot(v,v);
        if(d2>1e-8) {
            float candidate=dot(eye,v)*rsqrt(d2)-.018;
            float weight=1-smoothstep(.04,1.0,d2);
            h=max(h,lerp(base,candidate,weight));
        }
    }
    return clamp(h,-1,1);
}
float groundTruthAO(int2 pixel,float3 p,float3 n) {
    float3 eye=-normalize(p);
    float radius=clamp(.5*resolution.y/p.z,3,56);
    float total=0,unoccluded=0;
    float angle=frac(dot(float2(pixel)*.5,float2(.25,.5)))*1.04719755;
    float2 axis=float2(cos(angle),sin(angle));
    [unroll] for(int i=0;i<3;i++) {
        float3 plane=normalize(cross(eye,float3(axis.x,-axis.y,0)));
        float3 tangent=cross(plane,eye);
        float2 projected=float2(dot(n,eye),dot(n,tangent));
        float weight=length(projected);
        float tilt=atan2(projected.y,max(projected.x,1e-5));
        float plus=1.57079633+tilt,minus=1.57079633-tilt;
        float a=acos(horizonCos(pixel,p,eye,axis,radius,plus));
        float b=acos(horizonCos(pixel,p,eye,-axis,radius,minus));
        total+=weight*(arcIntegral(a,tilt)+arcIntegral(b,-tilt));
        unoccluded+=weight*(arcIntegral(plus,tilt)+arcIntegral(minus,-tilt));
        axis=float2(.5*axis.x-.8660254*axis.y,.8660254*axis.x+.5*axis.y);
    }
    return unoccluded>.001?saturate(total/unoccluded):1;
}
