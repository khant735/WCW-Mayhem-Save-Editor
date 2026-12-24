// Diagnostic only: renders from user-mounted archives; no disc data bundled.
#include "caw_composition.hpp"
#include "p3o_render.hpp"
#include <fstream>
#include <iostream>
using namespace wcw;
using namespace mayhem;
static Bytes read(const char* n){std::ifstream f(n,std::ios::binary);if(!f)throw std::runtime_error("Missing input");return Bytes(std::istreambuf_iterator<char>(f),{});}
static std::span<const uint8_t> member(std::span<const uint8_t> b,std::string_view name){for(auto e:big_entries(b,true))if(caw_key(e.name)==name)return b.subspan(e.offset,e.size);throw std::runtime_error("Missing original member");}
int main(int argc,char**argv){try{
 if(argc!=4){std::cerr<<"Usage: preview CAW_PSX.BIG MOTEX.BIG output_directory\n";return 2;}
 auto ab=read(argv[1]),mb=read(argv[2]);TraversalBudget a,p;auto archive=resource_tree("CAW_PSX.BIG",ab,a),ptl=resource_tree("AT_psx.ptl",member(mb,"at_psx.ptl"),p);
 std::filesystem::create_directories(argv[3]);
 for(auto& r:caw_reconstructed_recipes)for(unsigned body=0;body<3;++body){
  auto groups=caw_compose_preset(archive,r,0,1);auto m=decodeObjP3O(member(mb,caw_model_name(body,0)));auto images=caw_bind_composition(m,ptl,groups);
  for(unsigned view=0;view<2;++view){P3OCamera cam;cam.yaw=view?180:0;cam.pitch=0;
   auto shot=renderObjP3O(m,cam,ObjView::Textured,images,TextureFilter::Nearest,false,0,{},nullptr,512,512,true);
   auto data=encode_png(shot);auto path=std::filesystem::path(argv[3])/(std::string(r.key)+"-"+std::to_string(body)+"-"+std::to_string(view)+".png");
   std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(data.data()),data.size());if(!out)throw std::runtime_error("Preview write failed");
  }
 }
 return 0;
 }catch(const std::exception&e){std::cerr<<e.what()<<"\n";return 1;}}
