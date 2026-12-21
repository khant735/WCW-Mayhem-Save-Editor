#include "p3o_dotgrx.hpp"
#include <iostream>
using namespace mayhem;
static void put16(wcw::Bytes& b,size_t p,unsigned v){b.at(p)=uint8_t(v);b.at(p+1)=uint8_t(v>>8);}
static void put32(wcw::Bytes& b,size_t p,unsigned v){put16(b,p,v);put16(b,p+2,v>>16);}
static void need(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
template<class F>static void fails(F f){try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error("Invalid P3O accepted");}
static wcw::Bytes sample(){
 wcw::Bytes b(256,0);
 put16(b,0,0x0163);put16(b,2,1);put16(b,6,4);put16(b,8,64);put16(b,12,104);
 put32(b,22,0x12345678);b[26]=0;b[27]=1;
 put16(b,28,4);put16(b,32,64);put16(b,36,104);
 put16(b,40,1);put16(b,42,200);
 const int coords[4][3]={{-200,-200,0},{200,-200,0},{-200,200,0},{200,200,0}};
 for(unsigned i=0;i<4;++i)for(unsigned k=0;k<3;++k)put16(b,64+i*8+k*2,unsigned(coords[i][k]));
 for(unsigned i=0;i<4;++i){b[104+12+i*12]=uint8_t(i*8);b[105+12+i*12]=uint8_t(i*4);}
 for(unsigned i=0;i<4;++i)put16(b,200+i*2,i*4);
 return b;
}
int main(){
 try{
  const auto bytes=sample(),unchanged=bytes;
  auto m=decodeDotGrxP3O(bytes);
  need(m.vertices.size()==4&&m.faces.size()==1&&m.textureCount==1,"fixture decode");
  need(m.vertices[0][0]==-200&&m.faces[0].index==std::array<uint32_t,4>{2,0,1,3},"dotGrx quad order");
  need(std::abs(m.faces[0].uv[0][0]+0.25)<1e-9,"dotGrx UV ordering");
  wcw::Image tex{2,2,{{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,0,255}}};
  auto flat=renderDotGrxP3O(m,{0,0,1},false);
  auto textured=renderDotGrxP3O(m,{0,0,1},false,&tex);
  auto wire=renderDotGrxP3O(m,{0,0,1},true);
  need(textured.pixels!=flat.pixels&&wire.pixels!=flat.pixels,"flat/textured/wire images");
  need(bytes==unchanged,"source mutation");
  auto b=sample();put16(b,200,3);fails([&]{decodeDotGrxP3O(b);});
  b=sample();put16(b,200,1000);fails([&]{decodeDotGrxP3O(b);});
  b=sample();b.resize(200);fails([&]{decodeDotGrxP3O(b);});
  b=sample();put16(b,12,230);fails([&]{decodeDotGrxP3O(b);});
  b=sample();put16(b,2,0xffff);fails([&]{decodeDotGrxP3O(b);});
  for(unsigned size=0;size<44;++size){b=sample();b.resize(size);fails([&]{decodeDotGrxP3O(b);});}
  need(dotGrxReport(m).find("unverified")!=std::string::npos,"clear provisional disclaimer");
  std::cout<<"dotGrx compatible quad, UV, textured raster, bounds, no-mutation tests passed.\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
