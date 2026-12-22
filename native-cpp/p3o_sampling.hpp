#pragma once
#include "texture_core.hpp"
#include <algorithm>
#include <cmath>
namespace mayhem {
enum class TextureFilter { Nearest, Bilinear, Bicubic };
// Native PS1 pixel UVs: retain the existing floor convention for nearest.
// Filter around texel centres; wrap within the individual decoded TIM.
// Interpolate premultiplied RGBA so transparent texels cannot tint neighbours.
inline wcw::Pixel sampleModelTexture(const wcw::Image& t,double u,double v,TextureFilter mode){
 auto wrap=[](int x,unsigned n){int r=x%int(n);return unsigned(r<0?r+int(n):r);};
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
