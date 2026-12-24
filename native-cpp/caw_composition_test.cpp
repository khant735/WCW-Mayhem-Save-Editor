#include "caw_composition.hpp"
#include <fstream>
#include <iostream>
using namespace wcw;
static void check(bool b,const char* what){if(!b)throw std::runtime_error(what);}
static Bytes read(const char* path){std::ifstream f(path,std::ios::binary);check(bool(f),"Missing input");return Bytes(std::istreambuf_iterator<char>(f),{});}
static std::span<const uint8_t> member(std::span<const uint8_t> b,std::string_view name){
 for(auto e:big_entries(b,true))if(caw_key(e.name)==name)return b.subspan(e.offset,e.size);
 throw std::runtime_error("Missing original model");
}
int main(int argc,char** argv){
 Bytes d{9,9,9,9,9,9},s{0,1,2,3,4,5};caw_overlay(d,s,2,3,1,2);
 check(d==Bytes({0,9,9,9,4,5}),"Index 1 skip, index 0 copy, clear-row range");check(s==Bytes({0,1,2,3,4,5}),"Source mutated");
 bool rejected=false;try{caw_overlay(d,s,2,3,3,4);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Invalid rows accepted");
 check(caw_composition_recipe("caw:ref")&&!caw_composition_recipe("caw:none")&&!caw_composition_recipe("ref"),"Preset IDs");
 check(std::size(caw_composition_recipes)==12,"Preset count");
 for(unsigned b=0;b<3;++b)for(unsigned h=0;h<8;++h){
  auto id=caw_variant_key("caw:ref",b,h);auto v=caw_variant(id);
  check(v&&v->body==b&&v->hair==h&&caw_composition_recipe(id)==caw_composition_recipe("caw:ref"),"Variant key roundtrip");
 }
 check(!caw_composition_recipe("caw:ref@3-0")&&!caw_composition_recipe("caw:ref@1-8"),"Invalid variant accepted");

 for(auto& r:caw_composition_recipes){
  check(r.palette==1&&r.prototype_reference,"Replay flags");check(r.groups[1].layers.size()==0,"Hairless base");
  auto i=caw_recipe_index(r);
  check(caw_hair_recipes[i][0][0].crc==r.groups[0].crc,"Bald recipe differs");
  for(unsigned h=0;h<8;++h){
   check(caw_hair_available(r,h,false)&&caw_hair_available(r,h,true)==(h!=5),"Hair revision gate");
   check(caw_hair_recipes[i][h][1].layers.size()==(h<2?0:1),"Hair material recipe");
  }
 }
 check(std::size(caw_reconstructed_recipes)==2&&caw_all_recipes().size()==14,"Reconstructed group count");
 check(!caw_composition_recipe("caw:ref@1-0-2")&&!caw_composition_recipe("caw:damian@1-0-0")&&!caw_composition_recipe("caw:super-calo@1-0-7"),"Invalid palette accepted");
 std::set<std::string> appearanceKeys;
 for(auto& recipe:caw_reconstructed_recipes)for(unsigned b=0;b<3;++b)for(unsigned h=0;h<8;++h)for(unsigned p=1;p<=6;++p){
  auto id=caw_variant_key("caw:"+std::string(recipe.key),b,h,p);auto v=caw_variant(id);
  check(v&&v->body==b&&v->hair==h&&v->palette==p&&caw_composition_recipe(id)==&recipe&&caw_is_reconstructed(id),"Reconstruction variant roundtrip");
  check(appearanceKeys.insert(id).second,"Reconstructed appearance key collision");
 }
 check(appearanceKeys.size()==288,"Reconstructed variant count");
 if(argc==5){
  auto r=read(argv[1]),p=read(argv[2]),rm=read(argv[3]),pm=read(argv[4]);
  TraversalBudget rb,pb;auto retail=resource_tree("CAW_PSX.BIG",r,rb),proto=resource_tree("CAW_PSX.BIG",p,pb);
  for(auto& recipe:caw_composition_recipes){
   auto a=caw_compose_preset(retail,recipe),b=caw_compose_preset(proto,recipe);
   for(unsigned g=0;g<11;++g)check(a[g].indices==b[g].indices&&a[g].image.pixels==b[g].image.pixels,"Prototype reference differs");
   if(std::string_view(recipe.key)=="ref"){
    check(std::all_of(a[0].image.pixels.begin(),a[0].image.pixels.end(),[](auto pixel){return pixel[3]!=0;}),"REF face alpha: active skin CLUT required");
   }
   for(unsigned hair=0;hair<8;++hair){
    auto rplanes=caw_compose_preset(retail,recipe,hair);
    for(unsigned rev=0;rev<2;++rev){
     if(!caw_hair_available(recipe,hair,rev==1)){
      bool rejected=false;try{caw_compose_preset(proto,recipe,hair);}catch(const std::runtime_error&){rejected=true;}
      check(rejected,"Unverified prototype hairstyle accepted");continue;
     }
     auto planes=rev?caw_compose_preset(proto,recipe,hair):rplanes;
     for(unsigned g=0;g<11;++g)check(planes[g].indices==rplanes[g].indices&&planes[g].image.pixels==rplanes[g].image.pixels,"Hair replay differs");
     auto& motex=rev?pm:rm;
     TraversalBudget budget;auto ptl=resource_tree("AT_psx.ptl",member(motex,"at_psx.ptl"),budget);
     for(unsigned body=0;body<3;++body){
      auto m=mayhem::decodeObjP3O(member(motex,caw_model_name(body,hair)));
      auto images=caw_bind_composition(m,ptl,planes);
      check(images.size()==11&&images[10].pixels.empty()==(hair<2),"Incorrect hair PTL slot");
     }
    }
   }
   std::cout<<recipe.key<<": 24 retail and 21 prototype body/hair maps passed\n";
  }
  for(auto& recipe:caw_reconstructed_recipes){
   unsigned cases=0;
   for(unsigned hair=0;hair<8;++hair)for(unsigned palette=1;palette<=6;++palette){
    auto rplanes=caw_compose_preset(retail,recipe,hair,palette);
    for(unsigned rev=0;rev<2;++rev){
     if(!caw_hair_available(recipe,hair,rev==1)){bool denied=false;try{caw_compose_preset(proto,recipe,hair,palette);}catch(const std::runtime_error&){denied=true;}check(denied,"Unverified prototype hairstyle accepted");continue;}
     auto planes=rev?caw_compose_preset(proto,recipe,hair,palette):rplanes;
     for(unsigned g=0;g<11;++g)check(planes[g].indices==rplanes[g].indices&&planes[g].image.pixels==rplanes[g].image.pixels,"Reconstructed prototype mismatch");
     auto& motex=rev?pm:rm;TraversalBudget budget;auto ptl=resource_tree("AT_psx.ptl",member(motex,"at_psx.ptl"),budget);
     for(unsigned body=0;body<3;++body){
      auto m=mayhem::decodeObjP3O(member(motex,caw_model_name(body,hair)));
      auto images=caw_bind_composition(m,ptl,planes);
      auto tex=caw_obj_textures(ptl,images);check(tex.size()==(hair<2?10:11),"Reconstructed OBJ texture slots");
      if(body==1&&palette==1){auto bundle=mayhem::makeObjBundle(m,"reconstructed",tex);check(bundle.unmapped==0&&bundle.mapped>0&&bundle.pngs.size()==tex.size(),"Reconstructed OBJ bundle");}
      ++cases;
     }
    }
   }
   check(cases==270,"Reconstruction body/hair/palette tests");std::cout<<recipe.key<<": "<<cases<<" verified appearance maps, OBJ bundles passed\n";
  }
  auto bad=retail;bad.original[0]^=1;rejected=false;
  try{caw_compose_preset(bad,caw_composition_recipes[0]);}catch(const std::runtime_error&){rejected=true;}
  check(rejected,"Unaudited archive accepted");
 }
 std::cout<<"CAW composition tests passed\n";
}
