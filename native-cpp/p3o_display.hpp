#pragma once
#include "p3o_resolution.hpp"
#include "texture_core.hpp"

namespace mayhem {
// Integrate the source pixel footprint during minification (including fractional
// edge pixels); use bilinear sample centres during magnification.
inline wcw::Image resolvePreviewImage(const wcw::Image& src,RenderSize size){
 if(!src.width||!src.height||!size.w||!size.h)throw std::runtime_error("Empty preview resolve");
 if(size==RenderSize{src.width,src.height})return src;
 wcw::Image out{size.w,size.h,std::vector<wcw::Pixel>(size.pixels())};
 const double sx=double(src.width)/size.w,sy=double(src.height)/size.h;
 for(unsigned y=0;y<size.h;y++)for(unsigned x=0;x<size.w;x++){
  double loX=x*sx,hiX=(x+1)*sx,loY=y*sy,hiY=(y+1)*sy;
  if(sx<1){loX=(x+.5)*sx-.5;hiX=loX+1;}
  if(sy<1){loY=(y+.5)*sy-.5;hiY=loY+1;}
  double sum[4]{},total=0;
  for(int j=int(std::floor(loY));j<int(std::ceil(hiY));j++)for(int i=int(std::floor(loX));i<int(std::ceil(hiX));i++){
   double weight=(std::min(hiX,i+1.)-std::max(loX,double(i)))*(std::min(hiY,j+1.)-std::max(loY,double(j)));
   const auto& p=src.pixels[size_t(std::clamp(j,0,int(src.height)-1))*src.width+std::clamp(i,0,int(src.width)-1)];
   total+=weight;for(int k=0;k<4;k++)sum[k]+=p[k]*weight;
  }
  auto& p=out.pixels[size_t(y)*size.w+x];for(int k=0;k<4;k++)p[k]=uint8_t(std::clamp(std::lround(sum[k]/total),0l,255l));
 }
 return out;
}
inline void previewFxaa(wcw::Image& image){
 if(image.width<3||image.height<3)return;
 const auto source=image.pixels;
 auto tap=[&](int x,int y)->const wcw::Pixel&{return source[size_t(std::clamp(y,0,int(image.height)-1))*image.width+std::clamp(x,0,int(image.width)-1)];};
 auto lum=[](const wcw::Pixel& p){return .299*p[0]+.587*p[1]+.114*p[2];};
 auto sample=[&](double x,double y,int k){int i=int(std::floor(x)),j=int(std::floor(y));double u=x-i,v=y-j;return (1-v)*((1-u)*tap(i,j)[k]+u*tap(i+1,j)[k])+v*((1-u)*tap(i,j+1)[k]+u*tap(i+1,j+1)[k]);};
 for(int y=0;y<int(image.height);y++)for(int x=0;x<int(image.width);x++){
  double nw=lum(tap(x-1,y-1)),ne=lum(tap(x+1,y-1)),sw=lum(tap(x-1,y+1)),se=lum(tap(x+1,y+1)),m=lum(tap(x,y));
  double lo=std::min({nw,ne,sw,se,m}),hi=std::max({nw,ne,sw,se,m});if(hi-lo<std::max(8.,hi*.125))continue;
  double dx=-(nw+ne-sw-se),dy=nw+sw-ne-se,den=std::min(std::abs(dx),std::abs(dy))+std::max((nw+ne+sw+se)*.03125,2.);
  dx=std::clamp(dx/den,-8.,8.);dy=std::clamp(dy/den,-8.,8.);
  wcw::Pixel a{},b{};for(int k=0;k<4;k++){double v=(sample(x-dx/6,y-dy/6,k)+sample(x+dx/6,y+dy/6,k))*.5;a[k]=uint8_t(std::lround(v));b[k]=uint8_t(std::lround(v*.5+(sample(x-dx*.5,y-dy*.5,k)+sample(x+dx*.5,y+dy*.5,k))*.25));}
  image.pixels[size_t(y)*image.width+x]=(lum(b)<lo||lum(b)>hi)?a:b;
 }
}
// Matching LDR bright-pass halo: black inputs remain exactly black.
inline void previewBloom(wcw::Image& image,float strength){
 if(!(strength>0)||!image.width||!image.height)return;
 const auto source=image.pixels;
 for(int y=0;y<int(image.height);++y)for(int x=0;x<int(image.width);++x){
  double gain[3]{};for(int j=-1;j<=1;++j)for(int i=-1;i<=1;++i){if(!i&&!j)continue;
   const auto& p=source[size_t(std::clamp(y+j*3,0,int(image.height)-1))*image.width+std::clamp(x+i*3,0,int(image.width)-1)];
   double m=std::max({p[0],p[1],p[2]})/255.,v=std::clamp((m-.55)/.45,0.,1.);v=v*v*(3-2*v)*m;
   for(int k=0;k<3;++k)gain[k]+=p[k]*v;
  }
  auto& p=image.pixels[size_t(y)*image.width+x];for(int k=0;k<3;++k)p[k]=uint8_t(std::clamp(std::lround(p[k]+gain[k]*strength/8.),0l,255l));
 }
}
}
