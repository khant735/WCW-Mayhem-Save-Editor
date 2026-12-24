#pragma once
#include "resource_tree.hpp"
#include <array>
#include "caw_texture_labels.hpp"
#include "caw_archive_audit.hpp"
#include "caw_selector_context.hpp"
namespace wcw {
inline bool caw_archive(std::string_view n){auto k=caw_label_fold(n);return k=="caw.big"||k=="caw_psx.big";}
inline std::string caw_key(std::string_view n){auto k=caw_label_fold(n);while(!k.empty()&&(k.back()==' '||k.back()==0))k.pop_back();return k;}
inline const CawAuditPackage* caw_package_audit(unsigned crc,std::string_view package){
    auto k=caw_key(package);for(auto& p:caw_audit_packages)if(p.archive_crc==crc&&k==p.package)return &p;return nullptr;
}
inline char caw_comparison(unsigned crc,std::string_view package,std::size_t index,bool alternate=false){
    auto p=caw_package_audit(crc,package);if(!p)return '?';
    std::string_view states=alternate?p->alternate:p->states;return index<states.size()?states[index]:'?';
}
inline std::string caw_comparison_label(char state,bool prototype){
    switch(state){case 'I':return "Identical";case 'D':return "Modified storage / same decoded texture";case 'M':return "Modified";case 'X':return prototype?"Prototype-only key":"Retail-only key";default:return "Not compared";}
}
inline std::string caw_body(std::string_view package,std::string_view name){
    auto p=caw_key(package),k=caw_key(name);
    if(!caw_skin_menu_label(p).empty()){
        for(auto [prefix,part]:std::initializer_list<std::pair<const char*,const char*>>{
          {"hgu","Upper arm overlay"},{"hgd","Lower arm overlay"},{"amu","Upper arm"},{"amd","Lower arm"},{"lgf","Front leg"},{"lgb","Back leg"},{"bot","Boot"},{"hd","Head"},{"ch","Chest"},{"bk","Back"}})
          if(k.starts_with(prefix))return part;
    }
    if(p=="heads.psh")return "Head / hair / face accessory";
    if(p=="chests.psh")return "Chest";
    if(p=="backs.psh")return "Back";
    if(p=="arms.psh")return "Arm";
    if(p=="legs.psh")return "Leg";
    if(p=="boots.psh")return "Boot";
    return {};
}
inline const CawSelectorContext* caw_context(unsigned crc,std::string_view package,std::string_view name,std::size_t index,bool prototype,bool retail_code_verified){
 auto p=caw_key(package),k=caw_key(name);
 if(prototype){auto state=caw_comparison(crc,p,index);if(state!='I'&&state!='D')return nullptr;}
 else if(!retail_code_verified&&!caw_package_audit(crc,p))return nullptr;
 for(auto& item:caw_selector_contexts)if(p==item.package&&k==item.key)return &item;
 return nullptr;
}
// Preset source inspection, not a compositing recipe. Base packages and
// scoped native selector emissions are deliberately shown separately from
// claims about a fully assembled model.
inline constexpr std::array<std::string_view,12> caw_named_presets{
 "WASP","BIONIC","INVISIBLE","GRID","MAYHEM","SAMURAI","DEATH","DIABLO","HILLBILLY","NUKE","CICLOPE","REF"};
inline std::string_view caw_preset_base(std::string_view preset){
 for(size_t i=0;i<caw_named_presets.size();++i)if(preset==caw_named_presets[i]){
  constexpr std::array<std::string_view,4> special{"skin8.psh","skin9.psh","skin10.psh","skin11.psh"};
  return i<special.size()?special[i]:"skin1.psh";
 }
 return {}; // NONE inherits the current base and is not a fixed recipe.
}
inline bool caw_preset_ref(std::string_view refs,std::string_view preset){
 if(preset.empty())return false;
 while(!refs.empty()){
  auto split=refs.find(" / ");
  if(refs.substr(0,split)==preset)return true;
  if(split==std::string_view::npos)break;
  refs.remove_prefix(split+3);
 }
 return false;
}
inline bool caw_preset_source(unsigned crc,std::string_view package,std::string_view name,size_t index,
 bool prototype,bool retail_code_verified,std::string_view preset){
 auto base=caw_preset_base(preset);
 if(base.empty())return false;
 if(!prototype&&caw_key(package)==base&&(retail_code_verified||caw_package_audit(crc,package)))return true;
 auto context=caw_context(crc,package,name,index,prototype,retail_code_verified);
 return context&&caw_preset_ref(context->preset_refs,preset);
}
inline std::string caw_menu_identity(unsigned crc,std::string_view package,std::string_view name,std::size_t index,bool prototype,bool retail_code_verified){
    auto p=caw_key(package);
    if(prototype){auto state=caw_comparison(crc,p,index);if(state!='I'&&state!='D')return {};}
    else if(!retail_code_verified&&!caw_package_audit(crc,p))return {};
    auto skin=caw_skin_menu_label(p);if(skin=="GRID")skin+=" / Wireframe";
    return skin.empty()?caw_texture_menu_label(p,caw_key(name)):skin;
}
inline std::string caw_package_label(std::string_view p){
    auto key=caw_key(p);
    if(key=="all.pal")return "Shared CLUT bank (7 x 256 colours)";
    if(key.size()==8&&key.starts_with("pal")&&key.ends_with(".tim")&&key[3]>='0'&&key[3]<='6')return "Shared CLUT candidate "+key.substr(3,1)+" (TIM)";
    auto skin=caw_skin_menu_label(key);if(!skin.empty())return "Skin package"+std::string(skin=="GRID"?" / GRID (Wireframe)":" / "+skin);
    auto body=caw_body(key,{});return body.empty()?std::string{}:"CAW "+body+" textures";
}
// Return only a structurally verified external 256-colour table. No inferred assignment.
inline Bytes caw_external_palette(const ResourceNode& archive,unsigned i){
    if(i>=7)return {};
    
    for(auto& n:archive.children){
        auto k=caw_key(n.name);auto b=std::span<const std::uint8_t>(n.original);
        if(k=="all.pal"&&b.size()==7*512)return Bytes(b.begin()+i*512,b.begin()+(i+1)*512);
        if(k=="pal"+std::to_string(i)+".tim"&&b.size()>=532&&tex_le(b,0,4)==16&&tex_le(b,4,4)==9&&tex_le(b,8,4)==524&&tex_le(b,16,2)==256&&tex_le(b,18,2)==1)
            return Bytes(b.begin()+20,b.begin()+532);
    }return {};
}
inline Image caw_palette_preview(const ShppTexture& t,std::span<const std::uint8_t> palette){
    if(t.bpp!=8||palette.size()!=512)throw std::runtime_error("Unsupported CAW palette candidate");
    auto plane=t.pixels;plane.insert(plane.end(),palette.begin(),palette.end());
    return raw_texture(plane,t.width,t.height,t.stride,0,t.bpp,t.pixels.size());
}
}
