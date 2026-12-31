#pragma once
#include "p3o_obj.hpp"
#include <cmath>
#include <optional>
#include <sstream>
#include <string_view>
namespace mayhem {
using RingRgb=std::array<uint8_t,3>;
inline constexpr RingRgb ringBlack{16,16,16},ringBlue{22,72,175},ringYellow{245,210,30},ringWhite{242,242,242},ringRed{195,25,30},ringOrange{235,110,20};
inline constexpr size_t ringParts=12;
// Corner indices follow native tbuckle1..4 (+X+Z, -X+Z, -X-Z, +X-Z).
// Rope side i connects corner i to the next clockwise corner. Level order: top/middle/bottom.
inline constexpr size_t ringPart(size_t corner,size_t level){return corner*3+level;}
struct RingColours {
 bool enabled=false;
 std::array<RingRgb,ringParts> ropes{};
 std::array<std::optional<RingRgb>,ringParts> pads{};
 RingColours(){ropes.fill(ringBlack);}
 bool operator==(const RingColours&)const=default;
};
inline RingColours ringUniform(std::array<RingRgb,3> ropes,std::array<RingRgb,4> pads){
 RingColours s;s.enabled=true;for(size_t c=0;c<4;++c)for(size_t l=0;l<3;++l){s.ropes[ringPart(c,l)]=ropes[l];s.pads[ringPart(c,l)]=pads[c];}return s;
}
struct RingPreset {const char* label;RingColours settings;};
inline const std::array<RingPreset,12>& ringPresets(){
 static const std::array<RingPreset,12> p{{
  {"Original asset (no composition)",{}},
  {"Assembled / native pads, black ropes",[]{RingColours s;s.enabled=true;return s;}()},
  {"NWA / JCP inspired: red, white, blue",ringUniform({ringRed,ringWhite,ringBlue},{ringRed,ringBlue,ringRed,ringBlue})},
  {"1989 Bash inspired: blue, white, yellow",ringUniform({ringBlue,ringWhite,ringYellow},{ringBlue,ringBlue,ringBlue,ringBlue})},
  {"1990-93 WCW: blue, black, yellow",ringUniform({ringBlue,ringBlack,ringYellow},{ringBlue,ringYellow,ringBlue,ringYellow})},
  {"1991-style: blue pads",ringUniform({ringBlue,ringBlack,ringYellow},{ringBlue,ringBlue,ringBlue,ringBlue})},
  {"1992-style: yellow pads",ringUniform({ringBlue,ringBlack,ringYellow},{ringYellow,ringYellow,ringYellow,ringYellow})},
  {"1995 Nitro inspired: black ropes, mixed pads",ringUniform({ringBlack,ringBlack,ringBlack},{ringBlue,ringYellow,ringBlue,ringYellow})},
  {"1996-style: black ropes, yellow pads",ringUniform({ringBlack,ringBlack,ringBlack},{ringYellow,ringYellow,ringYellow,ringYellow})},
  {"1998 Nitro inspired: black ropes, red pads",ringUniform({ringBlack,ringBlack,ringBlack},{ringRed,ringRed,ringRed,ringRed})},
  {"Custom: white ropes, black pads",ringUniform({ringWhite,ringWhite,ringWhite},{ringBlack,ringBlack,ringBlack,ringBlack})},
  {"Custom: red ropes, black pads",ringUniform({ringRed,ringRed,ringRed},{ringBlack,ringBlack,ringBlack,ringBlack})}
 }};return p;
}
inline uint64_t ringFingerprint(std::span<const uint8_t> data){
 uint64_t h=14695981039346656037ull;for(auto b:data)h=(h^b)*1099511628211ull;return h;
}
struct RingNativeAsset {const char* name;size_t size;uint64_t signature;};
inline constexpr std::array<RingNativeAsset,7> ringNativeAssets{{
 {"ring.p3o",3669,0x53f55e1ff3915561ull},{"ringhigh.p3o",13893,0x300e995c72398b33ull},{"ringpsx.p3o",15481,0xf176443d24157c5bull},
 {"tbuckle1.p3o",5169,0xaf8467a512179d59ull},{"tbuckle2.p3o",5169,0xf8e637b3e3c16d56ull},{"tbuckle3.p3o",5169,0x78741fee098b59edull},{"tbuckle4.p3o",5169,0x2019114ee15c9092ull}
}};
inline bool ringNativeMatches(size_t i,std::span<const uint8_t> data){return i<ringNativeAssets.size()&&data.size()==ringNativeAssets[i].size&&ringFingerprint(data)==ringNativeAssets[i].signature;}
inline int ringNativeKind(const std::string& name,std::span<const uint8_t> data){
 auto key=obj_lower(std::filesystem::path(name).filename().string());for(size_t i=0;i<3;++i)if(key==ringNativeAssets[i].name&&ringNativeMatches(i,data))return int(i);return -1;
}
struct RingMesh {ObjModel model;std::vector<wcw::Image> textures;};
struct RingAssembly : RingMesh {
 std::array<std::vector<size_t>,ringParts> padFaces{};
 std::array<std::array<double,3>,ringParts> anchors{};
};
inline size_t ringCorner(int x,int z){return x>0?(z>0?0:3):(z>0?1:2);}
inline std::optional<size_t> ringPadFace(const ObjModel& m,const ObjFace& f,bool psx){
 if(f.count!=3&&f.count!=4)return {};
 const int minXZ=psx?840:710,maxXZ=psx?957:828;
 constexpr int low[2][3]={{749,618,487},{828,665,495}},high[2][3]={{809,679,547},{889,725,555}};
 int minY=32767,maxY=-32768;std::optional<size_t> corner;
 for(unsigned j=0;j<f.count;++j){
  if(f.index[j]>=m.vertices.size())return {};
  const auto& v=m.vertices[f.index[j]];if(std::abs(int(v[0]))<minXZ||std::abs(int(v[0]))>maxXZ||std::abs(int(v[2]))<minXZ||std::abs(int(v[2]))>maxXZ)return {};
  size_t c=ringCorner(v[0],v[2]);if(corner&&*corner!=c)return {};corner=c;
  minY=std::min(minY,int(v[1]));maxY=std::max(maxY,int(v[1]));
 }
 for(size_t l=0;l<3;++l)if(minY>=low[psx][l]&&maxY<=high[psx][l])return ringPart(*corner,l);
 return {};
}
inline void ringAppendNative(RingMesh& dst,const RingMesh& src){
 size_t v=dst.model.vertices.size(),g=dst.model.groups.size(),t=dst.textures.size();
 if(v+src.model.vertices.size()>10000||t+src.textures.size()>1024)throw std::runtime_error("Ring: assembly budget exceeded");
 dst.model.vertices.insert(dst.model.vertices.end(),src.model.vertices.begin(),src.model.vertices.end());
 for(auto group:src.model.groups){group.first+=v;dst.model.groups.push_back(group);}
 for(auto f:src.model.faces){for(unsigned j=0;j<f.count;++j){if(f.index[j]>=src.model.vertices.size())throw std::runtime_error("Ring: invalid corner index");f.index[j]+=unsigned(v);}f.group+=unsigned(g);
  if(f.textured){f.material=f.material<src.textures.size()?unsigned(t)+f.material:65536;f.alternateMaterial=f.material;}
  dst.model.faces.push_back(f);
 }
 dst.textures.insert(dst.textures.end(),src.textures.begin(),src.textures.end());
}
inline RingAssembly assembleNativeRing(RingMesh ring,bool psx,const std::array<RingMesh,4>& corners={}){
 RingAssembly out;static_cast<RingMesh&>(out)=std::move(ring);
 if(!psx)for(const auto& c:corners){if(c.model.vertices.size()!=57||c.model.faces.size()!=43)throw std::runtime_error("Ring: four native corner assemblies required");ringAppendNative(out,c);}
 for(size_t i=0;i<out.model.faces.size();++i)if(auto part=ringPadFace(out.model,out.model.faces[i],psx))out.padFaces[*part].push_back(i);
 for(size_t i=0;i<ringParts;++i){
  auto expected=psx||i%3!=0?9u:10u;
  if(out.padFaces[i].size()!=expected)throw std::runtime_error("Ring: unexpected pad topology; original model retained");
  std::array<int,3> lo{32767,32767,32767},hi{-32768,-32768,-32768};
  for(auto fi:out.padFaces[i]){const auto& f=out.model.faces[fi];for(unsigned j=0;j<f.count;++j)for(unsigned a=0;a<3;++a){auto v=int(out.model.vertices[f.index[j]][a]);lo[a]=std::min(lo[a],v);hi[a]=std::max(hi[a],v);}}
  for(unsigned a=0;a<3;++a)out.anchors[i][a]=(lo[a]+hi[a])*.5;
 }
 out.model.previewReference.clear();return out;
}
inline wcw::Image ringFlat(RingRgb c){return {1,1,{{c[0],c[1],c[2],255}}};}
// Preserve pad texture detail and transparency. Only pad faces are rebound;
// the original atlas (including metal/posts) and native UVs are untouched.
inline wcw::Image ringTint(const wcw::Image& src,RingRgb colour){
 if(!src.width||!src.height||src.pixels.size()!=size_t(src.width)*src.height)return ringFlat(colour);
 auto copy=src;for(auto& p:copy.pixels){double gain=.35+.65*std::max({p[0],p[1],p[2]})/255.;for(size_t c=0;c<3;++c)p[c]=uint8_t(std::lround(colour[c]*gain));}return copy;
}
inline void ringAddRope(RingMesh& mesh,const std::array<double,3>& a,const std::array<double,3>& b,RingRgb colour){
 const double dx=b[0]-a[0],dz=b[2]-a[2],len=std::hypot(dx,dz);if(!(len>100.)||std::abs(a[1]-b[1])>5.)throw std::runtime_error("Ring: invalid rope anchors");
 constexpr unsigned edges=8;const double radius=7.;const auto first=unsigned(mesh.model.vertices.size()),group=unsigned(mesh.model.groups.size()),slot=unsigned(mesh.textures.size());
 wcw::Image strip{edges,1,{}};for(unsigned i=0;i<edges;++i){double g=.65+.35*(.5+.5*std::sin((i+.5)*6.283185307179586/edges));strip.pixels.push_back({uint8_t(std::lround(colour[0]*g)),uint8_t(std::lround(colour[1]*g)),uint8_t(std::lround(colour[2]*g)),255});}
 for(const auto& v:{a,b})for(unsigned i=0;i<edges;++i){
  double angle=i*6.283185307179586/edges,h=radius*std::cos(angle);
  mesh.model.vertices.push_back({int16_t(std::lround(v[0]-dz/len*h)),int16_t(std::lround(v[1]+radius*std::sin(angle))),int16_t(std::lround(v[2]+dx/len*h))});
 }
 mesh.model.groups.push_back({first,edges*2});
 for(unsigned i=0;i<edges;++i){unsigned j=(i+1)%edges;ObjFace f;f.count=4;f.group=group;f.material=f.alternateMaterial=slot;f.index={first+i,first+j,first+edges+j,first+edges+i};for(auto& uv:f.uv)uv={i,0};mesh.model.faces.push_back(f);}
 mesh.textures.push_back(std::move(strip));
}
inline RingMesh colourNativeRing(const RingAssembly& source,const RingColours& settings){
 if(!settings.enabled)throw std::runtime_error("Ring: use untouched original asset when disabled");
 RingMesh out=source;
 for(size_t i=0;i<ringParts;++i)if(settings.pads[i]){
  if(source.padFaces[i].empty())throw std::runtime_error("Ring: missing pad");
  const auto& first=source.model.faces.at(source.padFaces[i][0]);
  bool native=first.textured&&first.material<source.textures.size()&&source.textures[first.material].width&&source.textures[first.material].height;
  // Verified native pads use one atlas slot per pad; reject mixed mappings.
  for(auto fi:source.padFaces[i]){const auto& f=source.model.faces.at(fi);if(f.textured!=first.textured||(f.textured&&f.material!=first.material))throw std::runtime_error("Ring: mixed pad material");}
  unsigned slot=unsigned(out.textures.size());out.textures.push_back(native?ringTint(source.textures[first.material],*settings.pads[i]):ringFlat(*settings.pads[i]));
  for(auto fi:source.padFaces[i]){auto& f=out.model.faces[fi];f.textured=true;f.material=f.alternateMaterial=slot;if(!native)f.uv={};}
 }
 for(size_t c=0;c<4;++c)for(size_t l=0;l<3;++l){size_t i=ringPart(c,l);ringAddRope(out,source.anchors[i],source.anchors[ringPart((c+1)%4,l)],settings.ropes[i]);}
 return out;
}
inline void writeRingColours(std::ostream& out,const RingColours& s){
 out<<"MAYHEM_RING_COLOURS 1\n"<<(s.enabled?1:0)<<"\n";
 auto rgb=[&](RingRgb c){out<<unsigned(c[0])<<' '<<unsigned(c[1])<<' '<<unsigned(c[2])<<"\n";};
 for(auto c:s.ropes)rgb(c);
 for(auto c:s.pads){if(!c)out<<"-1 -1 -1\n";else rgb(*c);}
 if(!out)throw std::runtime_error("Ring: preset write failed");
}
inline RingColours readRingColours(std::istream& in){
 std::string header;int version,enabled;if(!(in>>header>>version>>enabled)||header!="MAYHEM_RING_COLOURS"||version!=1||(enabled!=0&&enabled!=1))throw std::runtime_error("Ring: invalid preset header");
 RingColours s;s.enabled=enabled!=0;
 auto rgb=[&](bool native)->std::optional<RingRgb>{int r,g,b;if(!(in>>r>>g>>b))throw std::runtime_error("Ring: incomplete preset");if(native&&r==-1&&g==-1&&b==-1)return {};if(r<0||r>255||g<0||g>255||b<0||b>255)throw std::runtime_error("Ring: invalid RGB");return RingRgb{uint8_t(r),uint8_t(g),uint8_t(b)};};
 for(auto& c:s.ropes)c=*rgb(false);for(auto& c:s.pads)c=rgb(true);std::string extra;if(in>>extra)throw std::runtime_error("Ring: trailing preset data");return s;
}
}
