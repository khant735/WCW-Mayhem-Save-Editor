#pragma once
#include "caw_composition.hpp"
#include "pmc_weapon.hpp"
#include <filesystem>
#include <fstream>
#include <map>
namespace wcw {
inline constexpr const char* external_categories[]={"Wrestlers","CAW Parts","Arenas","Backstage Areas","Weapons / Props"};
inline std::string external_lower(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c+32);return s;}
inline std::string external_extension(const std::filesystem::path& p){return external_lower(p.extension().string());}
inline bool external_supported(const std::filesystem::path& p){
 auto e=external_extension(p);return e==".p3o"||e==".ptl"||e==".tim"||e==".shpp"||e==".psh"||e==".pmc"||e==".pmo"||e==".pal";
}
inline Bytes external_read(const std::filesystem::path& p){
 std::error_code ec;auto n=std::filesystem::file_size(p,ec);
 if(ec||!n||n>64u*1024u*1024u)throw std::runtime_error("External file unavailable, empty or exceeds 64 MiB");
 std::ifstream f(p,std::ios::binary);Bytes b(size_t(n),0);
 if(!f.read(reinterpret_cast<char*>(b.data()),std::streamsize(n)))throw std::runtime_error("External file read failed");
 return b;
}
inline ResourceNode external_decode(std::string name,const Bytes& b){
 auto ext=external_extension(name);if(!external_supported(name))throw std::runtime_error("Unsupported external extension");
 TraversalBudget budget;auto n=resource_tree(name,b,budget);
 if(!n.error.empty())throw std::runtime_error(n.error);
 if(ext==".p3o"){auto m=mayhem::decodeObjP3O(b);n.method=m.skeletalPose?"External skeletal p3o":"External rigid p3o";n.children.clear();}
 else if(ext==".ptl"){if(n.method!="PTL")throw std::runtime_error("Expected PTL directory");for(auto& c:n.children)decode_tim(c.original);}
 else if(ext==".tim"){decode_tim(b);n.method="TIM";}
 else if(ext==".shpp"||ext==".psh"){
  if(n.method=="SHPP"){for(auto& c:n.children)shpp_texture(c.original);}
  else {shpp_texture(b);n.method="Standalone SHPP record";n.shpp_offset=1;n.children.clear();}
 }else if(ext==".pal"){if(b.size()!=32&&(b.size()%512||b.size()>3584))throw std::runtime_error("Expected raw 16-colour or 1–7 256-colour CLUTs");n.method="Raw RGB555 CLUT";}
 else if(ext==".pmc"){auto d=mayhem::inspectPmc(b,574);if(d.entries.empty()||std::none_of(d.entries.begin(),d.entries.end(),[](auto& e){return e.valid;}))throw std::runtime_error("No valid PMC records");n.method="PMC bank";}
 else if(ext==".pmo"){auto d=mayhem::inspectPmo(b);n.method="PMO bank ("+std::to_string(d.size())+" records)";}
 return n;
}
struct ExternalFile {std::filesystem::path path;unsigned category{};ResourceNode original,current;};
struct ExternalTextureRef {std::string key;unsigned record{},clut{};std::string palette;unsigned paletteRow{};bool indexedOverlay=false;};
inline const mayhem::PmoEntry* external_matching_pmo(const std::vector<mayhem::PmoEntry>& rows,const mayhem::PmcEntry& e){
 if(!e.valid||!e.hasId||e.label.empty())return nullptr;
 for(auto& r:rows)if(r.id==e.id&&std::string_view(r.label).substr(0,r.label.size()-2).starts_with(e.label))return &r;
 return nullptr;
}
struct ExternalModelSettings {
 std::string ptl,pmc,pmo,prop;std::map<unsigned,ExternalTextureRef> overrides;
 std::string cawPreset;unsigned hair{},palette=1;char propFamily{};
};
struct ExternalWorkspace {
 std::map<std::string,ExternalFile> files;std::map<std::string,ExternalModelSettings> models;bool baseline=false;
 static std::string key(const std::filesystem::path& p){return external_lower(p.filename().string());}
 std::string add(const std::filesystem::path& p,unsigned category){
  if(category>=std::size(external_categories)||!external_supported(p))throw std::runtime_error("Unsupported external category or extension");
  auto path=std::filesystem::absolute(p).lexically_normal();auto k=key(path);
  auto i=files.find(k);if(i!=files.end()){
   if(i->second.path!=path)throw std::runtime_error("Duplicate filename: rename one external file before importing");
   i->second.category=category;return k;
  }
  if(files.size()>=256)throw std::runtime_error("External workspace limit (256 files)");
  auto b=external_read(path);size_t total=b.size();for(auto& [name,f]:files)total+=f.current.original.size();if(total>128u*1024u*1024u)throw std::runtime_error("External workspace source-byte limit (128 MiB)");auto node=external_decode(path.filename().string(),b);
  files.emplace(k,ExternalFile{path,category,node,std::move(node)});return k;
 }
 const ResourceNode& get(std::string_view k)const{
  auto i=files.find(std::string(k));if(i==files.end())throw std::runtime_error("External asset not imported: "+std::string(k));
  return baseline?i->second.original:i->second.current;
 }
 // Remove only workspace snapshots and references, never the source file.
 bool remove(const std::string& k){
  if(!files.erase(k))return false;
  models.erase(k);
  for(auto& [name,settings]:models){
   for(auto* ref:{&settings.ptl,&settings.pmc,&settings.pmo,&settings.prop})if(*ref==k)ref->clear();
   for(auto it=settings.overrides.begin();it!=settings.overrides.end();){
    if(it->second.key==k||it->second.palette==k)it=settings.overrides.erase(it);else ++it;
   }
  }
  return true;
 }
 void reload(){
  // Stage entire update, so an invalid edited file never destroys the last good snapshot.
  std::map<std::string,ResourceNode> next;
  size_t total=0;for(auto& [k,f]:files){auto b=external_read(f.path);total+=b.size();if(total>128u*1024u*1024u)throw std::runtime_error("External workspace source-byte limit (128 MiB)");next.emplace(k,external_decode(f.current.name,b));}
  for(auto& [k,f]:files)f.current=std::move(next.at(k));
 }
 std::string matching(std::string_view model,std::string_view ext)const{
  auto stem=std::filesystem::path(std::string(model)).stem().string();
  auto k=stem+std::string(ext);return files.count(k)?k:"";
 }
 std::string association(const std::string& key,const std::string& explicitKey,std::string_view ext)const{return explicitKey.empty()?matching(key,ext):explicitKey;}
 bool protects(const std::filesystem::path& p)const{
  std::error_code ec;for(auto& [k,f]:files)if(std::filesystem::equivalent(p,f.path,ec)||external_lower(std::filesystem::absolute(p).lexically_normal().string())==external_lower(f.path.string()))return true;
  return false;
 }
};
inline std::span<const uint8_t> external_palette(const ResourceNode& n,unsigned row,unsigned colors){
 auto size=size_t(colors)*2;if(n.original.size()==32&&colors!=16)throw std::runtime_error("Palette has only 16 colours");
 if(n.original.size()%size||row>=n.original.size()/size)throw std::runtime_error("External palette row outside file");
 return std::span<const uint8_t>(n.original).subspan(size*row,size);
}
inline Image external_texture(const ResourceNode& n,unsigned record=0,unsigned clut=0,const ResourceNode* palette=nullptr,unsigned row=0){
 if(n.method=="SHPP"||n.shpp_offset){
  const auto& part=n.shpp_offset?n:n.children.at(record);auto t=shpp_texture(part.original);
  if(palette){if(!t.colors)throw std::runtime_error("Direct SHPP has no CLUT");auto pal=external_palette(*palette,row,t.colors);auto b=t.pixels;b.insert(b.end(),pal.begin(),pal.end());return raw_texture(b,t.width,t.height,t.stride,0,t.bpp,t.pixels.size());}
  if(clut)throw std::runtime_error("SHPP record has one embedded CLUT");return t.preview(part.original);
 }
 if(n.method=="PTL")return external_texture(n.children.at(record),0,clut,palette,row);
 if(external_extension(n.name)==".pal"){
  unsigned colors=n.original.size()==32?16:256;auto p=external_palette(n,row,colors);return raw_texture(p,16,colors/16,32,0,16);
 }
 if(record)throw std::runtime_error("Standalone TIM has only one record");
 if(palette){
  auto b=n.original;auto flags=tex_le(b,4,4),mode=flags&7;unsigned colors=mode==0?16:mode==1?256:0;
  if(!colors||!(flags&8))throw std::runtime_error("External CLUT requires indexed TIM");
  auto pal=external_palette(*palette,row,colors);auto w=tex_le(b,16,2),h=tex_le(b,18,2);
  if(clut>=size_t(w)*h/colors)throw std::runtime_error("Invalid TIM CLUT");
  std::copy(pal.begin(),pal.end(),b.begin()+20+size_t(clut)*colors*2);return decode_tim(b,clut);
 }
 return decode_tim(n.original,clut);
}
inline std::vector<mayhem::ObjTexture> external_model_textures(const ExternalWorkspace& ws,const std::string& key,const mayhem::ObjModel& model,const ResourceNode* nativeCaw=nullptr,const ResourceNode* nativePtl=nullptr){
 ExternalModelSettings empty;auto i=ws.models.find(key);const auto& s=i==ws.models.end()?empty:i->second;
 std::vector<mayhem::ObjTexture> out;auto ptl=ws.association(key,s.ptl,".ptl");
 const ResourceNode* package=ptl.empty()?nativePtl:&ws.get(ptl);
 if(!s.cawPreset.empty()){
  auto* recipe=caw_composition_recipe(s.cawPreset);
  if(!recipe||!nativeCaw||!package)throw std::runtime_error("CAW assembly requires audited mounted CAW archive and compatible PTL");
  auto groups=caw_compose_preset(*nativeCaw,*recipe,s.hair,s.palette);
  for(auto& [slot,ref]:s.overrides)if(ref.indexedOverlay&&!ws.baseline){
   if(slot>=package->children.size())throw std::runtime_error("CAW overlay slot out of range");
   auto stem=std::filesystem::path(package->children[slot].name).stem().string();int g=caw_material_group(stem);
   if(g<0)throw std::runtime_error("Unknown CAW material group");
   const auto& n=ws.get(ref.key);const auto& part=n.shpp_offset?n:n.children.at(ref.record);auto layer=shpp_texture(part.original);auto& dst=groups[g];
   if(layer.bpp!=8||layer.width!=dst.width||layer.height!=dst.height||layer.stride!=dst.width||layer.pixels.size()!=dst.indices.size())throw std::runtime_error("CAW indexed overlay requires matching 8-bit plane");
   caw_overlay(dst.indices,layer.pixels,dst.width,dst.height,0,0);
   auto pal=ref.palette.empty()?caw_working_palette(*nativeCaw,s.palette):Bytes(external_palette(ws.get(ref.palette),ref.paletteRow,256).begin(),external_palette(ws.get(ref.palette),ref.paletteRow,256).end());
   auto b=dst.indices;b.insert(b.end(),pal.begin(),pal.end());dst.image=raw_texture(b,dst.width,dst.height,dst.width,0,8,dst.indices.size());
  }
  auto images=caw_bind_composition(model,*package,groups);
  out=caw_obj_textures(*package,images);
 }else if(package){
  if(package->method!="PTL")throw std::runtime_error("Expected PTL association");
  for(auto& child:package->children)out.push_back({child.name,decode_tim(child.original)});
  out=mayhem::objBindPtlTextures(model,std::move(out));
 }
 // Preserve actual slot numbers; gaps remain empty, not silently shifted.
 if(!ws.baseline)for(auto& [slot,ref]:s.overrides)if(!ref.indexedOverlay){
  if(slot>=1024)throw std::runtime_error("Material override slot exceeds limit");
  if(out.size()<=slot)out.resize(slot+1);
  auto& n=ws.get(ref.key);auto* pal=ref.palette.empty()?nullptr:&ws.get(ref.palette);
  out[slot]={n.name,external_texture(n,ref.record,ref.clut,pal,ref.paletteRow)};
 }
 return out;
}
}
