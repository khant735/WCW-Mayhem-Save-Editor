#include "p3o_gpu_scene.hpp"
#include <iostream>
using namespace mayhem;
static void put(wcw::Bytes& b,size_t p,unsigned v,unsigned n=2){for(unsigned i=0;i<n;++i)b.at(p+i)=uint8_t(v>>(8*i));}
static void need(bool b,const char* msg){if(!b)throw std::runtime_error(msg);}
template<class F>static void fails(F f){try{f();}catch(const std::runtime_error&){return;}throw std::runtime_error("Invalid input accepted");}
static wcw::Bytes sample(unsigned header,unsigned gap=0){
 const unsigned v=header+36,idx=v+32,packet=idx+16,second=packet+92,tail=second+92;
 wcw::Bytes b(tail+gap+16,0);
 put(b,0,0x163);put(b,2,1);put(b,4,2);put(b,6,4);
 for(unsigned i=0;i<5;++i)put(b,8+i*4,std::array<unsigned,5>{v,packet,packet,second,tail}[i],4);
 put(b,header-4,(tail+gap)|0x01000000u,4);
 put(b,header,4,4);put(b,header+4,v,4);put(b,header+8,packet,4);
 put(b,header+12,0);put(b,header+14,1);put(b,header+16,idx,4);
 put(b,header+24,1);put(b,header+26,1);put(b,header+28,idx+8,4);put(b,header+32,52,4);
 put(b,v,static_cast<unsigned>(-200));put(b,v+8,200);put(b,v+16+2,200);put(b,v+24,200);put(b,v+24+2,200);
 for(unsigned i=0;i<4;++i){put(b,idx+i*2,i*4);if(i<3)put(b,idx+8+i*2,i*4);}
 for(auto p:{packet,second}){b[p+7]=0x3c;b[p+52+7]=0x34;for(unsigned i=0;i<4;++i){b[p+12+i*12]=uint8_t(i*8);b[p+13+i*12]=uint8_t(i*4);}}
 if(gap)std::fill(b.begin()+tail,b.begin()+tail+gap,0xCD);
 b[tail+gap]='m';b[tail+gap+1]='a';b[tail+gap+2]='t';return b;
}
int main(){try{
 // V6: root zero; child offset combines parent primary and child secondary.
 ObjModel pose;pose.vertices.resize(19);for(size_t i=0;i<19;++i)pose.groups.push_back({i,1});
 wcw::Bytes joints(404);put(joints,0,20,4);
 const std::array<int,20> parents{11,-1,4,9,19,3,2,6,1,1,8,19,14,18,19,13,12,16,1,10};
 for(size_t i=0;i<20;++i){put(joints,4+i*20,10);put(joints,4+i*20+8,2);put(joints,4+i*20+16,unsigned(parents[i]),4);}
 auto invalid=joints;put(invalid,4+20+16,1,4);fails([&]{applyWrestlerPose(pose,invalid,0);});
 need(!pose.skeletalPose&&pose.vertices[0][0]==0,"invalid pose did not mutate");
 applyWrestlerPose(pose,joints,0);
 need(pose.skeletalPose&&pose.vertices[1][0]==0&&pose.vertices[8][0]==12&&pose.vertices[10][0]==24&&pose.vertices[11][0]==60,"V6 joint translation/group skip");
 ObjModel raster;raster.vertices={{-100,-100,0},{0,100,0},{100,-100,0}};
 ObjFace rf;rf.count=3;rf.material=1;rf.index={0,1,2,0};raster.faces.push_back(rf);
 wcw::Image red{1,1,{{255,0,0,255}}},green{1,1,{{0,255,0,255}}};
 auto imr=renderObjP3O(raster,{0,0,1},ObjView::Textured,{red,green});
 need(imr.pixels[256*512+256]==green.pixels[0],"raster PTL slot");
 green.pixels[0][3]=0;imr=renderObjP3O(raster,{0,0,1},ObjView::Textured,{red,green});
 need(imr.pixels[256*512+256]==wcw::Pixel{24,24,24,255},"transparent texel");
 // Texture filtering occurs on material UVs, not just the output bitmap.
 wcw::Image strip{2,1,{{255,0,0,255},{0,0,255,255}}};
 need(sampleModelTexture(strip,1.,.5,TextureFilter::Nearest)==strip.pixels[1],"nearest native UV");
 auto linear=sampleModelTexture(strip,1.,.5,TextureFilter::Bilinear);
 need(linear==wcw::Pixel{128,0,128,255},"bilinear UV midpoint");
 need(sampleModelTexture(strip,.5,.5,TextureFilter::Bicubic)==strip.pixels[0],"bicubic texel centre");
 need(sampleModelTexture(strip,3.,.5,TextureFilter::Bilinear)==linear,"repeat UV");
 strip.pixels[1][3]=0;
 for(auto f:{TextureFilter::Bilinear,TextureFilter::Bicubic}){
  auto p=sampleModelTexture(strip,1.,.5,f);
  need(p==wcw::Pixel{255,0,0,128},"alpha-weighted interpolation");
 }
 auto originalRed=red;
 auto plain=renderObjP3O(raster,{0,0,1},ObjView::Textured,{green,red});
 auto washed=renderObjP3O(raster,{0,0,1},ObjView::Textured,{green,red},TextureFilter::Nearest,true,1.);
 need(plain.pixels[256*512+256]!=washed.pixels[256*512+256],"preview tint");
 need(washed.pixels[0]==plain.pixels[0],"background unchanged");
 need(red.pixels==originalRed.pixels,"source texture unchanged");
 auto wash2=renderObjP3O(raster,{0,0,1},ObjView::Textured,{green,red},TextureFilter::Nearest,true,2.);
 need(washed.pixels[256*512+256]!=wash2.pixels[256*512+256],"effect phase");
 auto solid=renderObjP3O(raster,{0,0,1},ObjView::Solid);
 auto solidEffect=renderObjP3O(raster,{0,0,1},ObjView::Solid,{green,red},TextureFilter::Nearest,true,2.);
 need(solid.pixels==solidEffect.pixels,"untextured mode unaffected");
 for(unsigned header:{32u,36u}){
  auto b=sample(header),original=b;auto m=decodeObjP3O(b);
  need(!m.skeletalPose&&m.vertices.size()==4&&m.groups.size()==1&&m.faces.size()==2,"counts");
  need(m.vertices[0][0]==-200&&m.faces[0].index==std::array<unsigned,4>{2,0,1,3},"coordinates/winding");
  need(m.faces[0].uv[0][0]==16&&m.faces[1].count==3,"uv/triangle");
  wcw::Image im{32,16,std::vector<wcw::Pixel>(512,{255,128,0,255})};
  auto x=makeObjBundle(m,"fixture",{{"mat.tim",im}});
  need(x.mapped==2&&x.pngs.size()==1&&x.obj.find("f 3/1 1/2 2/3 4/4")!=std::string::npos,"OBJ indexing");
  need(x.obj.find("f 1/5 2/6 3/7")!=std::string::npos&&x.obj.find("vt 0.5 0.5")!=std::string::npos,"triangle UV");
  need(x.mtl.find("map_Kd mat.png")!=std::string::npos,"MTL candidate");
  auto y=makeObjBundle(m,"fixture",{});need(y.unmapped==2&&y.mtl.find("map_Kd")==std::string::npos,"unmapped");
  need(y.mtl.find("texture unresolved")!=std::string::npos&&y.mtl.find("intentionally untextured")==std::string::npos,"missing PTL labelled accurately");
  auto coverage=objTextureCoverage(m,{});need(coverage.missing==2&&coverage.mapped==0&&coverage.untextured==0,"missing texture coverage");
  std::vector<wcw::Image> imagesForCoverage{im};coverage=objTextureCoverage(m,imagesForCoverage);
  need(coverage.mapped==2&&coverage.missing==0&&coverage.untextured==0,"linked texture coverage");
  auto mixed=m;mixed.faces[1].textured=false;mixed.faces[1].material=65536;
  coverage=objTextureCoverage(mixed,{});need(coverage.missing==1&&coverage.untextured==1&&coverage.mapped==0,"mixed native/missing coverage");
  auto mixedBundle=makeObjBundle(mixed,"fixture",{});need(mixedBundle.mtl.find("texture unresolved")!=std::string::npos&&mixedBundle.mtl.find("native untextured polygon material")!=std::string::npos,"mixed MTL diagnosis");

  auto z=makeObjBundle(m,"fixture",{{"mat.tim",im},{"MAT.tim",im}});need(z.mapped==2&&z.pngs.size()==2&&z.pngs[0].first=="mat.png"&&z.pngs[1].first=="MAT_2.png","case-insensitive duplicate names");
  // Reordered material directory: primary slot 1, alternate name 0.
  auto reordered=m;for(auto& f:reordered.faces){f.material=1;f.alternateMaterial=0;}
  auto linked=makeObjBundle(reordered,"fixture",{{"other.tim",im},{"mat.tim",im}});
  need(linked.mtl.find("map_Kd mat.png")!=std::string::npos&&linked.mtl.find("agrees on 2/2")!=std::string::npos,"PTL order differs from material names");
  auto dir=std::filesystem::temp_directory_path()/("mayhem_obj_test_"+std::to_string(header));
  if(!std::filesystem::create_directory(dir))throw std::runtime_error("test directory already exists");
  try{
   auto first=makeObjBundle(m,"first",{{"mat.tim",im}},dir);
   writeObjBundle(dir/"first.obj","first",first);
   auto second=makeObjBundle(m,"second",{{"mat.tim",im}},dir);
   need(second.pngs[0].first=="mat.png","identical image name reused");
   writeObjBundle(dir/"second.obj","second",second);
   auto altered=im;altered.pixels[0][0]=0;
   auto third=makeObjBundle(m,"third",{{"mat.tim",altered}},dir);
   need(third.pngs[0].first=="mat_2.png"&&third.mtl.find("map_Kd mat_2.png")!=std::string::npos,"different image collision");
   writeObjBundle(dir/"third.obj","third",third);
   need(objSameFile(dir/"mat.png",first.pngs[0].second),"original PNG preserved");
   fails([&]{writeObjBundle(dir/"first.obj","first",first);});
  }catch(...){std::filesystem::remove_all(dir);throw;}
  std::filesystem::remove_all(dir);
  need(b==original,"original mutated");
  need(!m.namedPtlSlots&&m.materials==std::vector<std::string>{"mat"},"ordinary named table");
  auto oldStatic=b;put(oldStatic,header-4,0x01000000u,4);
  need(decodeObjP3O(oldStatic).materials==m.materials,"legacy static zero pointer");
  // A static auxiliary record precedes the name table. Its primary packet
  // IDs can be sparse (37) or point at the wrong in-range source slot (0).
  auto shifted=sample(header,header==32?36:20),shiftedOriginal=shifted;
  const auto pk=header+36+48;
  put(shifted,pk+8,37); // first face
  auto extra=decodeObjP3O(shifted);
  need(extra.namedPtlSlots&&extra.materials==m.materials&&!extra.skeletalPose,"shifted static material table");
  need(extra.vertices==m.vertices&&extra.faces[0].uv==m.faces[0].uv&&extra.faces[0].index==m.faces[0].index,"shifted table preserves mesh and UV");
  const wcw::Image unwanted{32,16,std::vector<wcw::Pixel>(512,{0,255,0,255})};
  auto bound=objBindPtlTextures(extra,{{"DELETE.tim",unwanted},{"MAT.tim",im}});
  need(bound.size()==38&&bound[37].name=="MAT.tim"&&bound[0].name=="MAT.tim"&&bound[1].image.pixels.empty(),"named sparse and in-range slots");
  auto fixedBundle=makeObjBundle(extra,"fixture",bound);
  need(fixedBundle.mapped==2&&fixedBundle.mtl.find("map_Kd MAT.png")!=std::string::npos&&fixedBundle.mtl.find("DELETE")==std::string::npos,"OBJ uses named sparse slots");
  std::vector<wcw::Image> images;for(const auto& t:bound)images.push_back(t.image);
  auto gpu=makeGpuP3OScene(extra,{0,0,1},ObjView::Textured,images);
  need(gpu.materials.size()==38&&gpu.materials[37].width==32&&gpu.materials[0].width==32,"shared GPU scene uses mapped slots");
  auto cpu=renderObjP3O(extra,{0,0,1},ObjView::Textured,images);
  std::vector<wcw::Image> manual(38);manual[0]=im;manual[37]=im;
  auto expectedCpu=renderObjP3O(extra,{0,0,1},ObjView::Textured,manual);
  manual[0]=unwanted;manual[37]={};
  auto oldCpu=renderObjP3O(extra,{0,0,1},ObjView::Textured,manual);
  need(cpu.pixels==expectedCpu.pixels&&cpu.pixels!=oldCpu.pixels,"CPU uses mapped slots");
  auto none=objBindPtlTextures(extra,{{"DELETE.tim",unwanted}});
  need(none[0].image.pixels.empty()&&none[37].image.pixels.empty(),"missing name never falls back to DELETE");
  auto duplicates=objBindPtlTextures(extra,{{"mat.tim",im},{"MAT.tim",unwanted}});
  need(duplicates[0].image.pixels.empty()&&duplicates[37].image.pixels.empty(),"ambiguous PTL names rejected");
  auto conflict=extra;conflict.faces[0].material=0;conflict.faces[0].alternateMaterial=99;
  need(objBindPtlTextures(conflict,{{"mat.tim",im}})[0].image.pixels.empty(),"contradictory slot remains unbound");
  need(objBindPtlTextures(m,{{"DELETE.tim",unwanted},{"mat.tim",im}})[0].name=="DELETE.tim","ordinary slots retain numeric ordering");
  auto invalidTail=shifted;put(invalidTail,header-4,0x01000001u,4);fails([&]{decodeObjP3O(invalidTail);});
  invalidTail=shifted;put(invalidTail,header-4,0x01000000u|unsigned(shifted.size()-8),4);fails([&]{decodeObjP3O(invalidTail);});
  put(shifted,pk+8,0);need(shifted==shiftedOriginal,"no other asset bytes changed");
  auto bad=b;put(bad,header+36+32,3);fails([&]{decodeObjP3O(bad);});
  bad=b;bad.resize(40);fails([&]{decodeObjP3O(bad);});
  bad=b;bad[header+36+48+7]=0x20;fails([&]{decodeObjP3O(bad);});
 }
 std::cout<<"P3O/OBJ indexed quad, triangle, UV, material matching and bounds tests passed.\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}

