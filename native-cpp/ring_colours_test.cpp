#include "ring_colours.hpp"
#include "p3o_gpu_scene.hpp"
#include "big_core.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool b,const char* what){if(!b)throw std::runtime_error(what);}
static RingAssembly synthetic(){
 RingAssembly a; // no game asset: generic 12 small quads with anchors
 a.textures.push_back({2,1,{{225,200,100,255},{0,0,0,0}}});
 for(size_t i=0;i<ringParts;++i){
  const size_t c=i/3,l=i%3;int x=(c==0||c==3)?200:-200,z=c<2?200:-200,y=160-int(l)*40;
  auto n=unsigned(a.model.vertices.size());
  a.model.vertices.insert(a.model.vertices.end(),{{int16_t(x-5),int16_t(y-5),int16_t(z)},{int16_t(x+5),int16_t(y-5),int16_t(z)},{int16_t(x+5),int16_t(y+5),int16_t(z)},{int16_t(x-5),int16_t(y+5),int16_t(z)}});
  a.model.groups.push_back({n,4});ObjFace f;f.count=4;f.group=unsigned(i);f.index={n,n+1,n+2,n+3};f.uv={{{0,0},{1,0},{1,0},{0,0}}};f.material=f.alternateMaterial=0;
  a.padFaces[i].push_back(a.model.faces.size());a.model.faces.push_back(f);a.anchors[i]={double(x),double(y),double(z)};
 }
 return a;
}
static void verify(const RingAssembly& a){
 auto s=ringPresets()[4].settings;auto initial=colourNativeRing(a,s);
 check(initial.model.faces.size()==a.model.faces.size()+96,"12 rope segments, eight quads each");
 check(initial.model.vertices.size()==a.model.vertices.size()+192,"12 rope segments, two eight-vertex ends");
 check(initial.textures.size()==a.textures.size()+24,"12 independent pad and rope materials");
 for(size_t i=0;i<12;++i){
  check(!a.padFaces[i].empty(),"missing pad");const auto m=unsigned(a.textures.size()+i),r=unsigned(a.textures.size()+12+i);
  for(auto f:a.padFaces[i])check(initial.model.faces[f].material==m,"pad slot");
  for(size_t f=a.model.faces.size()+i*8;f<a.model.faces.size()+(i+1)*8;++f)check(initial.model.faces[f].material==r,"rope slot");
  auto edit=s;edit.ropes[i]={251,17,142};edit.pads[i]=RingRgb{31,244,83};auto next=colourNativeRing(a,edit);
  for(size_t t=0;t<next.textures.size();++t){
   const bool same=next.textures[t].pixels==initial.textures[t].pixels;
   check(same==(t!=m&&t!=r),"cross-component colour leak");
  }
 }
 std::vector<bool> pad(a.model.faces.size());
 for(auto& f:a.padFaces)for(auto j:f)pad.at(j)=true;
 for(size_t j=0;j<a.model.faces.size();++j){
  auto& f=a.model.faces[j];auto& g=initial.model.faces[j];check(f.index==g.index&&f.count==g.count,"native face geometry changed");
  if(!pad[j])check(f.material==g.material&&f.textured==g.textured&&f.uv==g.uv,"non-pad altered");
  if(pad[j]&&f.textured&&f.material<a.textures.size()&&a.textures[f.material].width)check(f.uv==g.uv,"native pad UV changed");
 }
 check(std::equal(a.model.vertices.begin(),a.model.vertices.end(),initial.model.vertices.begin()),"native vertices changed");
 auto native=colourNativeRing(a,ringPresets()[1].settings);check(native.textures.size()==a.textures.size()+12,"native pads add no textures");
 for(size_t j=0;j<a.model.faces.size();++j)check(native.model.faces[j].material==a.model.faces[j].material&&native.model.faces[j].textured==a.model.faces[j].textured,"native pad binding changed");
 auto pixels=renderObjP3O(initial.model,{},ObjView::Textured,initial.textures,TextureFilter::Nearest,false,0,{},nullptr,320,240);
 auto changed=s;changed.pads.fill(RingRgb{230,10,105});changed.ropes.fill(RingRgb{15,250,200});auto other=colourNativeRing(a,changed);
 auto changedPixels=renderObjP3O(other.model,{},ObjView::Textured,other.textures,TextureFilter::Nearest,false,0,{},nullptr,320,240);
 check(pixels.pixels!=changedPixels.pixels,"CPU colour edit not rendered");
 auto gpu=makeGpuP3OScene(initial.model,{},ObjView::Textured,initial.textures);check(gpu.materials.size()==initial.textures.size()&&!gpu.vertices.empty(),"GPU input materials");
 auto gpu2=makeGpuP3OScene(other.model,{},ObjView::Textured,other.textures);check(gpu.texels!=gpu2.texels,"GPU colour edit not rendered");
}
static RingMesh load(const wcw::Bytes& b,const std::vector<wcw::BigEntry>& entries,size_t i){
 auto name=ringNativeAssets[i].name;RingMesh out;bool found=false;
 for(auto e:entries)if(obj_lower(e.name)==name){const auto raw=std::span<const uint8_t>(b).subspan(e.offset,e.size);check(ringNativeMatches(i,raw),"native asset fingerprint mismatch");out.model=decodeObjP3O(raw);found=true;}
 check(found,"native ring asset not found");
 auto ptl=std::filesystem::path(name).stem().string()+".ptl";
 for(auto e:entries)if(obj_lower(e.name)==ptl){wcw::TraversalBudget bud;auto n=wcw::resource_tree(e.name,std::span<const uint8_t>(b).subspan(e.offset,e.size),bud);for(auto& t:objBindPtlTextures(out.model,objTextures(n)))out.textures.push_back(std::move(t.image));}
 return out;
}
int main(int argc,char**argv){try{
 auto a=synthetic();verify(a);
 for(auto p:ringPresets()){std::stringstream f;writeRingColours(f,p.settings);check(readRingColours(f)==p.settings,"preset round trip");if(p.settings.enabled)colourNativeRing(a,p.settings);}
 auto s=ringPresets()[4].settings;s.pads[3].reset();s.ropes[10]={0,255,0};std::stringstream stream;writeRingColours(stream,s);check(readRingColours(stream)==s,"custom round trip");
 for(auto invalid:{"MAYHEM_RING_COLOURS 2\n1","MAYHEM_RING_COLOURS 1\n2","MAYHEM_RING_COLOURS 1\n1\n256 0 0","MAYHEM_RING_COLOURS 1\n1\n-1 0 0"}){std::istringstream in(invalid);bool rejected=false;try{readRingColours(in);}catch(...){rejected=true;}check(rejected,"bad preset accepted");}
 check(ringTint(a.textures[0],ringRed).pixels[1][3]==0,"alpha lost");check(ringNativeKind("ring.p3o",{})<0,"unknown model accepted");
 for(int i=1;i<argc;++i){std::ifstream f(argv[i],std::ios::binary);wcw::Bytes b((std::istreambuf_iterator<char>(f)),{});auto entries=wcw::big_entries(b,true);std::array<RingMesh,4> corners;for(size_t c=0;c<4;++c)corners[c]=load(b,entries,c+3);
  for(size_t k=0;k<3;++k){auto a=assembleNativeRing(load(b,entries,k),k==2,corners);verify(a);for(auto p:ringPresets())if(p.settings.enabled)colourNativeRing(a,p.settings);std::cout<<argv[i]<<" "<<ringNativeAssets[k].name<<" pad/rope checks passed\n";}
 }
 std::cout<<"Ring colour tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
