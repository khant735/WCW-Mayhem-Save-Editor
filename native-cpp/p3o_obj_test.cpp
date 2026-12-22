#include "p3o_obj.hpp"
#include <iostream>
using namespace mayhem;
static void put(wcw::Bytes& b,size_t p,unsigned v,unsigned n=2){for(unsigned i=0;i<n;++i)b.at(p+i)=uint8_t(v>>(8*i));}
static void need(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
template<class F>static void fails(F f){try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error("Invalid input accepted");}
static wcw::Bytes sample(unsigned header){
 const unsigned v=header+36,idx=v+32,packet=idx+16,second=packet+92,tail=second+92;
 wcw::Bytes b(tail+16,0);
 put(b,0,0x163);put(b,2,1);put(b,4,2);put(b,6,4);
 for(unsigned i=0;i<5;++i)put(b,8+i*4,std::array<unsigned,5>{v,packet,packet,second,tail}[i],4);
 b[header-1]=1;
 put(b,header,4,4);put(b,header+4,v,4);put(b,header+8,packet,4);
 put(b,header+12,0);put(b,header+14,1);put(b,header+16,idx,4);
 put(b,header+24,1);put(b,header+26,1);put(b,header+28,idx+8,4);put(b,header+32,52,4);
 put(b,v,static_cast<unsigned>(-200));put(b,v+8,200);put(b,v+16+2,200);put(b,v+24,200);put(b,v+24+2,200);
 for(unsigned i=0;i<4;++i){put(b,idx+i*2,i*4);if(i<3)put(b,idx+8+i*2,i*4);}
 for(auto p:{packet,second}){b[p+7]=0x3c;b[p+52+7]=0x34;for(unsigned i=0;i<4;++i){b[p+12+i*12]=uint8_t(i*8);b[p+13+i*12]=uint8_t(i*4);}}
 b[tail]='m';b[tail+1]='a';b[tail+2]='t';return b;
}
int main(){try{
 for(unsigned header:{32u,36u}){
  auto b=sample(header),original=b;auto m=decodeObjP3O(b);
  need(m.vertices.size()==4&&m.groups.size()==1&&m.faces.size()==2,"counts");
  need(m.vertices[0][0]==-200&&m.faces[0].index==std::array<unsigned,4>{2,0,1,3},"coordinates/winding");
  need(m.faces[0].uv[0][0]==16&&m.faces[1].count==3,"uv/triangle");
  wcw::Image im{32,16,std::vector<wcw::Pixel>(512,{255,128,0,255})};
  auto x=makeObjBundle(m,"fixture",{{"mat.tim",im}});
  need(x.mapped==2&&x.pngs.size()==1&&x.obj.find("f 3/1 1/2 2/3 4/4")!=std::string::npos,"OBJ indexing");
  need(x.obj.find("f 1/5 2/6 3/7")!=std::string::npos&&x.obj.find("vt 0.5 0.5")!=std::string::npos,"triangle UV");
  need(x.mtl.find("map_Kd fixture_tim_0_mat%2Etim.png")!=std::string::npos,"MTL candidate");
  auto y=makeObjBundle(m,"fixture",{});need(y.unmapped==2&&y.mtl.find("map_Kd")==std::string::npos,"unmapped");
  auto z=makeObjBundle(m,"fixture",{{"mat.tim",im},{"MAT.tim",im}});need(z.mapped==0&&z.pngs.size()==2,"ambiguous name");
  need(b==original,"original mutated");
  auto bad=b;put(bad,header+36+32,3);fails([&]{decodeObjP3O(bad);});
  bad=b;bad.resize(40);fails([&]{decodeObjP3O(bad);});
  bad=b;bad[header+36+48+7]=0x20;fails([&]{decodeObjP3O(bad);});
 }
 std::cout<<"P3O/OBJ indexed quad, triangle, UV, material matching and bounds tests passed.\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
