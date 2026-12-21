#include "p3o_audit.hpp"
#include <iostream>
using namespace mayhem;
namespace {
void put16(wcw::Bytes& b,size_t p,unsigned v){b.at(p)=uint8_t(v);b.at(p+1)=uint8_t(v>>8);}
void put32(wcw::Bytes& b,size_t p,unsigned v){put16(b,p,v);put16(b,p+2,v>>16);}
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
wcw::Bytes sample(){
 // Synthetic geometry only; this does not establish the real Mayhem format.
 constexpr unsigned v=36,i=68,p=84,q=176,e=268;
 wcw::Bytes b(e+1,0);put16(b,0,0x0163);put16(b,2,1);put16(b,4,2);put16(b,6,12);
 for(unsigned j=0;j<5;++j)put32(b,8+j*4,std::array{v,i,p,q,e}[j]);
 const int xyz[4][3]={{-100,-100,-40},{100,-100,40},{-100,100,15},{100,100,-15}};
 for(unsigned j=0;j<4;++j){for(unsigned k=0;k<3;++k)put16(b,v+j*8+k*2,unsigned(xyz[j][k]));put16(b,v+j*8+6,j==1?0xabcd:0);}
 put16(b,i,0);put16(b,i+2,1);put16(b,i+4,2);put16(b,i+6,0xcdcd);
 put16(b,i+8,0);put16(b,i+10,1);put16(b,i+12,2);put16(b,i+14,3);
 b[p+7]=b[q+7]=0x34;b[p+40+7]=b[q+40+7]=0x3c;
 return b;
}
template<class F> void rejects(F f,const char* message){try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error(message);}
size_t visible(const wcw::Image& im){return std::count_if(im.pixels.begin(),im.pixels.end(),[](auto c){return c[0]!=24||c[1]!=24||c[2]!=24;});}
}
int main(){
 try{
  auto b=sample();const auto before=b;
  auto m=decodeP3OLayout(b);auto t=probeP3OTopology(b,m);
  require(m.vertices.size()==4&&m.vertices[0][0]==-100&&m.fourthWords[1]==0xabcd,"signed/raw vertex fields");
  require(t.faces.size()==2&&t.triangles==1&&t.quads==1&&t.divisor==1,"paired triangle/quad");
  require(t.faces[1].indices[3]==3,"quad index");
  require(visible(renderP3O(m,t,{},P3OView::Original))>0,"original dots");
  auto points=renderP3O(m,t,{},P3OView::Points);
  auto orbit=renderP3O(m,t,{90,0,1},P3OView::Points);
  auto zoom=renderP3O(m,t,{25,15,1.25},P3OView::Points);
  require(points.pixels!=orbit.pixels&&points.pixels!=zoom.pixels,"camera changes projection");
  const auto wire=renderP3O(m,t,{},P3OView::CandidateWire);
  const auto solid=renderP3O(m,t,{},P3OView::CandidateSolid);
  require(visible(wire)>visible(points)&&visible(solid)>visible(wire),"wire and filled geometry");
  require(b==before,"input bytes unchanged");
  for(unsigned scale:{4u,8u}){
   b=sample();for(unsigned pos:{70u,72u,78u,80u,82u})put16(b,pos,p3o_u16(b,pos)*scale);
   t=probeP3OTopology(b,decodeP3OLayout(b));
   require(t.faces.size()==2&&t.divisor==scale,"offset index normalization");
  }
  b=sample();b.insert(b.begin()+68,16*8,0);
  for(unsigned j=1;j<5;++j)put32(b,8+4*j,std::array{36u,68u,84u,176u,268u}[j]+128);
  for(unsigned pos:{70u,72u,78u,80u,82u})put16(b,pos+128,p3o_u16(b,pos+128)*4);
  t=probeP3OTopology(b,decodeP3OLayout(b));require(t.faces.empty()&&t.reason.find("Ambiguous")!=std::string::npos,"ambiguous indices");
  b=sample();b[176+7]=0x3c;t=probeP3OTopology(b,decodeP3OLayout(b));
  require(t.faces.empty(),"wrong second packet opcode");
  require(renderP3O(m,t,{},P3OView::CandidateWire).pixels==points.pixels,"fallback dots");
  require(renderP3O(m,t,{},P3OView::CandidateSolid).pixels==points.pixels,"solid fallback dots");
  b=sample();put16(b,70,99);require(probeP3OTopology(b,decodeP3OLayout(b)).faces.empty(),"out of bounds index");
  b=sample();put16(b,74,0x1234);require(probeP3OTopology(b,decodeP3OLayout(b)).faces.empty(),"triangle padding");
  b=sample();put32(b,24,267);rejects([&]{decodeP3OLayout(b);},"unequal sections");
  for(size_t length=0;length<268;++length){
   auto invalid=sample();invalid.resize(length);
   rejects([&]{decodeP3OLayout(invalid);},"truncation accepted");
  }
  b=sample();put32(b,12,35);rejects([&]{decodeP3OLayout(b);},"unordered sections");
  b=sample();put32(b,12,67);rejects([&]{decodeP3OLayout(b);},"coordinate stride");
  b=sample();put32(b,12,36);rejects([&]{decodeP3OLayout(b);},"empty vertices");
  b=sample();b[0]=0;rejects([&]{decodeP3OLayout(b);},"wrong magic");
  require(p3oReport(before,m,probeP3OTopology(before,m)).find("Fourth-word distinct values: 2")!=std::string::npos,"report");
  std::ostringstream report;P3OAuditCounts counts;
  p3o_audit_header(report);p3o_audit_entry(report,counts,"sample.p3o",before);
  p3o_audit_entry(report,counts,"bad.p3o",std::span<const uint8_t>(before).first(20));
  require(counts.inspected==2&&counts.parsed==1&&counts.candidates==1,"audit counts");
  std::istringstream in(report.str());std::string row;unsigned rows=0;
  while(std::getline(in,row)){require(std::count(row.begin(),row.end(),'\t')==15,"audit TSV fields");++rows;}
  require(rows==3,"audit TSV row count");
  std::cout<<"Synthetic P3O layout, candidate topology, camera, wire/solid, bounds and fallback tests passed.\n";
  return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
