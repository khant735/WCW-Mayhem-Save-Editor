#pragma once
#include "caw_model.hpp"
#include "p3o_obj.hpp"
#include <initializer_list>
#include "caw_composition_recipes.hpp"
#include "caw_hair_recipes.hpp"
#include "caw_reconstructed_recipes.hpp"
namespace wcw {
// Canonical preset ID remains compatible with existing scene defaults.
// Variant keys include both selectors; no variant can alias another in caches.
inline std::string_view caw_preset_id(std::string_view id){return id.substr(0,id.find('@'));}
struct CawAppearance { unsigned body=1,hair=0,palette=1; };
inline std::optional<CawAppearance> caw_variant(std::string_view id){
 if(!id.starts_with("caw:"))return {};
 auto n=id.find('@');if(n==id.npos)return CawAppearance{};
 auto v=id.substr(n+1);
 if((v.size()!=3&&v.size()!=5)||v[0]<'0'||v[0]>'2'||v[1]!='-'||v[2]<'0'||v[2]>'7')return {};
 if(v.size()==5&&(v[3]!='-'||v[4]<'1'||v[4]>'6'))return {};
 return CawAppearance{unsigned(v[0]-'0'),unsigned(v[2]-'0'),v.size()==5?unsigned(v[4]-'0'):1u};
}
inline std::optional<size_t> caw_reconstructed_index(std::string_view key){
 for(size_t i=0;i<std::size(caw_reconstructed_recipes);++i)
  if(key==caw_reconstructed_recipes[i].key)return i;
 return {};
}
inline bool caw_is_reconstructed(std::string_view id){
 auto base=caw_preset_id(id);return base.starts_with("caw:")&&caw_reconstructed_index(base.substr(4)).has_value();
}
inline const CawPresetRecipe* caw_composition_recipe(std::string_view id){
 auto v=caw_variant(id);if(!v)return nullptr;
 auto key=caw_preset_id(id).substr(4);
 if(auto i=caw_reconstructed_index(key))return &caw_reconstructed_recipes[*i];
 if(v->palette!=1||id.size()>caw_preset_id(id).size()+4)return nullptr;
 for(const auto& recipe:caw_composition_recipes)if(key==recipe.key)return &recipe;
 return nullptr;
}
inline std::vector<const CawPresetRecipe*> caw_all_recipes(){
 std::vector<const CawPresetRecipe*> out;
 for(auto& r:caw_composition_recipes)out.push_back(&r);
 for(auto& r:caw_reconstructed_recipes)out.push_back(&r);
 return out;
}
inline std::string caw_variant_key(std::string_view id,unsigned body,unsigned hair,unsigned palette=1){
 if(!caw_composition_recipe(id)||palette<1||palette>6||(!caw_is_reconstructed(id)&&palette!=1))
  throw std::runtime_error("Unknown CAW preset or palette");
 caw_model_slot(body,hair);
 auto key=std::string(caw_preset_id(id));
 if(body!=1||hair!=0||palette!=1)key+="@"+std::to_string(body)+"-"+std::to_string(hair);
 if(palette!=1)key+="-"+std::to_string(palette);
 return key;
}
inline size_t caw_recipe_index(const CawPresetRecipe& recipe){
 for(size_t i=0;i<std::size(caw_composition_recipes);++i)
  if(std::string_view(recipe.key)==caw_composition_recipes[i].key)return i;
 throw std::runtime_error("Unknown native CAW recipe");
}
inline bool caw_hair_available(const CawPresetRecipe& recipe,unsigned hair,bool prototype){
 if(hair>=8)return false;
 if(auto i=caw_reconstructed_index(recipe.key))
  return !prototype||(recipe.prototype_reference&&caw_reconstructed_hair_prototype[*i][hair]);
 return !prototype||(recipe.prototype_reference&&caw_hair_prototype_reference[caw_recipe_index(recipe)][hair]);
}
inline const CawGroupRecipe& caw_group_recipe(const CawPresetRecipe& recipe,unsigned hair,unsigned group){
 if(hair==0||group>=2)return recipe.groups[group];
 if(auto i=caw_reconstructed_index(recipe.key))return caw_reconstructed_hair[*i][hair][group];
 return caw_hair_recipes[caw_recipe_index(recipe)][hair][group];
}
inline const ResourceNode* caw_unique_member(const ResourceNode& parent,std::string_view name){
 const ResourceNode* found=nullptr;
 for(const auto& n:parent.children)if(caw_key(n.name)==name){
  if(found)throw std::runtime_error("Ambiguous CAW source: "+std::string(name));
  found=&n;
 }
 return found;
}
inline constexpr std::array<std::string_view,11> caw_group_packages{
 "heads.psh","heads.psh","chests.psh","backs.psh","arms.psh","arms.psh",
 "arms.psh","arms.psh","legs.psh","legs.psh","boots.psh"};
inline ShppTexture caw_layer(const ResourceNode& archive,unsigned group,const CawLayerRecipe& layer,bool prototype){
 auto* package=caw_unique_member(archive,layer.package);
 // Prototype has separate group directories and no skin packages; this
 // fallback was confirmed in the retail-reference replay, never for arbitrary files.
 if(!package&&prototype&&std::string_view(layer.package).starts_with("skin"))
  package=caw_unique_member(archive,caw_group_packages.at(group));
 if(!package)throw std::runtime_error("Missing CAW package "+std::string(layer.package));
 auto* entry=caw_unique_member(*package,layer.key);
 if(!entry||!entry->error.empty())throw std::runtime_error("Missing CAW texture "+std::string(layer.key));
 return shpp_texture(entry->original);
}
// Native indexed operation at retail 0x800564F4; clear rows uses 0x8005666C.
// Index 0 is not the skip value. Preserve the original source plane.
inline void caw_overlay(Bytes& dst,std::span<const uint8_t> src,unsigned width,unsigned height,unsigned begin,unsigned end){
 if(!width||!height||begin>end||end>height||dst.size()!=size_t(width)*height||src.size()!=dst.size())
  throw std::runtime_error("CAW layer extent mismatch");
 for(unsigned y=0;y<height;++y)if(y<begin||y>=end)
  for(unsigned x=0;x<width;++x){auto i=size_t(y)*width+x;if(src[i]!=1)dst[i]=src[i];}
}
struct CawComposedGroup {unsigned width{},height{};Bytes indices;Image image{};};
inline std::array<CawComposedGroup,11> caw_compose_preset(const ResourceNode& archive,const CawPresetRecipe& recipe,unsigned hair=0,unsigned paletteIndex=0){
 const auto crc=caw_revision_crc(archive.original);
 const bool prototype=crc==0x4f4d5f28u;
 if((crc!=0xdbc10d70u&&!prototype)||!caw_hair_available(recipe,hair,prototype))
  throw std::runtime_error("CAW composition not verified for this archive");
 if(!paletteIndex)paletteIndex=recipe.palette;
 if(paletteIndex<1||paletteIndex>6||(!caw_reconstructed_index(recipe.key)&&paletteIndex!=recipe.palette))throw std::runtime_error("CAW palette unavailable");
 const auto palette=caw_working_palette(archive,paletteIndex);
 if(palette.size()!=512)throw std::runtime_error("CAW working palette unavailable");
 std::array<CawComposedGroup,11> result{};
 for(unsigned g=0;g<11;++g){
  const auto& plan=caw_group_recipe(recipe,hair,g);auto& out=result[g];
  if(plan.layers.size()==0){if(g!=1)throw std::runtime_error("CAW material missing");continue;}
  out.width=plan.width;out.height=plan.height;
  for(const auto& source:plan.layers){
   auto layer=caw_layer(archive,g,source,prototype);
   if(layer.bpp!=8||layer.width!=out.width||layer.height!=out.height||layer.stride!=out.width||layer.pixels.size()!=size_t(out.width)*out.height)
    throw std::runtime_error("CAW source geometry mismatch");
   if(out.indices.empty()){if(source.clear_begin||source.clear_end)throw std::runtime_error("CAW base clear unsupported");out.indices=std::move(layer.pixels);}
   else caw_overlay(out.indices,layer.pixels,out.width,out.height,source.clear_begin,source.clear_end);
  }
  if(caw_revision_crc(out.indices)!=plan.crc)throw std::runtime_error("CAW native replay CRC mismatch");
  auto data=out.indices;data.insert(data.end(),palette.begin(),palette.end());
  out.image=raw_texture(data,out.width,out.height,out.width,0,8,out.indices.size());
 }
 return result;
}
// Face packet primary indices are PTL slots; alternate indices refer to model
// material names. Check both sources agree, and preserve original UVs.
inline std::vector<Image> caw_bind_composition(const mayhem::ObjModel& model,const ResourceNode& ptl,const std::array<CawComposedGroup,11>& groups){
 if(!model.skeletalPose||ptl.method!="PTL"||(model.materials.size()!=10&&model.materials.size()!=11)||ptl.children.size()!=11)
  throw std::runtime_error("CAW base model/PTL unexpected");
 std::vector<Image> images(ptl.children.size());
 std::set<int> used;
 for(const auto& face:model.faces)if(face.textured){
  if(face.material>=ptl.children.size()||face.alternateMaterial>=model.materials.size())
   throw std::runtime_error("CAW face material out of range");
  const auto group=caw_material_group(model.materials[face.alternateMaterial]);
  auto stem=caw_key(ptl.children[face.material].name);
  if(!stem.ends_with(".tim"))throw std::runtime_error("CAW PTL entry not TIM");
  stem.resize(stem.size()-4);
  if(group<0||group!=caw_material_group(stem))throw std::runtime_error("CAW face/PTL group mismatch");
  const auto& im=groups[group].image;
  if(!im.width||!im.height||im.pixels.size()!=size_t(im.width)*im.height)throw std::runtime_error("CAW composed material unavailable");
  if(images[face.material].pixels.empty()){
   const auto original=decode_tim(ptl.children[face.material].original);
   if(original.width!=im.width||original.height!=im.height)throw std::runtime_error("CAW PTL dimensions mismatch");
   images[face.material]=im;
  }
  used.insert(group);
 }
 if(used.size()!=model.materials.size()||bool(used.count(1))!=!groups[1].indices.empty())throw std::runtime_error("CAW incomplete body material map");
 return images;
}
inline std::vector<mayhem::ObjTexture> caw_obj_textures(const ResourceNode& ptl,const std::vector<Image>& images){
 if(ptl.children.size()!=images.size()||images.size()!=11)throw std::runtime_error("CAW OBJ slot count");
 std::vector<mayhem::ObjTexture> out;
 for(size_t i=0;i<images.size();++i){
  if(images[i].pixels.empty()){if(i!=10)throw std::runtime_error("Missing CAW OBJ texture");break;}
  out.push_back({ptl.children[i].name,images[i]});
 }
 return out;
}

}
