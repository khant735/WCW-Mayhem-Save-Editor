#include "p3o_gpu_scene.hpp"
#include <iostream>
using namespace mayhem;
static void need(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
template<class F> static void rejects(F f){try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error("expected rejection");}
int main(){try{
 ObjModel m;m.vertices={{-100,-100,-50},{100,-100,50},{100,100,50},{-100,100,-50}};
 ObjFace f;f.count=4;f.index={0,1,2,3};f.material=1;f.uv={{{0,0},{16,0},{16,8},{0,8}}};
 m.faces={f};
 wcw::Image t{2,1,{{1,2,3,4},{255,127,0,255}}};
 const std::vector<wcw::Image> textures={{},t};
 P3OCamera camera{0,0,1};
 auto g=makeGpuP3OScene(m,camera,ObjView::Textured,textures,TextureFilter::Bicubic,true,1.5);
 need(!g.lines&&g.vertices.size()==6&&g.materials.size()==2,"quad triangle fan");
 need(g.materials[0].width==0&&g.materials[1].offset==0&&g.materials[1].width==2,"PTL slot hole");
 need(g.texels==std::vector<uint32_t>{0x04030201,0xff007fff},"lossless RGBA packing");
 need(g.vertices[0].material==1&&g.vertices[2].u==16&&g.vertices[5].v==8,"UV and material attributes");
 need(g.vertices[0].x==g.vertices[3].x&&g.vertices[2].x==g.vertices[4].x,"fan index order");
 need(g.vertices[0].z>g.vertices[1].z&&g.vertices[0].z<1&&g.vertices[1].z>0,"reversed depth");
 need(g.vertices[0].height==-100&&g.vertices[5].height==100,"object height");
 need(g.options.filter==2&&g.options.wash==1&&g.options.phase==1.5f,"shader options");
 P3OLayout layout;layout.vertices=m.vertices;
 auto projected=projectP3O(layout,camera,P3OView::Points);
 need(std::abs(g.vertices[0].x-(projected[0].x/256.-1))<1e-6&&
      std::abs(g.vertices[0].y-(projected[0].y/256.-1))<1e-6,"same CPU camera");
 auto wire=makeGpuP3OScene(m,camera,ObjView::Wire,textures);
 need(wire.lines&&wire.vertices.size()==8&&wire.vertices[0].shade<0,"quad perimeter only");
 need(wire.vertices[7].x==wire.vertices[0].x&&wire.vertices[7].y==wire.vertices[0].y,"closed wire loop");
 auto solid=makeGpuP3OScene(m,camera,ObjView::Solid,textures,TextureFilter::Nearest,true);
 need(solid.vertices.size()==6&&solid.vertices[0].material==gpuNoMaterial&&solid.options.wash==0,"solid bypass");
 need(solid.texels.size()==1&&solid.materials.size()==1,"nonempty dummy storage");
 m.faces[0].material=0;
 auto missing=makeGpuP3OScene(m,camera,ObjView::Textured,textures);
 need(missing.vertices[0].material==gpuNoMaterial,"missing material fallback");
 m.faces[0].material=1;m.faces[0].textured=false;
 auto untextured=makeGpuP3OScene(m,camera,ObjView::Textured,textures);
 need(untextured.vertices[0].material==gpuNoMaterial,"untextured face fallback");
 m.faces[0].index[3]=99;rejects([&]{makeGpuP3OScene(m,camera,ObjView::Wire);});
 m.faces[0].index[3]=3;m.faces[0].count=5;rejects([&]{makeGpuP3OScene(m,camera,ObjView::Solid);});
 need(t.pixels==textures[1].pixels,"source texture untouched");
 std::cout<<"GPU P3O draw-stream tests passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
