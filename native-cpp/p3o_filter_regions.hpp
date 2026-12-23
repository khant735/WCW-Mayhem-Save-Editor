#pragma once
#include "p3o_obj.hpp"
#include "p3o_sampling.hpp"
#include <tuple>
namespace mayhem {
// Each UV-connected island gets an immutable, tightly cropped preview texture.
// Shared UV edges join faces before cropping (including mirrored faces).
// Never weld geometry, modify original UVs, or change static/nearest rendering.
struct WrestlerFilterRegions {
 ObjModel model;
 std::vector<wcw::Image> textures;
 std::vector<bool> clamp;
};
inline WrestlerFilterRegions makeWrestlerFilterRegions(const ObjModel& model,const std::vector<wcw::Image>& textures){
 WrestlerFilterRegions out{model,textures,std::vector<bool>(textures.size(),false)};
 const size_t n=model.faces.size();
 std::vector<size_t> parent(n);
 for(size_t i=0;i<n;++i)parent[i]=i;
 auto root=[&](size_t i){while(parent[i]!=i){parent[i]=parent[parent[i]];i=parent[i];}return i;};
 using Point=std::array<unsigned,2>;
 using Edge=std::tuple<unsigned,Point,Point>;
 std::map<Edge,size_t> edges;
 auto usable=[&](const ObjFace& f){
  return f.textured&&(f.count==3||f.count==4)&&f.material<textures.size()&&validModelImage(textures[f.material]);
 };
 for(size_t i=0;i<n;++i){
  const auto& f=model.faces[i];if(!usable(f))continue;
  for(unsigned j=0;j<f.count;++j){
   auto a=f.uv[j],b=f.uv[(j+1)%f.count];if(a==b)continue;
   if(b<a)std::swap(a,b);
   auto [it,added]=edges.emplace(Edge{f.material,a,b},i);
   if(!added)parent[root(i)]=root(it->second);
  }
 }
 struct Bounds{unsigned x0=~0u,y0=~0u,x1=0,y1=0;};
 std::map<size_t,Bounds> bounds;
 for(size_t i=0;i<n;++i){
  const auto& f=model.faces[i];if(!usable(f))continue;
  auto& b=bounds[root(i)];
  for(unsigned j=0;j<f.count;++j){
   b.x0=std::min(b.x0,f.uv[j][0]);b.x1=std::max(b.x1,f.uv[j][0]);
   b.y0=std::min(b.y0,f.uv[j][1]);b.y1=std::max(b.y1,f.uv[j][1]);
  }
 }
 std::map<size_t,unsigned> slots;
 size_t budget=0;
 for(const auto& [i,b]:bounds){
  const auto& t=textures[model.faces[i].material];
  // UVs beyond a single texture page may be intentional repeats. Leave
  // those islands on the existing sampling path rather than guessing.
  if(b.x0>=t.width||b.y0>=t.height||b.x1>t.width||b.y1>t.height)continue;
  unsigned w=std::min(b.x1,t.width-1)-b.x0+1,h=std::min(b.y1,t.height-1)-b.y0+1;
  if(size_t(w)*h>8*1024*1024-budget||out.textures.size()>=65536)continue;
  budget+=size_t(w)*h;
  wcw::Image crop{w,h,{}};crop.pixels.reserve(size_t(w)*h);
  for(unsigned y=0;y<h;++y){
   auto start=t.pixels.begin()+size_t(b.y0+y)*t.width+b.x0;
   crop.pixels.insert(crop.pixels.end(),start,start+w);
  }
  slots[i]=unsigned(out.textures.size());out.textures.push_back(std::move(crop));out.clamp.push_back(true);
 }
 for(size_t i=0;i<n;++i){
  auto it=slots.find(root(i));if(it==slots.end())continue;
  auto& f=out.model.faces[i];const auto& b=bounds.at(root(i));
  f.material=it->second;
  for(unsigned j=0;j<f.count;++j){f.uv[j][0]-=b.x0;f.uv[j][1]-=b.y0;}
 }
 return out;
}
}
