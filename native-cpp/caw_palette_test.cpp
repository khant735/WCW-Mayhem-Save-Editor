#include "caw_palette_bank.hpp"
#include "png_core.hpp"
#include <fstream>
#include <iostream>
#include <iterator>
using namespace wcw;
static void check(bool b,const char* m){if(!b)throw std::runtime_error(m);}
template<class F> static void rejects(F f){bool rejected=false;try{f();}catch(const std::runtime_error&){rejected=true;}check(rejected,"Invalid input accepted");}
static ResourceNode archive(const char* file){
 std::ifstream in(file,std::ios::binary);check(bool(in),"Missing archive");
 Bytes b((std::istreambuf_iterator<char>(in)),{});TraversalBudget budget;return resource_tree(file,b,budget);
}
static const ResourceNode& member(const ResourceNode& a,const std::string& name){
 for(auto& c:a.children)if(caw_key(c.name)==name)return c;
 throw std::runtime_error("Missing "+name);
}
int main(int argc,char** argv){
 ResourceNode bank;bank.name="all.pal";bank.original.resize(3584);
 for(unsigned i=0;i<bank.original.size();++i)bank.original[i]=static_cast<std::uint8_t>(i*37+i/512);
 const auto snapshot=bank.original;auto v=caw_virtual_palettes(bank);
 Bytes joined;
 for(unsigned i=0;i<7;++i){
  check(v[i].original.size()==512&&v[i].name=="all_pal"+std::to_string(i)+".pal","Wrong virtual entry");
  joined.insert(joined.end(),v[i].original.begin(),v[i].original.end());
  auto im=caw_swatch(v[i].original);check(im.width==16&&im.height==16&&im.pixels.size()==256,"Wrong swatch");
  auto png=encode_png(im);check(png.size()>8&&png[0]==137&&png[1]=='P',"PNG export failed");
  auto tim=caw_reconstructed_tim(v[i].original);check(tim.size()==800&&caw_tim_clut(tim)==v[i].original,"TIM CLUT round trip");
  auto decoded=decode_tim(tim);check(decoded.width==16&&decoded.height==16,"TIM image dimensions");
  for(unsigned j=0;j<256;++j){auto c=caw_colour(v[i].original,j);check(decoded.pixels[j]==psx_color(c.word),"TIM ramp mismatch");auto p=decoded.pixels[j];p[3]=255;check(im.pixels[j]==p,"Opaque swatch mismatch");}
 }
 check(joined==snapshot&&bank.original==snapshot&&bank.children.empty(),"Original data or tree mutated");
 Bytes red(512);red[0]=31;red[1]=128;auto c=caw_colour(red,0);check(c.word==0x801f&&c.r==31&&c.g==0&&c.b==0&&c.stp==1,"RGB555/STP extraction");
 auto altered=red;altered[0]^=1;altered[1]^=1;auto diff=caw_palette_diff(red,altered);check(diff.bytes==2&&diff.words==1,"Comparison counts");
 check(caw_palette_diff(red,red).bytes==0,"Identical comparison");
 auto bad=bank;bad.original.pop_back();rejects([&]{caw_virtual_palettes(bad);});
 rejects([&]{caw_colour(red,256);});rejects([&]{caw_swatch(Bytes(511));});rejects([&]{caw_reconstructed_tim(Bytes(513));});
 auto tim=caw_reconstructed_tim(red);tim.pop_back();rejects([&]{caw_tim_clut(tim);});
 tim=caw_reconstructed_tim(red);tim[4]=8;rejects([&]{caw_tim_clut(tim);});
 check(caw_audited_palette_comparison(0,0,false).find("Not audited")!=std::string::npos,"Incorrect revision gate");
 check(caw_audited_palette_comparison(0xdbc10d70,0,true).find("2 bytes")!=std::string::npos,"Incorrect alternate comparison");
 if(argc==4){
  auto r=archive(argv[1]),p=archive(argv[2]),q=archive(argv[3]);auto& b=member(r,"all.pal");auto actual=caw_virtual_palettes(b);Bytes merged;
  for(unsigned i=0;i<7;++i){
   auto name="pal"+std::to_string(i)+".tim";
   auto a=caw_tim_clut(member(p,name).original),z=caw_tim_clut(member(q,name).original);
   auto d=caw_palette_diff(actual[i].original,a),e=caw_palette_diff(actual[i].original,z);
   check(d.bytes==0&&e.bytes==(i==0?2:0),"Prototype comparison differs from prior audit");
   check(caw_tim_clut(caw_reconstructed_tim(actual[i].original))==actual[i].original,"Actual export round trip");
   check(caw_swatch(actual[i].original).pixels.size()==256,"Actual swatch");
   merged.insert(merged.end(),actual[i].original.begin(),actual[i].original.end());
   std::cout<<i<<": prototype PSX "<<d.bytes<<" different bytes; prototype CAW "<<e.bytes<<" different bytes, "<<e.words<<" words\n";
  }
  check(merged==b.original&&b.children.empty(),"Actual source preservation");
 }
 std::cout<<"CAW virtual palettes, swatches, RGB555/STP, PNG/TIM, comparison and malformed input tests passed\n";
}
