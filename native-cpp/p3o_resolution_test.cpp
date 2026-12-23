#include "p3o_display.hpp"
#include "p3o_render.hpp"
#include "png_core.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool b,const char* what){if(!b)throw std::runtime_error(what);}
int main(){
 try{
 auto p=planRender({4096,2160},{256,135},2160,{0,0},8,1,false);
 check(p.base==RenderSize{4096,2160},"DCI 4K");check(p.requested==RenderSize{16384,8640},"DCI 16K SSAA");check(p.output==RenderSize{4096,2160},"physical output");
 auto gpu=constrainRender(p,{16384,16384},2ull<<30,1|2|4|8);check(gpu.internal==p.requested&&!gpu.limited,"16K target within 2 GiB");
 auto cpu=constrainRender(p,{8192,8192},softwareTargetBudget,1);check(cpu.limited&&cpu.internal.pixels()<=33554432,"CPU budget");
 auto q=planRender({4096,2160},{16,9},1080,{0,0},4,8,true);
 check(q.base==RenderSize{1920,1080}&&q.output==RenderSize{3840,2160},"16:9 letterbox");
 auto n=constrainRender(q,{16384,16384},512ull<<20,1|2|4);check(n.samples==4&&n.fxaa&&n.internal==q.requested,"sample downgrade");
 auto r=planRender({1000,1000},{4,3},0,{4096,2160},2,1,false);check(r.base==RenderSize{4096,2160}&&r.output==RenderSize{1000,527},"custom aspect");
 auto tiny=planRender({640,480},{4,3},240,{0,0},2,1,false);check(tiny.base==RenderSize{320,240},"240p");
 wcw::Image img{2,2,{{{0,0,0,255},{255,255,255,255},{255,255,255,255},{0,0,0,255}}}};
 auto averaged=resolvePreviewImage(img,{1,1});check(averaged.pixels[0]==wcw::Pixel{128,128,128,255},"area average");
 wcw::Image flat{3,3,std::vector<wcw::Pixel>(9,{60,70,80,255})};auto before=flat;previewFxaa(flat);check(flat.pixels==before.pixels,"FXAA preserves flat colours");
 auto up=resolvePreviewImage(flat,{5,7});check(up.width==5&&up.height==7&&up.pixels.front()==flat.pixels.front()&&up.pixels.back()==flat.pixels.back(),"resolve preserves flat image");
 ObjModel model;model.vertices={{-100,-100,-50},{100,-100,50},{100,100,50}};ObjFace face;face.count=3;face.index={0,1,2,0};model.faces={face};auto target=renderObjP3O(model,{},ObjView::Wire,{},TextureFilter::Nearest,false,0,{},nullptr,320,240);
 check(target.width==320&&target.height==240,"software target actual dimensions");
 wcw::Image wide{8193,1,std::vector<wcw::Pixel>(8193,{12,34,56,255})};auto png=wcw::encode_png(wide);check(png[16]==0&&png[17]==0&&png[18]==32&&png[19]==1,"PNG above 8K width");
 std::cout<<"Render plan, DCI 4K/16K, MSAA budget, resolve and software target tests passed\n";
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
