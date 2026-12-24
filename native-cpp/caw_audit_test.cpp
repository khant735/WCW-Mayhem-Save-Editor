#include "caw_audit.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
using namespace wcw;
static void check(bool b){if(!b)throw std::runtime_error("CAW audit test failed");}
int main(int argc,char**argv){
 check(caw_archive("CAW.BIG")&&caw_archive("caw_psx.big")&&!caw_archive("MOTEX.BIG"));
 check(caw_key("HD1 ")=="hd1");
 check(caw_menu_identity(0xdbc10d70,"heads.psh","hd1 ",0,false,false)=="GENERIC");
 check(caw_menu_identity(0xdbc10d70,"skin11.psh","bk11",2,false,false)=="GRID / Wireframe");
 check(caw_menu_identity(0x4f4d5f28,"heads.psh","hda7",0,true,false)=="GREY BEARD");
 check(caw_menu_identity(0x4f4d5f28,"heads.psh","hd10",1,true,false)=="REF");
 check(caw_comparison(0xdbc10d70,"skin9.psh",0)=='X');
 check(caw_context(0xdbc10d70,"heads.psh","hda7",0,false,false)&&std::string(caw_context(0xdbc10d70,"heads.psh","hda7",0,false,false)->categories)=="Facial hair");
 check(caw_context(0x4f4d5f28,"heads.psh","hda7",0,true,false));
 check(!caw_context(0x4f4d5f28,"heads.psh","hg17",137,true,false));
 check(caw_context(0xdbc10d70,"skin11.psh","bk11",2,false,false)&&std::string(caw_context(0xdbc10d70,"skin11.psh","bk11",2,false,false)->preset_refs)=="GRID");
 check(caw_preset_base("REF")=="skin1.psh"&&caw_preset_base("WASP")=="skin8.psh"&&caw_preset_base("NONE").empty());
 check(caw_preset_ref("MAYHEM / REF / SAMURAI","REF")&&!caw_preset_ref("MAYHEM / REF / SAMURAI","RE"));
 check(caw_preset_source(0xdbc10d70,"skin1.psh","bk1",0,false,false,"REF"));
 check(caw_preset_source(0xdbc10d70,"arms.psh","acd5",0,false,false,"REF"));
 check(!caw_preset_source(0x123,"arms.psh","acd5",0,false,false,"REF"));
 check(!caw_preset_source(0x4f4d5f28,"skin8.psh","bk8",0,true,false,"WASP"));
 check(caw_comparison(123,"heads.psh",0)=='?');
 check(caw_comparison(0xdbc10d70,"heads.psh",999)=='?');
 ResourceNode fixture;fixture.name="CAW_PSX.BIG";ResourceNode bank;bank.name="all.pal";bank.original.resize(3584);bank.original[512]=42;fixture.children.push_back(bank);
 auto pal=caw_external_palette(fixture,1);check(pal.size()==512&&pal[0]==42&&caw_external_palette(fixture,7).empty());
 ShppTexture t{0xc1,1,1,8,2,256,0,0,0,{1,0}};pal[2]=31;auto im=caw_palette_preview(t,pal);check(im.pixels.at(0)[0]==255);
 for(int j=1;j<argc;++j){
  std::ifstream f(argv[j],std::ios::binary);Bytes data((std::istreambuf_iterator<char>(f)),{});
  unsigned crc=caw_revision_crc(data);TraversalBudget budget;auto r=resource_tree("CAW_PSX.BIG",data,budget);
  check(r.error.empty());std::size_t count=0,identified=0;std::map<char,unsigned> states;
  for(auto& package:r.children)if(package.method=="SHPP"){
   auto audit=caw_package_audit(crc,package.name);check(audit&&std::string_view(audit->states).size()==package.children.size());
   for(auto& child:package.children){check(child.error.empty());auto s=caw_comparison(crc,package.name,child.shpp_index);check(s!='?');++states[s];auto tex=shpp_texture(child.original);check(tex.preview(child.original).pixels.size()==tex.width*tex.height);
    if(!caw_menu_identity(crc,package.name,child.name,child.shpp_index,crc!=0xdbc10d70,false).empty())++identified;
    ++count;
   }
  }
  for(unsigned i=0;i<7;++i)check(caw_external_palette(r,i).size()==512);
  std::cout<<argv[j]<<": "<<count<<" decoded records, "<<identified<<" menu associations, "<<states['I']<<" identical, "<<states['M']<<" modified decoded content, "<<states['D']<<" modified storage only, "<<states['X']<<" scoped-exclusive\n";
 }
}
