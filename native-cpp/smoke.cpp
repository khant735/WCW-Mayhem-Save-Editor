#include "resource_export.hpp"
#include "psx_disc.hpp"
int main(){
 try{
 wcw::Bytes b{16,0,0,0,2,0,0,0,14,0,0,0,0,0,0,0,1,0,1,0,31,0};
 auto im=wcw::decode_tim(b);
 if(im.width!=1||im.height!=1||im.pixels[0][0]!=255)return 1;
 auto png=wcw::encode_png(im);if(png.size()<8||png[0]!=137)return 2;
 wcw::TraversalBudget budget;auto node=wcw::resource_tree("sample.tim",b,budget);
 return node.original==b?0:3;
 }catch(...){return 4;}
}
