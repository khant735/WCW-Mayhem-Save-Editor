#include "caw_model.hpp"
#include "p3o_obj.hpp"
#include <iostream>
#include <fstream>
#include <set>
using namespace wcw;
static void check(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
static Bytes read(const char* path){std::ifstream s(path,std::ios::binary);check(bool(s),"Missing original file");return Bytes(std::istreambuf_iterator<char>(s),{});}
static std::span<const uint8_t> member(std::span<const uint8_t> b,std::string_view name){
 for(auto e:big_entries(b,true))if(caw_key(e.name)==name)return b.subspan(e.offset,e.size);
 throw std::runtime_error("Missing member "+std::string(name));
}
static std::string link_name(std::span<const uint8_t> b,unsigned slot,unsigned field){
 auto off=tex_le(b,slot*12+field,4);
 check(off>=2304&&off<b.size(),"Invalid LINKINFO offset");
 std::string s;
 while(off<b.size()&&b[off])s+=char(b[off++]);
 check(off<b.size(),"Unterminated LINKINFO name");
 return caw_key(s);
}
int main(int argc,char** argv){
 std::set<unsigned> slots;std::set<std::string> names;
 for(unsigned b=0;b<3;++b)for(unsigned h=0;h<8;++h){
  slots.insert(caw_model_slot(b,h));auto name=caw_model_name(b,h);names.insert(name);
  auto x=caw_geometry(name.substr(0,name.size()-4));
  check(x&&x->body==b&&x->hair==(h==1?0:h),"Geometry round trip");
 }
 check(slots.size()==21&&names.size()==21&&*slots.begin()==24&&*slots.rbegin()==44,"CAW slots");
 check(caw_model_name(0,2)=="lu1_psx.p3o"&&caw_model_name(1,7)=="at6_psx.p3o"&&caw_model_name(2,0)=="po_psx.p3o","Body/hair mapping");
 check(!caw_geometry("lu7_psx")&&!caw_geometry("ta_psx")&&!caw_geometry("at1_other"),"Non-CAW label");
 check(caw_material_group("CW_ARMDR")==7&&caw_material_group("cw_hair")==1&&caw_material_group("head")==-1,"Material group");
 bool rejected=false;try{caw_model_slot(3,0);}catch(const std::runtime_error&){rejected=true;}check(rejected,"Invalid slot");
 ResourceNode archive,pal;pal.name="all.pal";pal.original.resize(3584);
 for(unsigned i=0;i<3584;++i)pal.original[i]=uint8_t(i*31+i/512);
 archive.children.push_back(pal);
 auto base=caw_working_palette(archive,0);check(base==Bytes(pal.original.begin(),pal.original.begin()+512),"Base CLUT");
 for(unsigned i=1;i<7;++i){
  auto p=caw_working_palette(archive,i);check(p.size()==512,"Working palette size");
  for(unsigned j=0;j<512;++j)check(p[j]==pal.original[(j>=4&&j<68?512*i:0)+j],"Palette splice");
 }
 check(caw_working_palette(archive,7).empty()&&archive.children[0].original==pal.original,"Palette input preservation");
 // The prototype TIM packaging produces exactly the same working CLUTs.
 ResourceNode prototype;
 for(unsigned i=0;i<7;++i){
  ResourceNode n;n.name="pal"+std::to_string(i)+".tim";
  n.original=caw_reconstructed_tim(std::span<const uint8_t>(pal.original).subspan(i*512,512));
  prototype.children.push_back(std::move(n));
 }
 for(unsigned i=0;i<7;++i)check(caw_working_palette(prototype,i)==caw_working_palette(archive,i),"Prototype CLUT packaging");
 check(caw_verified_working_palettes(0xdbc10d70u)&&caw_verified_working_palettes(0x4f4d5f28u)&&!caw_verified_working_palettes(0xb22b51eau),"Archive gate");
 if(argc==8){
  TraversalBudget rb,pb;
  auto ra=resource_tree("CAW_PSX.BIG",read(argv[6]),rb);
  auto pa=resource_tree("CAW_PSX.BIG",read(argv[7]),pb);
  for(unsigned i=0;i<7;++i)check(caw_working_palette(ra,i).size()==512&&caw_working_palette(ra,i)==caw_working_palette(pa,i),"Original retail/prototype working CLUTs differ");
  std::cout<<"All seven original native working CLUTs are identical across revisions.\n";
 }
 if(argc==6||argc==8){
  auto r=read(argv[1]),p=read(argv[2]),fs=read(argv[3]);
  auto rt=read(argv[4]),pt=read(argv[5]);
  auto links=member(fs,"linkinfo.pln");
  for(unsigned b=0;b<3;++b)for(unsigned h=0;h<8;++h){
   unsigned slot=caw_model_slot(b,h);auto name=caw_model_name(b,h);
   check(tex_le(r,0x7b480+b*32+h*4,4)==slot&&tex_le(p,0x7f894+b*32+h*4,4)==slot,"Original executable selector");
   check(link_name(links,slot,0)==name&&link_name(links,slot,8)=="at_psx.ptl","Original LINKINFO");
   for(auto* archive:{&rt,&pt}){
    auto model=mayhem::decodeObjP3O(member(*archive,name));
    std::set<int> groups;
    for(auto& m:model.materials){auto group=caw_material_group(m);check(group>=0,"Unknown CAW material");groups.insert(group);}
    check(groups.size()==(h>1?11:10)&&groups.count(1)==(h>1?1:0),"Hair material group");
    check(!model.vertices.empty()&&!model.faces.empty(),"Empty CAW geometry");
   }
  }
  std::cout<<"Both original executable tables, LINKINFO and 42 full P3O models passed (24 selections per revision).\n";
 }
 std::cout<<"CAW native geometry and native working palette tests passed\n";
}
