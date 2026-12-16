Texture2D<float> metering:register(t19);
Texture2D<float4> sourceImage : register(t6);
SamplerState clampUV : register(s2);
struct Screen { float4 pos : SV_Position; float2 uv : TEXCOORD0; };

Screen fullVS(uint id:SV_VertexID) {
    Screen o;
    o.uv=float2((id<<1)&2,id&2);
    o.pos=float4(o.uv*float2(2,-2)+float2(-1,1),0,1);
    return o;
}
float3 filmic(float3 linearRGB) {
    float3 x=clamp(linearRGB*exposure,0,256);
    return saturate(x*(2.51*x+.03)/(x*(2.43*x+.59)+.14));
}
float3 encodeSRGB(float3 c) {
    return lerp(12.92*c,1.055*pow(c,1.0/2.4)-.055,step(.0031308,c));
}
#include "bloom.hlsli"
#include "inspect.hlsli"
#include "lens.hlsli"
float4 tonePS(Screen s):SV_Target {
    float3 hdr=sourceImage.Load(int3(s.pos.xy,0)).rgb;
    if(debugMode!=0) return float4(inspect(s,hdr),1);
    if(outdoors && (blurPixels>0 || shutterFraction>0)) hdr=lensColor(s,sourceImage.Load(int3(s.pos.xy,0)));
    if(bloomStrength>0) hdr+=glow.SampleLevel(clampUV,s.uv,0).rgb*bloomStrength;
    if(autoExposure) hdr*=metering.Load(int3(0,0,0));
    return float4(encodeSRGB(filmic(hdr)),1);
}
float4 decodeBC(Screen s):SV_Target {
    float2 realSize=float2(offset,batchSize);
    float2 texel=clamp(s.uv*realSize,.5,realSize-.5);
    return sourceImage.SampleLevel(clampUV,texel/float2(compact,useHiZ),0);
}
