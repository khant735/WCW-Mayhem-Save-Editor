#pragma once
#include "caw_palette_bank.hpp"
#include <optional>
namespace wcw {
// Retail SLUS_009.63 0x8008AC80 / prototype PSX.EXE 0x8008F094.
// Table indexed by CAW record bytes +0x44 (body), +0x48 (hair).
inline constexpr std::array<std::array<unsigned,8>,3> caw_model_slots{{
 {30,30,29,28,27,26,25,24}, {44,44,43,42,41,40,39,38}, {37,37,36,35,34,33,32,31}
}};
inline constexpr std::array<std::string_view,3> caw_body_names{"Small","Large","Powerful"};
inline constexpr std::array<std::string_view,3> caw_model_families{"lu","at","po"};
inline constexpr std::array<std::string_view,8> caw_hair_names{
 "Bald","Close-shaven","Short hair","Flat top","Long hair","Mohawk","Ponytail","Afro"};
inline constexpr std::array<std::string_view,11> caw_material_groups{
 "cw_head1","cw_hair","cw_chest1","cw_back1","cw_armul","cw_armur",
 "cw_armdl","cw_armdr","cw_legf1","cw_legb1","cw_boot1"};
inline unsigned caw_model_slot(unsigned body,unsigned hair){
 if(body>=3||hair>=8)throw std::runtime_error("Invalid CAW body/hair selector");
 return caw_model_slots[body][hair];
}
inline std::string caw_model_name(unsigned body,unsigned hair){
 caw_model_slot(body,hair);
 return std::string(caw_model_families[body])+(hair>1?std::to_string(hair-1):"")+"_psx.p3o";
}
struct CawGeometry {unsigned body,hair;};
inline std::optional<CawGeometry> caw_geometry(std::string_view stem){
 auto k=caw_key(stem);
 for(unsigned b=0;b<3;++b)for(unsigned h=0;h<8;++h){
  auto name=caw_model_name(b,h);name.resize(name.size()-4);
  if(k==name)return CawGeometry{b,h};
 }
 return {};
}
inline std::string caw_geometry_label(CawGeometry g){
 caw_model_slot(g.body,g.hair);
 return "CAW "+std::string(caw_body_names[g.body])+" ("+std::string(caw_model_families[g.body])+") - "+
  (g.hair<2?"Bald / close-shaven":std::string(caw_hair_names[g.hair]))+" geometry";
}
inline int caw_material_group(std::string_view name){
 auto k=caw_key(name);
 for(unsigned i=0;i<caw_material_groups.size();++i)if(k==caw_material_groups[i])return int(i);
 return -1;
}
// Direct retail palette-loader operation (0x80057258). This is not
// the raw palette bank: only colours 2..33 are taken from the selected block.
// Do not infer that prototype's separate TIM loader behaves identically.
inline Bytes caw_retail_working_palette(const ResourceNode& archive,unsigned i){
 if(i>=7)return {};
 for(const auto& n:archive.children)if(caw_is_palette_bank(n)){
  Bytes result(n.original.begin(),n.original.begin()+512);
  std::copy_n(n.original.begin()+i*512+4,64,result.begin()+4);
  return result;
 }
 return {};
}
}
