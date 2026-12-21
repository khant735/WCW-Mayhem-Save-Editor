#pragma once
// Bounded compatibility reader for dotGrx's 2021 P3O-to-OBJ experiment.
// Experimental: polygon/material semantics and PS1 texture-page mapping have
// NOT been verified against WCW Mayhem retail/prototype gameplay.
#include "p3o_preview.hpp"
#include <array>
#include <cmath>
#include <limits>
#include <sstream>
namespace mayhem {
struct DotGrxFace {
 std::array<uint32_t,4> index{};
 std::array<std::array<double,2>,4> uv{};
};
struct DotGrxModel {
 std::vector<std::array<int16_t,3>> vertices;
 std::vector<DotGrxFace> faces;
 unsigned textureCount=0;
};
inline DotGrxModel decodeDotGrxP3O(std::span<const uint8_t> d) {
 auto check=[](bool valid,const char* message){if(!valid)throw std::runtime_error(message);};
 check(d.size()>=44&&p3o_u16(d,0)==0x0163,"dotGrx: unsupported header");
 auto rd16=[&](size_t p){return p3o_u16(d,p);};
 auto rd32=[&](size_t p){return uint32_t(rd16(p))|(uint32_t(rd16(p+2))<<16);};
 auto signed16=[&](size_t p){return int16_t(rd16(p));};
 const unsigned objects=rd16(2),vertices=rd16(6),vertexOffset=rd16(8),uvOffset=rd16(12);
 check(objects&&objects<=256&&vertices&&vertices<=20000,"dotGrx: unreasonable object/vertex count");
 check(vertexOffset>=36&&size_t(vertexOffset)+size_t(vertices)*8<=d.size(),"dotGrx: vertex region outside file");
 size_t cursor=22;
 check(cursor+4<=d.size(),"dotGrx: missing texture-header run");
 const auto repeated=rd32(cursor);
 unsigned runs=0;
 while(cursor+4<=d.size()&&rd32(cursor)==repeated) {
  cursor+=4;
  check(++runs<=4096,"dotGrx: excessive repeating texture header");
 }
 check(cursor+2+size_t(objects)*10+6<=d.size(),"dotGrx: object directory truncated");
 DotGrxModel out;
 out.textureCount=(unsigned(d[cursor])<<8)|d[cursor+1];cursor+=2;
 for(unsigned i=0;i<objects;++i){
  unsigned count=rd16(cursor),offset=rd16(cursor+4);
  check(count<=vertices&&size_t(offset)+size_t(count)*8<=d.size(),"dotGrx: object coordinates outside file");
  cursor+=10;
 }
 cursor+=2;
 unsigned faces=rd16(cursor),faceOffset=rd16(cursor+2);
 check(faces&&faces<=10000,"dotGrx: unreasonable face count");
 check(size_t(faceOffset)+size_t(faces)*8<=d.size(),"dotGrx: face index region outside file");
 check(size_t(uvOffset)+size_t(faces)*52<=d.size(),"dotGrx: UV region outside file");
 out.vertices.reserve(vertices);
 for(unsigned i=0;i<vertices;++i){
  size_t v=size_t(vertexOffset)+i*8;
  out.vertices.push_back({signed16(v),signed16(v+2),signed16(v+4)});
 }
 out.faces.reserve(faces);
 for(unsigned i=0;i<faces;++i){
  DotGrxFace f;
  size_t p=size_t(faceOffset)+i*8;
  std::array<uint32_t,4> src{};
  for(unsigned j=0;j<4;++j){
   unsigned v=rd16(p+2*j);
   check(v%4==0&&v/4<vertices,"dotGrx: invalid 4-byte face index");
   src[j]=v/4;
  }
  // dotGrx's observed quad winding was C, A, B, D.
  f.index={src[2],src[0],src[1],src[3]};
  for(unsigned j=0;j<4;++j)for(unsigned k=0;k<j;++k)
   check(f.index[j]!=f.index[k],"dotGrx: degenerate quad");
  const size_t uv=size_t(uvOffset)+size_t(i)*52;
  std::array<std::array<double,2>,4> coords{};
  for(unsigned j=0;j<4;++j){
   size_t at=uv+12+j*12;
   coords[j]={-double(d[at])/64.0,-double(d[at+1])/64.0};
  }
  f.uv={coords[2],coords[0],coords[1],coords[3]};
  out.faces.push_back(f);
 }
 return out;
}
inline std::string dotGrxReport(const DotGrxModel& model){
 std::ostringstream out;
 out<<"dotGrx 2021 compatibility hypothesis: "<<model.vertices.size()
    <<" coordinates; "<<model.faces.size()<<" quadrilateral faces; declared textures "
    <<model.textureCount<<". Face indices /4, C-A-B-D order, UV bytes /-64. "
    <<"Joint transforms, texture selection, page placement and material mapping unverified.";
 return out.str();
}
inline wcw::Image renderDotGrxP3O(const DotGrxModel& model,P3OCamera camera,bool wire,const wcw::Image* texture=nullptr){
 constexpr int N=512;
 wcw::Image image{N,N,std::vector<wcw::Pixel>(N*N,{24,24,24,255})};
 P3OLayout geometry;
 geometry.vertices=model.vertices;
 auto projected=projectP3O(geometry,camera,P3OView::Points);
 std::vector<double> zbuffer(size_t(N)*N,-std::numeric_limits<double>::infinity());
 size_t workload=0;
 auto orient=[](auto a,auto b,auto c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
 auto line=[&](P3OScreenPoint a,P3OScreenPoint b){
  int x=int(std::lround(a.x)),y=int(std::lround(a.y)),ex=int(std::lround(b.x)),ey=int(std::lround(b.y));
  int dx=std::abs(ex-x),sx=x<ex?1:-1,dy=-std::abs(ey-y),sy=y<ey?1:-1,err=dx+dy;
  for(unsigned steps=0;steps<8192;++steps){
   if(x>=0&&x<N&&y>=0&&y<N)image.pixels[size_t(y)*N+x]={110,205,240,255};
   if(x==ex&&y==ey)break;
   int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}
  }
 };
 auto sample=[&](double u,double v)->wcw::Pixel{
  if(!texture||!texture->width||!texture->height||texture->pixels.size()!=size_t(texture->width)*texture->height)
   return {155,175,205,255};
  // Approximation only: original tpage, CLUT selection and UV wrapping unresolved.
  u-=std::floor(u);v-=std::floor(v);
  auto x=std::min(texture->width-1,unsigned(u*texture->width));
  auto y=std::min(texture->height-1,unsigned(v*texture->height));
  return texture->pixels[size_t(y)*texture->width+x];
 };
 auto tri=[&](const DotGrxFace& f,unsigned ia,unsigned ib,unsigned ic){
  auto a=projected[f.index[ia]],b=projected[f.index[ib]],c=projected[f.index[ic]];
  double area=orient(a,b,c);if(std::abs(area)<1.e-8)return;
  int x0=std::clamp(int(std::floor(std::min({a.x,b.x,c.x}))),0,N-1);
  int x1=std::clamp(int(std::ceil(std::max({a.x,b.x,c.x}))),0,N-1);
  int y0=std::clamp(int(std::floor(std::min({a.y,b.y,c.y}))),0,N-1);
  int y1=std::clamp(int(std::ceil(std::max({a.y,b.y,c.y}))),0,N-1);
  workload+=size_t(x1-x0+1)*size_t(y1-y0+1);
  if(workload>50000000)throw std::runtime_error("dotGrx: raster budget exceeded");
  for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
   P3OScreenPoint pixel{double(x)+.5,double(y)+.5,0};
   double wa=orient(b,c,pixel)/area,wb=orient(c,a,pixel)/area,wc=1-wa-wb;
   if(wa<0||wb<0||wc<0)continue;
   size_t idx=size_t(y)*N+x;
   double z=wa*a.z+wb*b.z+wc*c.z;
   if(z<=zbuffer[idx])continue;
   auto uvA=f.uv[ia],uvB=f.uv[ib],uvC=f.uv[ic];
   auto color=sample(wa*uvA[0]+wb*uvB[0]+wc*uvC[0],
                     wa*uvA[1]+wb*uvB[1]+wc*uvC[1]);
   if(!color[3])continue;
   zbuffer[idx]=z;image.pixels[idx]=color;
  }
 };
 for(const auto& face:model.faces){
  for(auto i:face.index)if(i>=projected.size())throw std::runtime_error("dotGrx: face outside coordinates");
  if(wire){
   // Polygon perimeter in dotGrx C-A-B-D triangulation, not a strip.
   for(auto [a,b]:{std::pair{0u,1u},std::pair{1u,3u},std::pair{3u,2u},std::pair{2u,0u}})
    line(projected[face.index[a]],projected[face.index[b]]);
  }else{
   tri(face,0,1,2);tri(face,1,3,2);
  }
 }
 return image;
}
}
