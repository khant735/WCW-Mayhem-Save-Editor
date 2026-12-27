#pragma once
#include "p3o_obj.hpp"
#include "p3o_filter_regions.hpp"
#include "arena_lighting.hpp"
#include <optional>
namespace mayhem {
enum class ObjView {Wire,Solid,Textured};
// Shared decoded faces and PTL slot order with OBJ export. Orthographic,
// double-sided depth-tested rasterization, with PS1 pixel UV coordinates.
inline wcw::Image renderObjP3O(const ObjModel& sourceModel,P3OCamera camera,ObjView mode,
 const std::vector<wcw::Image>& sourceTextures={},TextureFilter filter=TextureFilter::Nearest,
 bool colourWash=false,double phase=0,ModelSampling sampling={},const std::vector<ModelMipChain>* cachedMips=nullptr,int W=512,int H=512,bool highResExport=false){
 if(!validModelSampling(sampling))throw std::runtime_error("Invalid model sampling options");
 std::optional<WrestlerFilterRegions> regions;
 if(sourceModel.skeletalPose&&mode==ObjView::Textured&&filter!=TextureFilter::Nearest){
  regions=makeWrestlerFilterRegions(sourceModel,sourceTextures);cachedMips=nullptr;
 }
 const auto& model=regions?regions->model:sourceModel;
 const auto& textures=regions?regions->textures:sourceTextures;
 std::vector<ModelMipChain> generated;
 if(mode==ObjView::Textured&&sampling.mip!=MipFilter::Off&&!cachedMips){generated=makeModelMipChains(textures);cachedMips=&generated;}
 const ModelMipChain emptyMip;
 const int limit=highResExport?16384:8192;
 if(W<1||H<1||W>limit||H>limit||size_t(W)*H>(highResExport?150994944ull:33554432ull))throw std::runtime_error("Preview resolution exceeds budget");
 uint8_t bg=model.previewDarkBackground?0:24;
 wcw::Image img{unsigned(W),unsigned(H),std::vector<wcw::Pixel>(size_t(W)*H,{bg,bg,bg,255})};
 P3OLayout layout;layout.vertices=model.vertices;
 auto points=projectP3O(layout,camera,P3OView::Points,model.previewReference);
 const double scale=std::min(W,H)/512.;
 for(auto& p:points){p.x=(p.x-256)*scale+W*.5;p.y=(p.y-256)*scale+H*.5;}
 std::vector<double> depth(size_t(W)*H,-std::numeric_limits<double>::infinity());
 size_t samples=0;
 auto line=[&](P3OScreenPoint a,P3OScreenPoint b){
  int steps=std::max(1,int(std::ceil(std::max(std::abs(b.x-a.x),std::abs(b.y-a.y)))));
  for(int i=0;i<=steps;++i){double t=double(i)/steps;
   int x=int(std::lround(a.x+(b.x-a.x)*t)),y=int(std::lround(a.y+(b.y-a.y)*t));
   if(x>=0&&y>=0&&x<W&&y<H)img.pixels[size_t(y)*W+x]={100,205,235,255};
  }
 };
 auto cross=[](P3OScreenPoint a,P3OScreenPoint b,P3OScreenPoint c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
 for(const auto& f:model.faces){
  if(f.count!=3&&f.count!=4)throw std::runtime_error("OBJ preview: invalid face");
  for(unsigned j=0;j<f.count;++j)if(f.index[j]>=points.size())throw std::runtime_error("OBJ preview: invalid index");
  if(mode==ObjView::Wire){for(unsigned j=0;j<f.count;++j)line(points[f.index[j]],points[f.index[(j+1)%f.count]]);continue;}
  const wcw::Image* tex=nullptr;
  if(mode==ObjView::Textured&&f.textured&&f.material<textures.size()){
   const auto& t=textures[f.material];if(t.width&&t.height&&t.pixels.size()==size_t(t.width)*t.height)tex=&t;
  }
  for(unsigned k=1;k+1<f.count;++k){
   auto a=points[f.index[0]],b=points[f.index[k]],c=points[f.index[k+1]];
   double area=cross(a,b,c);if(std::abs(area)<1e-8)continue;
   ModelFootprint footprint;
   const ModelMipChain* chain=&emptyMip;
   if(tex&&(sampling.mip!=MipFilter::Off||sampling.anisotropy>1)){
    double u1=double(f.uv[k][0])-f.uv[0][0],u2=double(f.uv[k+1][0])-f.uv[0][0];
    double v1=double(f.uv[k][1])-f.uv[0][1],v2=double(f.uv[k+1][1])-f.uv[0][1];
    footprint=modelFootprint((u1*(c.y-a.y)-u2*(b.y-a.y))/area,(v1*(c.y-a.y)-v2*(b.y-a.y))/area,
     ((b.x-a.x)*u2-(c.x-a.x)*u1)/area,((b.x-a.x)*v2-(c.x-a.x)*v1)/area,sampling);
    if(sampling.mip!=MipFilter::Off&&cachedMips&&f.material<cachedMips->size())chain=&(*cachedMips)[f.material];
   }
   int x0=std::clamp(int(std::floor(std::min({a.x,b.x,c.x}))),0,W-1),x1=std::clamp(int(std::ceil(std::max({a.x,b.x,c.x}))),0,W-1);
   int y0=std::clamp(int(std::floor(std::min({a.y,b.y,c.y}))),0,H-1),y1=std::clamp(int(std::ceil(std::max({a.y,b.y,c.y}))),0,H-1);
   samples+=size_t(x1-x0+1)*(y1-y0+1);
   if(samples>(highResExport?1600000000ull:400000000ull))throw std::runtime_error("OBJ preview raster budget exceeded");
   for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
    P3OScreenPoint p{double(x)+.5,double(y)+.5,0};
    double u=cross(b,c,p)/area,v=cross(c,a,p)/area,w=1-u-v;
    if(u<0||v<0||w<0)continue;
    size_t i=size_t(y)*W+x;double z=u*a.z+v*b.z+w*c.z;if(z<=depth[i])continue;
    uint8_t shade=area>0?190:145;wcw::Pixel color{shade,shade,shade,255};
    if(tex){
     double tx=u*f.uv[0][0]+v*f.uv[k][0]+w*f.uv[k+1][0];
     double ty=u*f.uv[0][1]+v*f.uv[k][1]+w*f.uv[k+1][1];
     const bool clampEdges=regions&&regions->clamp[f.material];
     // PS1 integer UV indices correspond to texel centres on filtered islands.
     color=sampleModelMip(*tex,*chain,tx+(clampEdges?.5:0),ty+(clampEdges?.5:0),filter,sampling,footprint,clampEdges);
     const bool rawNearest=filter==TextureFilter::Nearest&&sampling.mip==MipFilter::Off&&sampling.anisotropy==1;
     if(rawNearest ? !color[3] : color[3]<128)continue;
     if(colourWash)color=modelColourWash(color,phase,u*model.vertices[f.index[0]][1]+v*model.vertices[f.index[k]][1]+w*model.vertices[f.index[k+1]][1]);
     color[3]=255;
    }
    auto fi=size_t(&f-model.faces.data());float ls=fi<model.previewLightShade.size()?model.previewLightShade[fi]:0;
    if(ls<-1.5f){color=beamPixel(ls,x,y);if(!color[3])continue;}
    else if(ls>1.5f){auto gain=unpackTint(ls);auto tint=[](uint8_t c,double g){return uint8_t(std::clamp(std::lround(c*g),0l,255l));};color[0]=tint(color[0],gain.x);color[1]=tint(color[1],gain.y);color[2]=tint(color[2],gain.z);}
    depth[i]=z;img.pixels[i]=color;
   }
  }
 }
 return img;
}
}

