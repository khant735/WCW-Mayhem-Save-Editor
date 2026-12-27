#pragma once
#include "p3o_gpu_scene.hpp"
#include <cstring>
#include <d3dcompiler.h>
#include <dxgi.h>
#include <wrl/client.h>
namespace mayhem {
using Microsoft::WRL::ComPtr;
inline void dxCheck(HRESULT hr,const char* what){if(FAILED(hr))throw std::runtime_error(std::string(what)+" (HRESULT "+std::to_string(uint32_t(hr))+")");}
inline constexpr char p3oHlsl[]=R"HLSL(
cbuffer Options:register(b0) { uint filterMode; uint wash; float phase; uint sampling; };
StructuredBuffer<uint4> slots:register(t0);
StructuredBuffer<uint> rgba:register(t1);
Texture2D<float4> modelImage:register(t2);
struct VIn { float3 pos:POSITION; float2 uv:TEXCOORD0; float height:TEXCOORD1; uint material:TEXCOORD2; float shade:TEXCOORD3; };
struct VOut { float4 pos:SV_Position; float2 uv:TEXCOORD0; float height:TEXCOORD1; nointerpolation uint material:TEXCOORD2; nointerpolation float shade:TEXCOORD3; };
VOut modelVS(VIn v){VOut o;o.pos=float4(v.pos.x,-v.pos.y,v.pos.z,1);o.uv=v.uv;o.height=v.height;o.material=v.material;o.shade=v.shade;return o;}
int wrapPixel(int x,int n){return ((x%n)+n)%n;}
float4 texel(uint4 s,int2 p){bool bounded=(s.w&0x80000000u)!=0;uint x=uint(bounded?clamp(p.x,0,int(s.y)-1):wrapPixel(p.x,int(s.y))),y=uint(bounded?clamp(p.y,0,int(s.z)-1):wrapPixel(p.y,int(s.z)));uint c=rgba[s.x+y*s.y+x];return float4(c&255,(c>>8)&255,(c>>16)&255,c>>24)/255.0;}
float kernel(float x){x=abs(x);if(filterMode==1)return max(0,1-x);if(x<1)return (1.5*x-2.5)*x*x+1;if(x<2)return ((-0.5*x+2.5)*x-4)*x+2;return 0;}
float4 samplePTL(uint4 s,float2 uv){
 if(filterMode==0)return texel(s,int2(floor(uv)));
 float2 centre=uv-0.5;int2 base=int2(floor(centre));float4 acc=0;
 int lo=filterMode==2?-1:0,hi=filterMode==2?2:1;
 for(int j=lo;j<=hi;j++)for(int i=lo;i<=hi;i++){int2 p=base+int2(i,j);float4 c=texel(s,p);acc+=float4(c.rgb*c.a,c.a)*kernel(centre.x-p.x)*kernel(centre.y-p.y);}
 if(acc.a<=0)return 0;return saturate(float4(acc.rgb/acc.a,acc.a));
}
uint4 levelSlot(uint4 s,uint level){for(uint i=0;i<level;i++){s.x+=s.y*s.z;s.y=(s.y+1)/2;s.z=(s.z+1)/2;}return s;}
float4 premult(float4 c){return float4(c.rgb*c.a,c.a);}
float4 sampleFootprint(uint4 slot,float2 uv,float2 dx,float2 dy){
 uint mip=sampling&255u,cap=max(1u,(sampling>>8)&255u);
 if(mip==0&&cap==1)return samplePTL(slot,uv);
 dx=clamp(dx,-65536.0,65536.0);dy=clamp(dy,-65536.0,65536.0);
 float a=dx.x*dx.x+dy.x*dy.x,b=dx.x*dx.y+dy.x*dy.y,c=dx.y*dx.y+dy.y*dy.y;
 float delta=length(float2(a-c,2*b)),lambda=(a+c+delta)*0.5;
 float major=sqrt(max(0,lambda)),minor=sqrt(max(0,(a+c-delta)*0.5));
 float2 axis=abs(b)>1e-8?normalize(float2(b,lambda-a)):(c>a?float2(0,1):float2(1,0));
 uint taps=uint(clamp(ceil(major/max(1.0,minor)),1.0,float(cap)));
 float lod=mip==0?0:clamp(log2(max(1.0,max(minor,major/float(taps)))),0.0,float((slot.w&0x7fffffffu)-1));
 uint low=uint(floor(lod+(mip==1?0.5:0))),high=mip==2?min(low+1,(slot.w&0x7fffffffu)-1):low;
 float blend=high==low?0:lod-float(low);
 uint4 s0=levelSlot(slot,low),s1=levelSlot(slot,high);
 float2 scale0=float2(s0.yz)/float2(slot.yz),scale1=float2(s1.yz)/float2(slot.yz);
 float4 acc=0;
 [loop] for(uint i=0;i<taps;i++){
  float2 p=uv+axis*((float(i)+0.5)/float(taps)-0.5)*min(major,65536.0);
  float4 v=premult(samplePTL(s0,p*scale0));
  if(blend>0)v=lerp(v,premult(samplePTL(s1,p*scale1)),blend);
  acc+=v;
 }
 if(acc.a<=0)return 0;return saturate(float4(acc.rgb/acc.a,acc.a/float(taps)));
}
float4 modelPS(VOut v):SV_Target{
 float2 dx=ddx(v.uv),dy=ddy(v.uv);
 if(v.shade<-1.5){uint q=uint(-v.shade-2);uint d=(uint(v.pos.x)*13u+uint(v.pos.y)*29u)&63u;if(d>=((q>>18)&63u))discard;return float4(float3(q&63u,(q>>6)&63u,(q>>12)&63u)/63.0,1);}
 float3 gain=1;float baseShade=v.shade;
 if(v.shade>1.5){uint q=uint(v.shade-2);float3 vq=float3(q&127u,(q>>7)&127u,(q>>14)&127u);gain=float3(vq.x<=64?vq.x/64:exp2((vq.x-64)*14/63),vq.y<=64?vq.y/64:exp2((vq.y-64)*14/63),vq.z<=64?vq.z/64:exp2((vq.z-64)*14/63));baseShade=.65;}
 if(v.shade<0)return float4(100,205,235,255)/255.0;
 if(v.material==0xffffffffu)return float4(saturate(baseShade.xxx*gain),1);
 float4 c=sampleFootprint(slots[v.material],v.uv,dx,dy);
 if(filterMode==0&&(sampling&255u)==0&&((sampling>>8)&255u)<=1u?c.a==0:c.a<0.5)discard;
 if(wash!=0){float lum=dot(c.rgb,float3(0.2126,0.7152,0.0722));float3 wave=0.5+0.5*cos(phase+v.height*0.012+float3(0,2.0943951,4.1887902));c.rgb=saturate(lerp(c.rgb,(0.2+0.8*wave)*(0.35+0.65*lum),0.55));}
 return float4(saturate(c.rgb*gain),1);
}
struct POut {float4 pos:SV_Position;float2 uv:TEXCOORD0;};
POut displayVS(uint id:SV_VertexID){POut o;float2 p=float2((id<<1)&2,id&2);o.uv=p;o.pos=float4(p.x*2-1,1-p.y*2,0,1);return o;}
float4 tap(int2 p){uint w,h;modelImage.GetDimensions(w,h);return modelImage.Load(int3(clamp(p,int2(0,0),int2(w,h)-1),0));}
float4 sampleDisplay(float2 source,float2 span){
 if(max(span.x,span.y)>1.001){
  float2 stepSize=max(span,1.0);
  if(max(stepSize.x,stepSize.y)>7.0){
   float4 sum=0;
   [loop] for(int j=0;j<8;j++)[loop] for(int i=0;i<8;i++)sum+=tap(int2(floor(source+((float2(i,j)+0.5)/8.0-0.5)*stepSize)));
   return sum/64.0;
  }
  float2 lo=source-stepSize*0.5,hi=source+stepSize*0.5;
  int2 first=int2(floor(lo)),last=int2(ceil(hi));float4 sum=0;
  [loop] for(int j=first.y;j<last.y;j++)[loop] for(int i=first.x;i<last.x;i++){
   float2 p=float2(i,j),weight=max(0.0,min(hi,p+1.0)-max(lo,p));sum+=tap(int2(i,j))*weight.x*weight.y;
  }
  return sum/(stepSize.x*stepSize.y);
 }
 if(filterMode==0)return tap(int2(floor(source)));
 float2 centre=source-0.5;int2 base=int2(floor(centre));float4 acc=0;
 int lo=filterMode==2?-1:0,hi=filterMode==2?2:1;
 for(int j=lo;j<=hi;j++)for(int i=lo;i<=hi;i++){int2 p=base+int2(i,j);acc+=tap(p)*kernel(centre.x-p.x)*kernel(centre.y-p.y);}
 return saturate(acc);
}
float luma(float4 c){return dot(c.rgb,float3(0.299,0.587,0.114));}
float4 glow(float4 c,float2 source,float2 span){
 if(phase<=0)return c;
 float3 b=0;
 [unroll] for(int j=-1;j<=1;j++) [unroll] for(int i=-1;i<=1;i++){
  if(i==0&&j==0)continue;float3 p=tap(int2(floor(source+float2(i,j)*max(span,1.0)*3.0))).rgb;
  float m=max(max(p.r,p.g),p.b);b+=p*m*smoothstep(.55,1.,m);
 }return float4(saturate(c.rgb+b*(phase/8.0)),c.a);
}
float4 displayPS(POut v):SV_Target{
 uint w,h;modelImage.GetDimensions(w,h);float2 source=v.uv*float2(w,h);
 float2 span=abs(ddx(source))+abs(ddy(source));float4 c=sampleDisplay(source,span);
 if(wash==0)return glow(c,source,span);
 float nw=luma(sampleDisplay(source+span*float2(-1,-1),span)),ne=luma(sampleDisplay(source+span*float2(1,-1),span));
 float sw=luma(sampleDisplay(source+span*float2(-1,1),span)),se=luma(sampleDisplay(source+span*float2(1,1),span));
 float m=luma(c),lo=min(m,min(min(nw,ne),min(sw,se))),hi=max(m,max(max(nw,ne),max(sw,se)));
 if(hi-lo<max(0.0312,hi*0.125))return glow(c,source,span);
 float2 dir=float2(-(nw+ne-sw-se),nw+sw-ne-se);float reduce=max((nw+ne+sw+se)*0.03125,0.0078125);
 dir=clamp(dir/(min(abs(dir.x),abs(dir.y))+reduce),-8.0,8.0)*span;
 float4 a=0.5*(sampleDisplay(source-dir/6.0,span)+sampleDisplay(source+dir/6.0,span));
 float4 b=a*0.5+0.25*(sampleDisplay(source-dir*0.5,span)+sampleDisplay(source+dir*0.5,span));
 return glow(luma(b)<lo||luma(b)>hi?a:b,source,span);
}
)HLSL";
inline ComPtr<ID3DBlob> compileP3OHlsl(const char* entry,const char* profile){
 ComPtr<ID3DBlob> code,error;auto hr=D3DCompile(p3oHlsl,sizeof(p3oHlsl)-1,"p3o",nullptr,nullptr,entry,profile,D3DCOMPILE_ENABLE_STRICTNESS|D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&error);
 if(FAILED(hr)&&error)throw std::runtime_error(std::string(static_cast<const char*>(error->GetBufferPointer()),error->GetBufferSize()));
 dxCheck(hr,"Compile P3O HLSL");return code;
}
inline std::string dxAdapterName(IDXGIAdapter* adapter){
 DXGI_ADAPTER_DESC desc{};dxCheck(adapter->GetDesc(&desc),"Get adapter description");
 char name[256]{};WideCharToMultiByte(CP_UTF8,0,desc.Description,-1,name,sizeof(name),nullptr,nullptr);return name;
}
}
