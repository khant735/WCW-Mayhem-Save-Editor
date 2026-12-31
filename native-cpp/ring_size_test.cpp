#include "ring_size.hpp"
#include "p3o_gpu_scene.hpp"
#include "ring_colours.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
template<class F> static void rejects(F f){try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error("expected rejection");}
static ObjModel fixture(){
 ObjModel m;m.vertices={{-100,0,-80},{100,0,-80},{100,0,80},{-100,0,80},{-100,40,-80},{100,40,-80},{100,40,80},{-100,40,80}};
 m.groups={{0,8}};m.materials={"mat.tim"};ObjFace f;f.count=4;f.index={4,5,6,7};f.uv={{{0,0},{1,0},{1,1},{0,1}}};m.faces.push_back(f);
 f.index={0,1,5,4};m.faces.push_back(f);return m;
}
int main(){try{
 check(ringSizeAsset("RING.P3O")&&ringSizeAsset("ringhigh.p3o")&&ringSizeAsset("ringpsx.p3o"),"native ring recognition");
 check(ringSizeAsset("Ring_Custom.p3o",true)&&!ringSizeAsset("ring_custom.p3o")&&!ringSizeAsset("cage.p3o",true)&&!ringSizeAsset("ring.ptl",true),"external model recognition");
 auto original=fixture();const auto nativeVertices=original.vertices;
 const std::vector<wcw::Image> textures{{2,2,{{255,0,0,255},{0,255,0,255},{0,0,255,255},{255,255,255,255}}}};
 for(auto size:{RingSize{100,100},RingSize{200,50},RingSize{50,200},RingSize{400,400},RingSize{0,400},RingSize{400,0},RingSize{0,0},RingSize{1,399}}){
  auto scaled=scaleRingPreview(original,size);
  for(size_t i=0;i<scaled.vertices.size();++i){
   const auto& a=original.vertices[i];const auto& b=scaled.vertices[i];
   check(b[0]==std::lround(a[0]*size.width/100.)&&b[1]==a[1]&&b[2]==std::lround(a[2]*size.length/100.),"independent horizontal scaling");
  }
  check(scaled.faces.size()==original.faces.size()&&scaled.groups.size()==original.groups.size()&&scaled.materials==original.materials,"topology and material names");
  for(size_t i=0;i<scaled.faces.size();++i){const auto& a=original.faces[i];const auto& b=scaled.faces[i];check(a.index==b.index&&a.uv==b.uv&&a.material==b.material&&a.alternateMaterial==b.alternateMaterial&&a.count==b.count&&a.group==b.group&&a.textured==b.textured,"face attributes changed");}
  check(scaled.previewReference==(size==RingSize{}?original.previewReference:original.vertices),"unscaled camera fit");
  for(auto view:{ObjView::Wire,ObjView::Solid,ObjView::Textured}){
   auto image=renderObjP3O(scaled,{0,35,.5},view,textures,TextureFilter::Nearest,false,0,{},nullptr,240,240);
   auto gpu=makeGpuP3OScene(scaled,{0,35,.5},view,textures);
   check(image.width==240&&image.height==240,"software render size");
   for(const auto& v:gpu.vertices)check(std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z),"finite GPU coordinates");
  }
 }
 auto base=scaleRingPreview(original,{100,100}),bigger=scaleRingPreview(original,{200,200});
 const P3OCamera camera{0,90,.5};
 P3OLayout a;a.vertices=base.vertices;P3OLayout b;b.vertices=bigger.vertices;
 auto p=projectP3O(a,camera,P3OView::Points,base.previewReference),q=projectP3O(b,camera,P3OView::Points,bigger.previewReference);
 check(std::abs((q[5].x-q[4].x)/(p[5].x-p[4].x)-2.)<1e-8,"camera auto-fit cancelled scale");
 auto before=renderObjP3O(base,camera,ObjView::Textured,textures);
 auto after=renderObjP3O(bigger,camera,ObjView::Textured,textures);
 check(before.pixels!=after.pixels,"live render unchanged");
 check(original.vertices==nativeVertices&&scaleRingPreview(original,{}).vertices==nativeVertices,"source mutated or reset changed original");
 auto offcentre=original;for(auto& v:offcentre.vertices){v[0]+=123;v[2]-=456;}
 auto collapsed=scaleRingPreview(offcentre,{0,0});
 for(auto v:collapsed.vertices)check(v[0]==123&&v[2]==-456,"off-centre model moved when collapsed");
 rejects([&]{scaleRingPreview(original,{-1,100});});rejects([&]{scaleRingPreview(original,{100,401});});
 auto overflow=original;overflow.vertices[0][0]=-30000;overflow.vertices[1][0]=30000;
 rejects([&]{scaleRingPreview(overflow,{400,100});});check(overflow.vertices[0][0]==-30000,"overflow mutated source");
 auto skeletal=original;skeletal.skeletalPose=true;rejects([&]{scaleRingPreview(skeletal,{200,200});});
 rejects([&]{scaleRingPreview(ObjModel{},{200,200});});
 // The scaler operates on the already composed ring, including all added rope vertices.
 RingMesh composition{original,textures};ringAddRope(composition,{-85,60,-70},{85,60,-70},ringRed);
 const auto scaled=scaleRingPreview(composition.model,{250,75});
 for(size_t i=0;i<composition.model.vertices.size();++i){
  const auto& v=composition.model.vertices[i];const auto& s=scaled.vertices[i];
  check(s[0]==std::lround(v[0]*2.5)&&s[1]==v[1]&&s[2]==std::lround(v[2]*.75),"composed ring rope did not scale");
 }
 std::cout<<"Ring size preview tests passed\n";return 0;
}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
