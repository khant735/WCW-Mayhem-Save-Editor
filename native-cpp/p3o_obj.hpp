#pragma once
// Real retail/prototype 0x0163 layout, cross-checked against dotGrx's
// coordinate/index/UV observations. Native transforms and materials remain WIP.
#include "p3o_preview.hpp"
#include "resource_export.hpp"
#include <locale>
#include <set>
#include <map>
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
};
inline ObjModel decodeObjP3O(std::span<const uint8_t> b){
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
 const unsigned materials=b[header-1];const size_t tail=s[4];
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
 // Wrestlers have an additional section between index and GPU packet sections.
 // Its contents are not interpreted as geometry or inferred joint transforms.
 need(idx==s[1]&&packet==s[3]&&other==s[4]&&!m.faces.empty(),"OBJ: incomplete face/packet coverage");
 return m;
}
struct ObjTexture {std::string name;wcw::Image image;};
inline std::string obj_lower(std::string s){for(char& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
inline std::vector<ObjTexture> objTextures(const wcw::ResourceNode& ptl){
 std::vector<ObjTexture> out;
 for(const auto& child:ptl.children)if(child.original.size()>=4&&wcw::tex_le(child.original,0,4)==16)
  out.push_back({child.name,wcw::decode_tim(child.original)});
 return out;
}
struct ObjBundle {std::string obj,mtl;std::vector<std::pair<std::string,wcw::Bytes>> pngs;size_t mapped{},unmapped{};};
inline ObjBundle makeObjBundle(const ObjModel& model,const std::string& prefix,const std::vector<ObjTexture>& textures){
 ObjBundle out;std::ostringstream obj,mtl;obj.imbue(std::locale::classic());mtl.imbue(std::locale::classic());
 obj<<std::setprecision(10)<<"# Mayhem P30/P3O research export; raw local XYZ, no joint transforms.\n# UV orientation and material mapping are unverified.\nmtllib "<<prefix<<".mtl\no "<<prefix<<"\n";
 mtl<<"# Candidate name matches only; PS1 page, CLUT and alternate packet mapping unverified.\n";
 std::vector<std::string> pngNames;
 for(size_t i=0;i<textures.size();++i){
  auto name=prefix+"_tim_"+std::to_string(i)+"_"+wcw::safe_component(textures[i].name)+".png";
  pngNames.push_back(name);out.pngs.emplace_back(name,wcw::encode_png(textures[i].image));
 }
 for(const auto& v:model.vertices)obj<<"v "<<v[0]<<" "<<v[1]<<" "<<v[2]<<"\n";
 std::set<unsigned> used;for(auto& f:model.faces)used.insert(f.material);
 std::map<unsigned,int> matches;
 for(unsigned id:used){
  int match=-1;std::string name=id<model.materials.size()?model.materials[id]:"";
  if(!name.empty())for(size_t i=0;i<textures.size();++i){
   auto stem=std::filesystem::path(textures[i].name).stem().string();
   if(obj_lower(stem)==obj_lower(name)){if(match>=0){match=-1;break;}match=int(i);}
  }
  matches[id]=match;
  mtl<<"\nnewmtl material_"<<id<<"\n# source name "<<wcw::safe_component(name)<<"\nKd 1 1 1\nKa 0 0 0\nillum 1\n";
  if(match>=0)mtl<<"# tentative exact-name match\nmap_Kd "<<pngNames[size_t(match)]<<"\n";
  else mtl<<"# no unique matching TIM; intentionally untextured\n";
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
 for(auto& [name,data]:bundle.pngs)files.emplace_back(dir/name,data);
 for(auto& [p,data]:files)if(std::filesystem::exists(std::filesystem::symlink_status(p)))throw std::runtime_error("OBJ or companion already exists; choose a new filename");
 for(auto& [p,data]:files)wcw::write_payload(p,data);
}
}
