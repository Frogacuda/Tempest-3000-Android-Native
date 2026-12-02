// Coupled paint/feedback integration. Restored Preview 11 rendering path.
cbuffer Params : register(b0, space3) {
  float4 clock;
  float4 neutral;
  float4 warpU;
  float4 warpV;
  float4 ripple;
  float4 view;
};
Texture2D history : register(t0, space2);
SamplerState historySampler : register(s0, space2);
Texture2D paint : register(t1, space2);
SamplerState paintSampler : register(s1, space2);
struct PSInput { float4 color:TEXCOORD0; float2 uv:TEXCOORD1; float4 position:SV_Position; };
float4 main(PSInput input):SV_Target {
  float2 historyUV=input.uv;
  if(warpU.w==2){
    float2 pixel=view.xy+input.uv*view.zw-0.5;
    float a=ripple.x+pixel.x*ripple.y,b=ripple.z+pixel.y*ripple.w+a;
    float2 indices=fmod(floor(float2(a,b)),64);indices+=float2(indices.x<0?64:0,indices.y<0?64:0);
    float2 displacement=sin(6.283185307*(indices+1)/64)*clock.x;
    historyUV=(pixel+displacement+0.5-view.xy)/view.zw;
  }
  float3 h=history.SampleLevel(historySampler,historyUV,0).rgb;
  if(warpU.w==1){const float3 n=float3(16,128,128);h=(n+(h*255-n)*warpU.x)/255;}
  if(warpV.w>0.5)h=f16tof32(f32tof16(saturate(h)));
  float2 paintUV=warpU.w==1?input.position.xy*warpV.xy:input.uv;
  float4 p=paint.SampleLevel(paintSampler,paintUV,0);
  float3 difference=h-neutral.rgb;
  h=neutral.rgb+float3(abs(difference.x)<1.0/1020?0:difference.x,
                       abs(difference.y)<1.0/1020?0:difference.y,
                       abs(difference.z)<1.0/1020?0:difference.z);
  float3 gain=clock.y;
  if(clock.z>0.5){
    float3 d=abs(round((h-neutral.rgb)*255));
    gain=max(1,trunc(d*clock.y+0.001)/max(d,1));
  }
  float uncovered=max(0,1-p.a);
  float3 a=max(0,gain*uncovered),ah=pow(a,clock.x);
  float3 q=float3(abs(a.x-1)<0.0001?clock.x:(ah.x-1)/(a.x-1),
                   abs(a.y-1)<0.0001?clock.x:(ah.y-1)/(a.y-1),
                   abs(a.z-1)<0.0001?clock.x:(ah.z-1)/(a.z-1));
  float3 b=p.rgb+uncovered*(1-gain)*neutral.rgb;
  return float4(saturate(ah*h+q*b),1);
}
