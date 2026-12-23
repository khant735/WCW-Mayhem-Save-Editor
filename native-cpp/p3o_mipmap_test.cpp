#include "p3o_gpu_scene.hpp"
#include <iostream>
using namespace mayhem;
static void need(bool ok,const char* what){if(!ok)throw std::runtime_error(what);}
int main(){try{
 wcw::Image checker{8,8,{}};for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++){uint8_t v=(x+y)%2?255:0;checker.pixels.push_back({v,v,v,255});}
 auto original=checker.pixels;auto chain=makeModelMipChain(checker);
 need(chain.size()==3&&chain[0].width==4&&chain[1].width==2&&chain[2].width==1,"full mip chain");
 for(const auto& im:chain)for(const auto& p:im.pixels)need(p==wcw::Pixel{128,128,128,255},"checker averaged");
 need(checker.pixels==original,"mipmap generation must not modify base");
 wcw::Image odd{3,1,{{255,0,0,255},{0,0,255,0},{255,0,0,255}}};
 auto oddchain=makeModelMipChain(odd);
 need(oddchain.size()==2&&oddchain[0].width==2&&oddchain[1].width==1,"odd dimensions");
 need(oddchain[1].pixels[0]==wcw::Pixel{255,0,0,170},"area-weighted alpha and no transparent-blue bleed");
 ModelSampling iso{MipFilter::BlendLevels,1},aniso{MipFilter::BlendLevels,16};
 auto is=modelFootprint(16,0,0,1,iso),as=modelFootprint(16,0,0,1,aniso);
 need(is.taps==1&&std::abs(is.lod-4)<1e-9,"isotropic LOD");
 need(as.taps==16&&std::abs(as.lod)<1e-9&&std::abs(as.axisU)==1,"16x anisotropic major axis");
 auto rotated=modelFootprint(0,16,1,0,aniso);
 need(rotated.taps==16&&std::abs(rotated.axisV)==1,"rotated footprint");
 auto diagonal=modelFootprint(8,8,-1,1,{MipFilter::BlendLevels,4});
 need(diagonal.taps==4&&std::abs(std::abs(diagonal.axisU)-std::abs(diagonal.axisV))<1e-8,"diagonal and tap cap");
 auto uniform=modelFootprint(4,0,0,4,aniso);
 need(uniform.taps==1&&uniform.lod==2,"isotropic footprint avoids unnecessary taps");
 auto small=modelFootprint(.25,0,0,.25,aniso);need(small.taps==1&&small.lod==0,"magnification stays base");
 auto mixed=modelFootprint(std::sqrt(2.),0,0,std::sqrt(2.),iso);
 auto sample=sampleModelMip(checker,chain,.5,.5,TextureFilter::Nearest,iso,mixed);
 need(sample==wcw::Pixel{64,64,64,255},"blend between nearest base and half-size mip");
 auto nearest=sampleModelMip(checker,chain,.5,.5,TextureFilter::Nearest,{MipFilter::NearestLevel,1},is);
 need(nearest==wcw::Pixel{128,128,128,255},"nearest mip at distance");
 wcw::Image stripes{8,8,{}};for(unsigned y=0;y<8;y++)for(unsigned x=0;x<8;x++)stripes.pixels.push_back(y%2?wcw::Pixel{255,255,255,255}:wcw::Pixel{0,0,0,255});
 auto stripesMips=makeModelMipChain(stripes);
 auto blurred=sampleModelMip(stripes,stripesMips,4.5,1.5,TextureFilter::Bilinear,iso,is);
 auto retained=sampleModelMip(stripes,stripesMips,4.5,1.5,TextureFilter::Bilinear,aniso,as);
 need(blurred[0]==128&&retained[0]==255,"anisotropic preserves thin perpendicular detail");
 auto off=sampleModelMip(checker,chain,1.1,1.2,TextureFilter::Bicubic,{},is);
 need(off==sampleModelTexture(checker,1.1,1.2,TextureFilter::Bicubic),"off retains previous sampling");
 need(packModelSampling(aniso)==(2u|(16u<<8)),"shader options packed");
 ObjModel m;m.vertices={{-100,-100,0},{100,-100,0},{0,100,0}};ObjFace f;f.count=3;f.index={0,1,2,0};f.material=1;f.uv={{{0,0},{8,0},{4,8},{0,0}}};m.faces={f};
 auto scene=makeGpuP3OScene(m,{0,0,1},ObjView::Textured,{{},checker,odd},TextureFilter::Bilinear,false,0,aniso);
 need(scene.materials.size()==3&&scene.materials[0].levels==0&&scene.materials[1].levels==4&&scene.materials[2].offset==85&&scene.materials[2].levels==3&&scene.texels.size()==91,"GPU packed mip offsets and holes");
 need(scene.texels[64]==0xff808080u&&scene.options.sampling==packModelSampling(aniso),"GPU mip colour and packed flags");
 auto legacy=makeGpuP3OScene(m,{0,0,1},ObjView::Textured,{{},checker,odd});
 need(legacy.materials[1].levels==1&&legacy.texels.size()==67,"mips off uploads only base");
 m.faces[0].uv={{{0,0},{4096,0},{2048,4096},{0,0}}};
 auto oldRaster=renderObjP3O(m,{0,0,1},ObjView::Textured,{{},checker},TextureFilter::Nearest);
 auto mipRaster=renderObjP3O(m,{0,0,1},ObjView::Textured,{{},checker},TextureFilter::Nearest,false,0,iso);
 size_t drawn=0;for(auto p:mipRaster.pixels)if(p!=wcw::Pixel{24,24,24,255}){need(p==wcw::Pixel{128,128,128,255},"CPU minified model averages checker");++drawn;}
 need(drawn>0&&mipRaster.pixels!=oldRaster.pixels,"CPU render uses mip sampling");

 // Screenshot-shaped regression: two mirrored torso halves meet at the
 // same UV edge beside a bright atlas strip. Neither mesh nor art is changed.
 ObjModel torso;torso.skeletalPose=true;
 torso.vertices={{-100,-100,0},{0,-100,0},{0,100,0},{-100,100,0},{100,-100,0},{100,100,0}};
 ObjFace left;left.count=4;left.index={0,1,2,3};left.uv={{{5,1},{2,1},{2,4},{5,4}}};
 ObjFace right=left;right.index={1,4,5,2};right.uv={{{2,1},{5,1},{5,4},{2,4}}};
 torso.faces={left,right};
 const wcw::Pixel skin{160,80,40,255},white{255,255,255,255};
 wcw::Image atlas{8,6,std::vector<wcw::Pixel>(48,white)};
 for(unsigned y=1;y<=4;++y)for(unsigned x=2;x<=5;++x)atlas.pixels[y*8+x]=skin;
 const std::vector<wcw::Image> atlasTextures{atlas};
 auto regions=makeWrestlerFilterRegions(torso,atlasTextures);
 need(regions.textures.size()==2&&regions.clamp[1]&&regions.textures[1].width==4&&regions.textures[1].height==4,"mirrored UV faces share a cropped island");
 need(regions.model.vertices==torso.vertices&&regions.model.faces[0].index==left.index&&regions.model.faces[1].index==right.index,"no geometry changes");
 need(regions.model.faces[0].uv[1]==regions.model.faces[1].uv[0],"mirrored seam shares UV");
 need(regions.textures[0].pixels==atlas.pixels&&torso.faces[0].uv==left.uv,"original atlas and UV remain untouched");
 auto croppedMips=makeModelMipChain(regions.textures[1]);
 for(const auto& im:croppedMips)for(auto colour:im.pixels)need(colour==skin,"no atlas contamination in mip chain");
 auto staticTorso=torso;staticTorso.skeletalPose=false;
 for(auto mode:{TextureFilter::Bilinear,TextureFilter::Bicubic}){
  auto old=renderObjP3O(staticTorso,{0,0,1},ObjView::Textured,atlasTextures,mode);
  auto fixed=renderObjP3O(torso,{0,0,1},ObjView::Textured,atlasTextures,mode);
  size_t covered=0,bleed=0;
  for(size_t i=0;i<fixed.pixels.size();++i)if(fixed.pixels[i]!=wcw::Pixel{24,24,24,255}){
   need(fixed.pixels[i]==skin,"mirrored torso no bright seam");
   ++covered;if(old.pixels[i]!=skin)++bleed;
  }
  need(covered>1000&&bleed>0,"old sampler reproduces atlas seam");
  auto gpu=makeGpuP3OScene(torso,{0,0,1},ObjView::Textured,atlasTextures,mode,false,0,aniso);
  need(gpu.materials.size()==2&&gpu.materials[1].levels==(0x80000000u|3u),"GPU region flag and isolated mips");
  need(gpu.vertices[1].u==.5f&&gpu.vertices[6].u==.5f,"GPU mirrored texel centres");
  need(gpu.texels[gpu.materials[1].offset]==0xff2850a0u,"GPU cropped texels");
  for(double u:{-1.0,.5,3.5,5.0})need(sampleModelMip(regions.textures[1],croppedMips,u,2,mode,aniso,as,true)==skin,"bounded anisotropic sampling");
 }
 auto raw=makeGpuP3OScene(torso,{0,0,1},ObjView::Textured,atlasTextures);
 need(raw.materials.size()==1&&raw.vertices[1].u==2&&raw.materials[0].levels==1,"nearest unchanged");
 auto repeated=torso;repeated.faces[0].uv[0][0]=32;
 auto fallback=makeWrestlerFilterRegions(repeated,atlasTextures);
 need(fallback.textures.size()==1,"intentional repeat island not cropped");
 std::cout<<"Mipmaps, alpha, footprint, anisotropy, trilinear blend and GPU packing passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
