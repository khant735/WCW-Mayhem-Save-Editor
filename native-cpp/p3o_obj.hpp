#pragma once
// Real retail/prototype 0x0163 layout, cross-checked against dotGrx's
// coordinate/index/UV observations. Wrestler V6 identity pose; animation and native materials remain WIP.
#include "p3o_preview.hpp"
#include "resource_export.hpp"
#include <locale>
#include <set>
#include <map>
#include <iterator>
namespace mayhem {
struct ObjGroup {size_t first{},count{};};
struct ObjFace {
 unsigned count{},material{},alternateMaterial{},group{};
 bool textured=true;
 std::array<unsigned,4> index{};
 std::array<std::array<unsigned,2>,4> uv{};
};
struct ObjModel {
 std::vector<std::array<int16_t,3>> vertices;
 std::vector<ObjGroup> groups;
 std::vector<ObjFace> faces;
 std::vector<std::string> materials;
 bool skeletalPose=false;
 // Optional camera-fit reference. Motion previews use the immutable bind pose
 // so framing does not pulse with each animated frame. Not exported.
 std::vector<std::array<int16_t,3>> previewReference;
 bool previewDarkBackground=false;
 float previewBloom=0;
 std::vector<float> previewLightShade; // transient preview-only per-face lighting
 // Static models with auxiliary records before the name directory can have
 // sparse native primary IDs unrelated to the linked PTL directory order.
 bool namedPtlSlots=false;
};
// V6 uses the two signed XYZ vectors of each 20-byte joint record.
// The 19 geometry groups omit the non-geometry joint 11. Only apply to
// the structurally identified wrestler layout, never to static meshes.
inline void applyWrestlerPose(ObjModel& m,std::span<const uint8_t> b,size_t start){
 constexpr std::array<int,20> parents{11,-1,4,9,19,3,2,6,1,1,8,19,14,18,19,13,12,16,1,10};
 auto word=[&](size_t p){return uint32_t(p3o_u16(b,p))|(uint32_t(p3o_u16(b,p+2))<<16);};
 if(m.groups.size()!=19||start>b.size()||b.size()-start<404||word(start)!=20)
  throw std::runtime_error("OBJ: invalid wrestler joint table");
 std::array<std::array<int,3>,20> primary{},secondary{},positions{};
 std::array<bool,20> done{};
 for(size_t i=0;i<20;++i){
  size_t p=start+4+20*i;
  if(word(p+16)!=uint32_t(parents[i]))throw std::runtime_error("OBJ: unsupported wrestler hierarchy");
  for(unsigned a=0;a<3;++a){
   primary[i][a]=int16_t(p3o_u16(b,p+a*2));
   secondary[i][a]=int16_t(p3o_u16(b,p+8+a*2));
  }
 }
 auto resolve=[&](auto&& self,size_t i)->void{
  if(done[i])return;
  int parent=parents[i];
  if(parent>=0){self(self,size_t(parent));for(unsigned a=0;a<3;++a)
   positions[i][a]=positions[parent][a]+primary[parent][a]+secondary[i][a];}
  done[i]=true;
 };
 for(size_t i=0;i<20;++i)resolve(resolve,i);
 auto vertices=m.vertices;
 for(size_t g=0;g<19;++g){
  const auto r=m.groups[g]; const auto& shift=positions[g+(g>=11)];
  if(r.first>vertices.size()||r.count>vertices.size()-r.first)throw std::runtime_error("OBJ: invalid wrestler group");
  for(size_t i=r.first;i<r.first+r.count;++i)for(unsigned a=0;a<3;++a){
   int v=int(vertices[i][a])+shift[a];
   if(v<-32768||v>32767)throw std::runtime_error("OBJ: wrestler coordinate overflow");
   vertices[i][a]=int16_t(v);
  }
 }
 m.vertices=std::move(vertices);m.skeletalPose=true;
}
inline ObjModel decodeObjP3O(std::span<const uint8_t> b,bool reconstruct=true){
 auto need=[](bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);};
 auto u16=[&](size_t p){return p3o_u16(b,p);};
 auto u32=[&](size_t p){return size_t(u16(p))|(size_t(u16(p+2))<<16);};
 auto layout=decodeP3OLayout(b);
 const auto& s=layout.sections;
 const size_t groups=layout.groupCount,blocks=layout.flags,n=layout.unknown;
 // Two observed header lengths; group directory followed by face-block directory.
 const size_t header=s[0]>=12*(groups+blocks)?s[0]-12*(groups+blocks):0;
 need(groups&&blocks&&groups<=256&&blocks<=256&&n&&(header==32||header==36),"OBJ: unsupported group/block directory");
 need(n<=layout.vertices.size(),"OBJ: coordinate count");
 ObjModel m; m.vertices.assign(layout.vertices.begin(),layout.vertices.begin()+n);
 size_t vertex=0;
 for(size_t i=0;i<groups;++i){
  size_t p=header+12*i,c=u32(p),v=u32(p+4);
  need(c<=n-vertex&&v==s[0]+vertex*8,"OBJ: group coordinate extent");
  m.groups.push_back({vertex,c});vertex+=c;
 }
 need(vertex==n,"OBJ: group coordinate count mismatch");
 const unsigned materials=b[header-1];
 const bool wrestler=header==36&&groups==19&&u32(28)==s[4]+404&&u32(s[4])==20;
 // Both header layouts encode the material count in the high byte of the
 // final word and the independent name-table offset in its low 24 bits.
 // Zero is accepted for legacy synthetic/static exports without a pointer.
 const size_t declaredTail=u32(header-4)&0xffffffu;
 const size_t tail=(!wrestler&&!declaredTail)?s[4]:declaredTail;
 m.namedPtlSlots=!wrestler&&materials&&tail>s[4];
 need(tail>=s[4]&&tail<=b.size(), "OBJ: material table outside file");
 need(size_t(materials)*16<=b.size()-tail,"OBJ: material table truncated");
 for(unsigned i=0;i<materials;++i){
  std::string name;
  for(size_t p=tail+i*16;p<tail+(i+1)*16&&b[p]&&b[p]<127&&b[p]>=32;++p)name+=char(b[p]);
  m.materials.push_back(name);
 }
 size_t idx=s[0]+8*n,packet=s[2],other=s[3];
 for(size_t i=0;i<blocks;++i){
  size_t p=header+12*(groups+i),kind=u16(p),count=u16(p+2),start=u32(p+4),packetStart=u32(p+8);
  need((kind<=1||kind==4||kind==6)&&start==idx&&(packetStart==packet-s[2]),"OBJ: unsupported face-block directory");
  bool textured=kind<=1;unsigned corners=(kind==0||kind==6)?4:3, stride=textured?4+12*corners:8+4*corners;
  need(idx<=s[1]&&count<=(s[1]-idx)/8&&packet<=s[3]&&count<=(s[3]-packet)/stride&&other<=s[4]&&count<=(s[4]-other)/stride,"OBJ: face block outside sections");
  for(size_t j=0;j<count;++j,idx+=8,packet+=stride,other+=stride){
   unsigned opcode=textured?(corners==4?0x3c:0x34):(corners==4?0x28:0x20);
   need((b[packet+7]&0xfc)==opcode&&(b[other+7]&0xfc)==opcode,"OBJ: paired packet opcode mismatch");
   ObjFace f;f.count=corners;f.textured=textured;f.material=textured?u16(packet+8):65536u;f.alternateMaterial=textured?u16(other+8):65536u;
   std::array<unsigned,4> raw{};
   for(unsigned k=0;k<corners;++k){unsigned v=u16(idx+k*2);need(v%4==0&&v/4<n,"OBJ: face index outside coordinates");raw[k]=v/4;}
   // PS1 quad perimeter A-B-D-C; dotGrx's C-A-B-D is the same cyclic order.
   // Triangles retain packet corner order. Do not silently triangulate.
   const std::array<unsigned,4> order=corners==4?std::array<unsigned,4>{2,0,1,3}:std::array<unsigned,4>{0,1,2,3};
   for(unsigned k=0;k<corners;++k){unsigned a=order[k];f.index[k]=raw[a];if(textured)f.uv[k]={b[packet+12+12*a],b[packet+13+12*a]};}
   f.group=unsigned(groups); // faces spanning groups have their own explicit group
   for(unsigned g=0;g<groups;++g){const auto& r=m.groups[g];bool within=true;for(unsigned k=0;k<corners;++k)within&=f.index[k]>=r.first&&f.index[k]<r.first+r.count;if(within){f.group=g;break;}}
   m.faces.push_back(f);
  }
 }
 // The equal paired streams end before the joint table on wrestler models.
 need(idx==s[1]&&packet==s[3]&&other==s[4]&&!m.faces.empty(),"OBJ: incomplete face/packet coverage");
 if(wrestler&&reconstruct)applyWrestlerPose(m,b,s[4]);
 return m;
}
// Report texture availability separately from native polygon type. A textured
// packet without a resolvable image is not an intentionally untextured face.
struct ObjTextureCoverage {size_t mapped{},missing{},untextured{};};
inline ObjTextureCoverage objTextureCoverage(const ObjModel& model,std::span<const wcw::Image> images){
 ObjTextureCoverage c;
 for(const auto& f:model.faces){
  if(!f.textured)++c.untextured;
  else if(f.material<images.size()&&images[f.material].width&&images[f.material].height&&!images[f.material].pixels.empty())++c.mapped;
  else ++c.missing;
 }
 return c;
}
struct ObjTexture {std::string name;wcw::Image image;};
inline std::string obj_lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
inline std::vector<ObjTexture> objTextures(const wcw::ResourceNode& ptl){
 std::vector<ObjTexture> out;
 for(const auto& child:ptl.children)if(child.original.size()>=4&&wcw::tex_le(child.original,0,4)==16)
  out.push_back({child.name,wcw::decode_tim(child.original)});
 return out;
}
// Keep the primary packet IDs intact: preview, scene rebasing, overrides and
// OBJ use that common slot namespace. For auxiliary-tail static models bind
// a unique alternate material name to its associated PTL image. Never
// silently substitute a numeric slot if a required name cannot be resolved.
inline std::vector<ObjTexture> objBindPtlTextures(const ObjModel& model,std::vector<ObjTexture> textures){
 if(!model.namedPtlSlots||textures.empty())return textures;
 constexpr unsigned maxSlots=1024; // same ceiling as external slot overrides
 auto key=[](const std::string& name){return obj_lower(std::filesystem::path(name).stem().string());};
 std::map<std::string,size_t> source;
 std::set<std::string> duplicate;
 for(size_t i=0;i<textures.size();++i){
  auto name=key(textures[i].name);
  if(!name.empty()&&!source.emplace(name,i).second)duplicate.insert(name);
 }
 std::map<unsigned,std::string> requests;
 std::set<unsigned> conflicts;
 size_t count=0;
 for(const auto& f:model.faces)if(f.textured&&f.material<maxSlots){
  count=std::max(count,size_t(f.material)+1);
  auto name=f.alternateMaterial<model.materials.size()?key(model.materials[f.alternateMaterial]):std::string{};
  auto [it,inserted]=requests.emplace(f.material,name);
  if(!inserted&&it->second!=name)conflicts.insert(f.material);
 }
 std::vector<ObjTexture> bound(count);
 for(const auto& [slot,name]:requests){
  auto it=source.find(name);
  if(!name.empty()&&!conflicts.contains(slot)&&!duplicate.contains(name)&&it!=source.end())
   bound[slot]=textures[it->second];
 }
 return bound;
}
struct ObjBundle {std::string obj,mtl;std::vector<std::pair<std::string,wcw::Bytes>> pngs;size_t mapped{},unmapped{};};
// Plain PTL texture stem, not a model/index prefix or an encoded ".tim".
inline std::string objTextureStem(const std::string& name){
 auto stem=wcw::safe_component(std::filesystem::path(name).stem().string());
 auto lower=obj_lower(stem);
 if(lower=="con"||lower=="prn"||lower=="aux"||lower=="nul"||
    (lower.size()==4&&(lower.starts_with("com")||lower.starts_with("lpt"))&&lower[3]>='1'&&lower[3]<='9'))
  stem="_"+stem;
 return stem;
}
inline bool objSameFile(const std::filesystem::path& path,const wcw::Bytes& bytes){
 auto status=std::filesystem::symlink_status(path);
 if(!std::filesystem::is_regular_file(status))return false;
 if(std::filesystem::file_size(path)!=bytes.size())return false;
 std::ifstream f(path,std::ios::binary);
 wcw::Bytes existing((std::istreambuf_iterator<char>(f)),{});
 return f.eof()||f.good()?existing==bytes:false;
}
inline ObjBundle makeObjBundle(const ObjModel& model,const std::string& prefix,const std::vector<ObjTexture>& textures,const std::filesystem::path& dir={}){
 ObjBundle out;std::ostringstream obj,mtl;obj.imbue(std::locale::classic());mtl.imbue(std::locale::classic());
 obj<<std::setprecision(10)<<"# Mayhem P30/P3O research export; "<<(model.skeletalPose?"V6 candidate identity joint pose":"raw/static XYZ")<<".\n# UV orientation and material mapping are unverified.\nmtllib "<<prefix<<".mtl\no "<<prefix<<"\n";
 mtl<<(model.namedPtlSlots?"# Primary packet slot bound by unique alternate material name.\n":"# Primary packet ID is a PTL slot candidate; alternate packet ID is a model material-name candidate.\n")<<"# PS1 page, CLUT and visual mapping remain unverified.\n";
 std::vector<std::string> pngNames;std::set<std::string> reserved;
 for(size_t i=0;i<textures.size();++i){
  if(textures[i].image.pixels.empty()){pngNames.emplace_back();continue;}
  auto stem=objTextureStem(textures[i].name),name=stem+".png";
  auto data=wcw::encode_png(textures[i].image);
  for(unsigned suffix=2;reserved.contains(obj_lower(name))||
      (!dir.empty()&&std::filesystem::exists(std::filesystem::symlink_status(dir/name))&&!objSameFile(dir/name,data));++suffix)
   name=stem+"_"+std::to_string(suffix)+".png";
  reserved.insert(obj_lower(name));pngNames.push_back(name);out.pngs.emplace_back(name,std::move(data));
 }
 for(const auto& v:model.vertices)obj<<"v "<<v[0]<<" "<<v[1]<<" "<<v[2]<<"\n";
 std::set<unsigned> used;for(auto& f:model.faces)used.insert(f.material);
 std::map<unsigned,int> matches;
 for(unsigned id:used){
  // Real cage/ring/Mayhem samples: primary ID indexes the PTL, alternate ID
  // indexes the model name table. Using the primary ID in the model table
  // was wrong whenever the two tables had different order.
  int match=id<textures.size()&&!textures[id].image.pixels.empty()?int(id):-1;
  matches[id]=match;
  mtl<<"\nnewmtl material_"<<id<<"\nKd 1 1 1\nKa 0 0 0\nillum 1\n";
  if(match>=0){
   auto stem=std::filesystem::path(textures[size_t(match)].name).stem().string();
   size_t corroborated=0,total=0;
   for(const auto& f:model.faces)if(f.material==id){++total;if(f.alternateMaterial<model.materials.size()&&obj_lower(model.materials[f.alternateMaterial])==obj_lower(stem))++corroborated;}
   mtl<<(model.namedPtlSlots?"# Native slot ":"# PTL slot ")<<id<<"; alternate name agrees on "<<corroborated<<"/"<<total<<" faces (candidate)\nmap_Kd "<<pngNames[size_t(match)]<<"\n";
  }
  else if(std::any_of(model.faces.begin(),model.faces.end(),[&](const auto& f){return f.material==id&&f.textured;}))
   mtl<<"# textured polygon material; no available PTL slot (texture unresolved)\n";
  else mtl<<"# native untextured polygon material\n";
 }
 size_t uvIndex=1;
 for(unsigned group=0;group<=model.groups.size();++group){
  bool first=true;unsigned previous=~0u;
  for(auto& f:model.faces){if(f.group!=group)continue;
  const int match=matches.at(f.material);
  double w=64,h=64;if(match>=0){w=textures[size_t(match)].image.width;h=textures[size_t(match)].image.height;++out.mapped;}else ++out.unmapped;
  if(f.textured)for(unsigned k=0;k<f.count;++k)obj<<"vt "<<f.uv[k][0]/w<<" "<<1.-f.uv[k][1]/h<<"\n";
  if(first){obj<<"g "<<(group<model.groups.size()?"group_"+std::to_string(group):"cross_group")<<"\n";first=false;}
  if(previous!=f.material){obj<<"usemtl material_"<<f.material<<"\n";previous=f.material;}
  obj<<"# alternate packet material "<<f.alternateMaterial<<"\nf";
  for(unsigned k=0;k<f.count;++k){obj<<" "<<f.index[k]+1;if(f.textured)obj<<"/"<<uvIndex++;}
  obj<<"\n";
 }
 }
 out.obj=obj.str();out.mtl=mtl.str();return out;
}
inline void writeObjBundle(const std::filesystem::path& path,const std::string& prefix,const ObjBundle& bundle){
 auto dir=path.parent_path();
 std::vector<std::pair<std::filesystem::path,wcw::Bytes>> files;
 auto add=[&](const std::filesystem::path& p,const std::string& s){files.emplace_back(p,wcw::Bytes(s.begin(),s.end()));};
 add(path,bundle.obj);add(dir/(prefix+".mtl"),bundle.mtl);
 for(auto& [name,data]:bundle.pngs)if(!objSameFile(dir/name,data))files.emplace_back(dir/name,data);
 for(auto& [p,data]:files)if(std::filesystem::exists(std::filesystem::symlink_status(p)))throw std::runtime_error("OBJ or companion already exists; choose a new filename");
 for(auto& [p,data]:files)wcw::write_payload(p,data);
}
}

