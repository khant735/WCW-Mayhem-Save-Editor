#pragma once
#include "p3o_obj.hpp"
#include <utility>

namespace mayhem {
struct RingSize {
 int width=100,length=100;
 bool operator==(const RingSize&)const=default;
};
inline constexpr int ringSizeMin=0,ringSizeMax=400;
inline bool validRingSize(RingSize s){
 return s.width>=ringSizeMin&&s.width<=ringSizeMax&&s.length>=ringSizeMin&&s.length<=ringSizeMax;
}
// Accept the three native ring variants, including modified copies and
// case-insensitive filenames. For external rings, also accept ring-prefixed
// filenames (e.g. ring_custom.p3o); never classify a skeletal model as a ring.
inline bool ringSizeAsset(const std::string& name,bool external=false){
 const auto key=obj_lower(std::filesystem::path(name).filename().string());
 return key=="ring.p3o"||key=="ringhigh.p3o"||key=="ringpsx.p3o"||
  (external&&key.starts_with("ring")&&key.ends_with(".p3o"));
}
// Non-destructive model-space scale: width X, length Z, unchanged Y.
// The original bounding-box centre stays fixed (to native vertex precision).
// Retain the unscaled camera reference, otherwise auto-fit would hide changes
// in physical ring size, especially at zero or when scaling both axes equally.
inline ObjModel scaleRingPreview(ObjModel model,RingSize size){
 if(!validRingSize(size))throw std::runtime_error("Ring size must be between 0% and 400%");
 if(model.skeletalPose||model.vertices.empty())throw std::runtime_error("Ring size requires a non-empty static model");
 if(size==RingSize{})return model;
 if(model.previewReference.empty())model.previewReference=model.vertices;
 for(auto [axis,percent]:{std::pair{0,size.width},std::pair{2,size.length}}){
  if(percent==100)continue;
  auto [lo,hi]=std::minmax_element(model.vertices.begin(),model.vertices.end(),[axis](const auto& a,const auto& b){return a[axis]<b[axis];});
  const double centre=(int((*lo)[axis])+int((*hi)[axis]))*.5;
  for(auto& vertex:model.vertices){
   const long value=std::lround(centre+(vertex[axis]-centre)*percent/100.);
   if(value<-32768||value>32767)throw std::runtime_error("Ring size exceeds the signed 16-bit preview coordinate range");
   vertex[axis]=int16_t(value);
  }
 }
 return model;
}
}
