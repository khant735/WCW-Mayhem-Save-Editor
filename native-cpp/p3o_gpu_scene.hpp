#pragma once
#include "p3o_render.hpp"
#include "p3o_resolution.hpp"
#include <cstddef>
#include <type_traits>

namespace mayhem {
// Vertex inputs, not a std430 struct. Attribute formats are specified in the
// Vulkan migration notes; these offsets are also covered by static assertions.
struct GpuP3OVertex {
 float x,y,z,u,v,height;
 uint32_t material;
 float shade;
};
static_assert(std::is_standard_layout_v<GpuP3OVertex>);
static_assert(sizeof(GpuP3OVertex)==32 && offsetof(GpuP3OVertex,u)==12 &&
 offsetof(GpuP3OVertex,height)==20 && offsetof(GpuP3OVertex,material)==24 &&
 offsetof(GpuP3OVertex,shade)==28);
struct GpuP3OMaterial {uint32_t offset,width,height,levels;};
static_assert(sizeof(GpuP3OMaterial)==16);
struct GpuP3OOptions {uint32_t filter,wash;float phase;uint32_t sampling;};
static_assert(sizeof(GpuP3OOptions)==16);
constexpr uint32_t gpuNoMaterial=0xffffffffu;
struct GpuP3OScene {
 std::vector<GpuP3OVertex> vertices;
 std::vector<GpuP3OMaterial> materials;
 std::vector<uint32_t> texels;
 GpuP3OOptions options{};
 bool lines=false,darkBackground=false;float bloom=0;
};
// Caller invalidates when the immutable source texture table changes.
// Animated coordinates are deliberately excluded; topology, filter and
// sampling settings must match before a cached material pack is reused.
struct GpuP3OMaterialCache {
 std::vector<ObjFace> faces;
 std::optional<WrestlerFilterRegions> regions;
 std::vector<GpuP3OMaterial> materials;
 std::vector<uint32_t> texels;
 TextureFilter filter=TextureFilter::Nearest;
 ModelSampling sampling{};
 size_t textureCount{};
 bool valid=false,skeletal=false;
 void clear(){*this={};}
};
inline bool sameGpuP3OTopology(const std::vector<ObjFace>& a,const std::vector<ObjFace>& b){
 if(a.size()!=b.size())return false;
 for(size_t i=0;i<a.size();++i)if(a[i].count!=b[i].count||a[i].textured!=b[i].textured||
  a[i].material!=b[i].material||a[i].index!=b[i].index||a[i].uv!=b[i].uv)return false;
 return true;
}
// CPU prepares projected positions and a lossless packed PTL storage buffer;
// the GPU performs rasterization, depth tests, texture sampling and effects.
// No model or texture is rewritten. A material entry exists even for a hole.
inline GpuP3OScene makeGpuP3OScene(const ObjModel& sourceModel,P3OCamera camera,ObjView view,
 const std::vector<wcw::Image>& sourceTextures={},TextureFilter filter=TextureFilter::Nearest,
 bool wash=false,double phase=0,ModelSampling sampling={},const std::vector<ModelMipChain>* cachedMips=nullptr,GpuP3OMaterialCache* cache=nullptr) {
 bool cacheHit=cache&&cache->valid&&view==ObjView::Textured&&cache->filter==filter&&cache->skeletal==sourceModel.skeletalPose&&
  cache->sampling.mip==sampling.mip&&cache->sampling.anisotropy==sampling.anisotropy&&cache->textureCount==sourceTextures.size()&&sameGpuP3OTopology(cache->faces,sourceModel.faces);
 std::optional<WrestlerFilterRegions> localRegions;
 const WrestlerFilterRegions* regions=nullptr;
 if(cacheHit){if(cache->regions)regions=&*cache->regions;}
 else if(sourceModel.skeletalPose&&view==ObjView::Textured&&filter!=TextureFilter::Nearest){
  localRegions=makeWrestlerFilterRegions(sourceModel,sourceTextures);regions=&*localRegions;cachedMips=nullptr;
 }
 const auto& model=regions?regions->model:sourceModel;
 const auto& textures=regions?regions->textures:sourceTextures;
 GpuP3OScene scene;
 scene.lines=view==ObjView::Wire;scene.darkBackground=model.previewDarkBackground;scene.bloom=model.previewBloom;
 scene.options={uint32_t(filter),uint32_t(wash&&view==ObjView::Textured),float(phase),packModelSampling(sampling)};
 if(uint32_t(filter)>2||!std::isfinite(phase))throw std::runtime_error("GPU P3O: invalid options");
 constexpr size_t maxTexels=16*1024*1024,maxVertices=4*1024*1024,maxSlots=65536;
 if(model.faces.size()>maxVertices/8||textures.size()>maxSlots)
  throw std::runtime_error("GPU P3O: scene budget exceeded");
 if(cacheHit){scene.materials=cache->materials;scene.texels=cache->texels;}
 else if(view==ObjView::Textured) {
  for(size_t slot=0;slot<textures.size();++slot) {
   const auto& t=textures[slot];
   if(!t.width||!t.height||uint64_t(t.width)*t.height!=t.pixels.size()) {
    scene.materials.push_back({});continue;
   }
   ModelMipChain generated;const ModelMipChain* chain=nullptr;
   if(sampling.mip!=MipFilter::Off){
    if(cachedMips&&slot<cachedMips->size())chain=&(*cachedMips)[slot];
    else{generated=makeModelMipChain(t);chain=&generated;}
   }
   scene.materials.push_back({uint32_t(scene.texels.size()),t.width,t.height,(1u+(chain?uint32_t(chain->size()):0u))|(regions&&regions->clamp[slot]?0x80000000u:0u)});
   auto append=[&](const wcw::Image& im){
    if(im.pixels.size()>maxTexels-scene.texels.size())throw std::runtime_error("GPU P3O: texture budget exceeded");
    for(const auto& p:im.pixels)scene.texels.push_back(uint32_t(p[0])|(uint32_t(p[1])<<8)|(uint32_t(p[2])<<16)|(uint32_t(p[3])<<24));
   };append(t);if(chain)for(const auto& im:*chain)append(im);
  }
 }
 // Nonempty buffers are valid even in wire/solid mode or without linked PTLs.
 if(scene.materials.empty())scene.materials.push_back({});
 if(scene.texels.empty())scene.texels.push_back(0);
 P3OLayout layout;layout.vertices=sourceModel.vertices;
 auto points=projectP3O(layout,camera,P3OView::Points,sourceModel.previewReference);
 double lo=points.front().z,hi=lo;
 for(const auto& p:points) {
  if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(p.z))
   throw std::runtime_error("GPU P3O: invalid projected coordinates");
  lo=std::min(lo,p.z);hi=std::max(hi,p.z);
 }
 const double range=std::max(1.,hi-lo);
 auto emit=[&](const ObjFace& f,unsigned i,uint32_t mat,float shade) {
  auto p=points[f.index[i]];
  // Vulkan positive-height viewport: NDC -1 is the top. Reverse native Z
  // (larger is nearer) to [0,1], leaving margin for a depth clear of 1.
  const float centre=regions&&mat!=gpuNoMaterial&&regions->clamp[mat]?.5f:0.f;
  scene.vertices.push_back({float(p.x/256.-1),float(p.y/256.-1),
   float(.05+.90*(hi-p.z)/range),float(f.uv[i][0])+centre,float(f.uv[i][1])+centre,
   float(sourceModel.vertices[f.index[i]][1]),mat,shade});
 };
 for(const auto& f:model.faces) {
  if(f.count!=3&&f.count!=4)throw std::runtime_error("GPU P3O: invalid face");
  for(unsigned i=0;i<f.count;++i)if(f.index[i]>=points.size())
   throw std::runtime_error("GPU P3O: invalid vertex index");
  if(scene.lines) {
   for(unsigned i=0;i<f.count;++i){emit(f,i,gpuNoMaterial,-1);emit(f,(i+1)%f.count,gpuNoMaterial,-1);}
   continue;
  }
  uint32_t mat=gpuNoMaterial;
  if(view==ObjView::Textured&&f.textured&&f.material<scene.materials.size()&&scene.materials[f.material].width)
   mat=f.material;
  for(unsigned i=1;i+1<f.count;++i) {
   const auto a=points[f.index[0]],b=points[f.index[i]],c=points[f.index[i+1]];
   double area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
   if(std::abs(area)<1e-8)continue;
   float shade=(area>0?190.f:145.f)/255.f;
   auto fi=size_t(&f-model.faces.data());if(fi<model.previewLightShade.size()&&model.previewLightShade[fi]!=0)shade=model.previewLightShade[fi];
   emit(f,0,mat,shade);emit(f,i,mat,shade);emit(f,i+1,mat,shade);
  }
 }
 if(cache&&!cacheHit&&view==ObjView::Textured){
  cache->valid=false;cache->faces=sourceModel.faces;cache->regions=std::move(localRegions);cache->filter=filter;cache->sampling=sampling;
  cache->textureCount=sourceTextures.size();cache->skeletal=sourceModel.skeletalPose;cache->materials=scene.materials;cache->texels=scene.texels;cache->valid=true;
 }
 return scene;
}
}
