#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <string>

namespace mayhem {
struct RenderSize {
 unsigned w=1,h=1;
 bool operator==(const RenderSize&)const=default;
 uint64_t pixels()const{return uint64_t(w)*h;}
 std::string label()const{return std::to_string(w)+" x "+std::to_string(h);}
};
inline constexpr unsigned maxRenderDimension=16384;
inline constexpr std::array<unsigned,11> resolutionHeights{240,360,480,720,1080,1440,2160,3240,4320,6480,8640};
inline constexpr std::array<const char*,11> resolutionLabels{"240p","360p","480p","720p","1080p","1440p","4K","6K","8K","12K","16K"};
inline constexpr std::array<unsigned,7> supersampleHalves{2,3,4,5,6,7,8};
inline RenderSize fitRenderSize(RenderSize bounds,RenderSize aspect){
 if(!bounds.w||!bounds.h||!aspect.w||!aspect.h)throw std::runtime_error("Invalid viewport/aspect");
 if(uint64_t(bounds.w)*aspect.h>=uint64_t(bounds.h)*aspect.w)
  return {std::max(1u,unsigned((uint64_t(bounds.h)*aspect.w+aspect.h/2)/aspect.h)),bounds.h};
 return {bounds.w,std::max(1u,unsigned((uint64_t(bounds.w)*aspect.h+aspect.w/2)/aspect.w))};
}
inline RenderSize scaleRenderSize(RenderSize s,double factor){
 return {std::max(1u,unsigned(std::floor(s.w*factor+.5))),std::max(1u,unsigned(std::floor(s.h*factor+.5)))};
}
struct RenderPlan {
 RenderSize base,requested,internal,output;
 unsigned samples=1;
 bool fxaa=false,limited=false;
};
inline uint64_t targetBytes(RenderSize s,unsigned samples){
 // Colour + 32-bit depth; a separate single-sample colour resolve for MSAA.
 return s.pixels()*(8ull*samples+(samples>1?4:0));
}
inline RenderPlan planRender(RenderSize panel,RenderSize aspect,unsigned presetHeight,RenderSize custom,unsigned ssHalf,unsigned samples,bool fxaa){
 if(!panel.w||!panel.h||!aspect.w||!aspect.h||ssHalf<2||ssHalf>8||(samples!=1&&samples!=2&&samples!=4&&samples!=8))
  throw std::runtime_error("Invalid render settings");
 RenderPlan p;
 p.output=fitRenderSize(panel,aspect);
 if(custom.w&&custom.h){p.base=custom;p.output=fitRenderSize(panel,custom);}
 else if(presetHeight){p.base={std::max(1u,unsigned((uint64_t(presetHeight)*aspect.w+aspect.h/2)/aspect.h)),presetHeight};}
 else p.base=p.output;
 if(p.base.w>maxRenderDimension||p.base.h>maxRenderDimension){if(custom.w&&custom.h)throw std::runtime_error("Custom resolution exceeds 16K limit");p.base=fitRenderSize({maxRenderDimension,maxRenderDimension},p.base);}
 p.requested=scaleRenderSize(p.base,ssHalf/2.);
 p.internal=p.requested;p.samples=samples;p.fxaa=fxaa;
 return p;
}
// A conservative allocation budget, not a claim of actual GPU memory use.
// Never silently reduce samples/resolution: callers display the resulting plan.
inline RenderPlan constrainRender(RenderPlan p,RenderSize maxSize,uint64_t bytes,unsigned supportedSamples){
 maxSize.w=std::min(maxSize.w,maxRenderDimension);maxSize.h=std::min(maxSize.h,maxRenderDimension);
 if(!maxSize.w||!maxSize.h||bytes<8)throw std::runtime_error("Render target unavailable");
 while(p.samples>1&&(!(supportedSamples&p.samples)||targetBytes(p.internal,p.samples)>bytes))p.samples/=2;
 auto factor=std::min({1.,double(maxSize.w)/p.internal.w,double(maxSize.h)/p.internal.h,
                       std::sqrt(double(bytes)/targetBytes(p.internal,p.samples))});
 if(factor<1.)p.internal={std::max(1u,unsigned(std::floor(p.internal.w*factor))),std::max(1u,unsigned(std::floor(p.internal.h*factor)))};
 p.limited=p.internal!=p.requested;
 return p;
}
inline constexpr uint64_t defaultGpuTargetBudget=2ull*1024*1024*1024;
inline constexpr uint64_t softwareTargetBudget=8ull*33554432; // 32 Mi pixels, existing CPU raster budget
struct RenderDisplayOptions {uint32_t filter=0,fxaa=0;float unused=0;uint32_t unused2=0;};
static_assert(sizeof(RenderDisplayOptions)==16);
}
