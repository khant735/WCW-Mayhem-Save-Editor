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
 for(auto& r:caw_composition_recipes){check(r.palette==1&&r.prototype_reference,"Replay flags");check(r.groups[1].layers.size()==0,"Hairless base");}
 if(argc==5){
  auto r=read(argv[1]),p=read(argv[2]),rm=read(argv[3]),pm=read(argv[4]);
  TraversalBudget rb,pb;auto retail=resource_tree("CAW_PSX.BIG",r,rb),proto=resource_tree("CAW_PSX.BIG",p,pb);
  for(auto& recipe:caw_composition_recipes){
   auto a=caw_compose_preset(retail,recipe),b=caw_compose_preset(proto,recipe);
   for(unsigned g=0;g<11;++g)check(a[g].indices==b[g].indices&&a[g].image.pixels==b[g].image.pixels,"Prototype reference differs");
   if(std::string_view(recipe.key)=="ref"){
    check(std::all_of(a[0].image.pixels.begin(),a[0].image.pixels.end(),[](auto pixel){return pixel[3]!=0;}),"REF face alpha: active skin CLUT required");
   }
   for(auto* motex:{&rm,&pm}){
    TraversalBudget budget;auto ptl=resource_tree("AT_psx.ptl",member(*motex,"at_psx.ptl"),budget);
    for(unsigned body=0;body<3;++body){
     auto m=mayhem::decodeObjP3O(member(*motex,caw_model_name(body,0)));
     auto images=caw_bind_composition(m,ptl,a);
     check(images.size()==11&&images[10].pixels.empty(),"Incorrect PTL slot count");
    }
   }
   std::cout<<recipe.key<<": 10 native index planes matched in each revision; all 3 body maps passed\n";
  }
  auto bad=retail;bad.original[0]^=1;rejected=false;
  try{caw_compose_preset(bad,caw_composition_recipes[0]);}catch(const std::runtime_error&){rejected=true;}
  check(rejected,"Unaudited archive accepted");
 }
 std::cout<<"CAW composition tests passed\n";
}
