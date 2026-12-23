#pragma once
#include "texture_core.hpp"
#include <algorithm>
#include <cmath>
namespace mayhem {
enum class TextureFilter { Nearest, Bilinear, Bicubic };
// Native PS1 pixel UVs: retain the existing floor convention for nearest.
// Filter around texel centres; wrap within the individual decoded TIM.
// Interpolate premultiplied RGBA so transparent texels cannot tint neighbours.
inline wcw::Pixel sampleModelTexture(const wcw::Image& t,double u,double v,TextureFilter mode,bool clampEdges=false){
 auto wrap=[&](int x,unsigned n){if(clampEdges)return unsigned(std::clamp(x,0,int(n)-1));int r=x%int(n);return unsigned(r<0?r+int(n):r);};
 auto at=[&](int x,int y){return t.pixels[size_t(wrap(y,t.height))*t.width+wrap(x,t.width)];};
 if(mode==TextureFilter::Nearest)return at(int(std::floor(u)),int(std::floor(v)));
 u-=.5;v-=.5;int x=int(std::floor(u)),y=int(std::floor(v));
 auto kernel=[&](double d){d=std::abs(d);if(mode==TextureFilter::Bilinear)return std::max(0.,1-d);
  if(d<1)return (1.5*d-2.5)*d*d+1;
  if(d<2)return ((-.5*d+2.5)*d-4)*d+2;
  return 0.;
 };
 double s[4]{};int lo=mode==TextureFilter::Bicubic?-1:0,hi=mode==TextureFilter::Bicubic?2:1;
 for(int j=lo;j<=hi;++j)for(int i=lo;i<=hi;++i){
  double w=kernel(u-x-i)*kernel(v-y-j);auto p=at(x+i,y+j);double a=p[3]/255.;
  for(int k=0;k<3;++k)s[k]+=w*a*p[k];s[3]+=w*a;
 }
 if(s[3]<=0)return {0,0,0,0};
 wcw::Pixel p{};for(int k=0;k<3;++k)p[k]=uint8_t(std::lround(std::clamp(s[k]/s[3],0.,255.)));
 p[3]=uint8_t(std::lround(255*std::clamp(s[3],0.,1.)));return p;
}
// Mipmaps are optional preview data. Keep base TIM pixels byte-identical.
enum class MipFilter : uint32_t { Off, NearestLevel, BlendLevels };
struct ModelSampling {
 MipFilter mip=MipFilter::Off;
 unsigned anisotropy=1; // 1 means off; maximum number of samples along the major axis.
};
inline bool validModelSampling(ModelSampling s) {
 return uint32_t(s.mip)<=2&&(s.anisotropy==1||s.anisotropy==2||s.anisotropy==4||s.anisotropy==8||s.anisotropy==16);
}
inline uint32_t packModelSampling(ModelSampling s) {
 if(!validModelSampling(s))throw std::runtime_error("Invalid model sampling options");
 return uint32_t(s.mip)|(s.anisotropy<<8);
}
using ModelMipChain=std::vector<wcw::Image>; // extra levels only, level zero stays in original image
inline bool validModelImage(const wcw::Image& im){return im.width&&im.height&&uint64_t(im.width)*im.height==im.pixels.size();}
inline wcw::Pixel unpremultiply(const std::array<double,4>& s,double weight){
 if(s[3]<=0||weight<=0)return {};
 wcw::Pixel p{};for(unsigned k=0;k<3;++k)p[k]=uint8_t(std::lround(std::clamp(s[k]/s[3],0.,255.)));
 p[3]=uint8_t(std::lround(std::clamp(s[3]/weight,0.,1.)*255));
 if(!p[3])return {};return p;
}
inline void accumulatePremultiplied(std::array<double,4>& s,wcw::Pixel p,double w){
 const double a=p[3]/255.;for(unsigned k=0;k<3;++k)s[k]+=w*a*p[k];s[3]+=w*a;
}
// Area-weighted reduction, including fractional edge coverage for odd sizes.
// Each level covers the complete prior image: no dropped edge pixels or
// transparent RGB bleeding. Ceil-halves produce a full chain down to 1x1.
inline ModelMipChain makeModelMipChain(const wcw::Image& base){
 ModelMipChain out;if(!validModelImage(base))return out;
 const wcw::Image* src=&base;
 while(src->width>1||src->height>1){
  unsigned w=src->width/2+src->width%2,h=src->height/2+src->height%2;
  wcw::Image next{w,h,std::vector<wcw::Pixel>(size_t(w)*h)};
  for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x){
   double x0=double(x)*src->width/w,x1=double(x+1)*src->width/w,y0=double(y)*src->height/h,y1=double(y+1)*src->height/h;
   std::array<double,4> sum{};double total=0;
   for(unsigned iy=unsigned(y0);iy<std::min(src->height,unsigned(std::ceil(y1)));++iy)
    for(unsigned ix=unsigned(x0);ix<std::min(src->width,unsigned(std::ceil(x1)));++ix){
     double weight=(std::min(x1,double(ix+1))-std::max(x0,double(ix)))*(std::min(y1,double(iy+1))-std::max(y0,double(iy)));
     accumulatePremultiplied(sum,src->pixels[size_t(iy)*src->width+ix],weight);total+=weight;
    }
   next.pixels[size_t(y)*w+x]=unpremultiply(sum,total);
  }
  out.push_back(std::move(next));src=&out.back();
 }
 return out;
}
inline std::vector<ModelMipChain> makeModelMipChains(const std::vector<wcw::Image>& textures){
 std::vector<ModelMipChain> out;out.reserve(textures.size());for(const auto& t:textures)out.push_back(makeModelMipChain(t));return out;
}
struct ModelFootprint {double axisU=1,axisV=0,span=0,lod=0;unsigned taps=1;};
// Singular values of the UV Jacobian give the major/minor axes of a pixel
// footprint. Cap hostile near-degenerate gradients before evaluating it.
inline ModelFootprint modelFootprint(double ux,double vx,double uy,double vy,ModelSampling options){
 auto finite=[](double v){return std::isfinite(v)?std::clamp(v,-65536.,65536.):0.;};
 ux=finite(ux);vx=finite(vx);uy=finite(uy);vy=finite(vy);
 double a=ux*ux+uy*uy,b=ux*vx+uy*vy,c=vx*vx+vy*vy;
 double delta=std::hypot(a-c,2*b),l=(a+c+delta)*.5;
 double major=std::sqrt(std::max(0.,l)),minor=std::sqrt(std::max(0.,(a+c-delta)*.5));
 ModelFootprint f;
 if(std::abs(b)>1e-8){double x=b,y=l-a,n=std::hypot(x,y);f.axisU=x/n;f.axisV=y/n;}
 else if(c>a){f.axisU=0;f.axisV=1;}
 f.span=std::min(major,65536.);
 f.taps=unsigned(std::clamp(std::ceil(major/std::max(1.,minor)),1.,double(options.anisotropy)));
 f.lod=options.mip==MipFilter::Off?0:std::log2(std::max({1.,minor,major/f.taps}));
 return f;
}
inline wcw::Pixel sampleModelMip(const wcw::Image& base,const ModelMipChain& chain,double u,double v,TextureFilter filter,ModelSampling options,ModelFootprint f,bool clampEdges=false){
 if(options.mip==MipFilter::Off&&options.anisotropy==1)return sampleModelTexture(base,u,v,filter,clampEdges);
 double lod=std::clamp(f.lod,0.,double(chain.size()));
 unsigned low=unsigned(options.mip==MipFilter::NearestLevel?std::floor(lod+.5):std::floor(lod));
 unsigned high=options.mip==MipFilter::BlendLevels?std::min(low+1,unsigned(chain.size())):low;
 double blend=high==low?0.:lod-low;
 auto at=[&](unsigned level,double x,double y){const auto& t=level?chain[level-1]:base;return sampleModelTexture(t,x*t.width/base.width,y*t.height/base.height,filter,clampEdges);};
 std::array<double,4> sum{};
 for(unsigned i=0;i<f.taps;++i){
  double offset=f.taps==1?0.:((i+.5)/f.taps-.5)*f.span;
  double x=u+f.axisU*offset,y=v+f.axisV*offset;
  accumulatePremultiplied(sum,at(low,x,y),1-blend);
  if(blend>0)accumulatePremultiplied(sum,at(high,x,y),blend);
 }
 return unpremultiply(sum,f.taps);
}
// Independent optional preview tint, not an emulation of game effects.
// Preserves alpha and surface contrast; never changes decoded texture data.
inline wcw::Pixel modelColourWash(wcw::Pixel p,double phase,double height){
 if(!p[3])return p;
 double luminance=(.2126*p[0]+.7152*p[1]+.0722*p[2])/255.;
 for(int i=0;i<3;++i){
  double wave=.5+.5*std::cos(phase+height*.012+i*2.094395102393195);
  double tint=(.2+.8*wave)*(.35+.65*luminance)*255;
  p[i]=uint8_t(std::lround(std::clamp(.45*p[i]+.55*tint,0.,255.)));
 }
 return p;
}
}
