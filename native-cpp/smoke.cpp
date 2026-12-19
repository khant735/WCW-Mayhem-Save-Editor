#include "resource_export.hpp"
#include "psx_disc.hpp"
#include "str_probe.hpp"
#include "caw_texture_labels.hpp"
int main(){
 try{
 wcw::Bytes b{16,0,0,0,2,0,0,0,14,0,0,0,0,0,0,0,1,0,1,0,31,0};
 auto im=wcw::decode_tim(b);
 if(im.width!=1||im.height!=1||im.pixels[0][0]!=255)return 1;
 auto png=wcw::encode_png(im);if(png.size()<8||png[0]!=137)return 2;
 wcw::TraversalBudget budget;auto node=wcw::resource_tree("sample.tim",b,budget);
 if(node.original!=b)return 3;
 wcw::Bytes str(2352*11,0);
 for(unsigned i=0;i<11;++i){
 auto* p=str.data()+2352*i;for(unsigned j=1;j<11;++j)p[j]=255;p[15]=2;
 if(i!=0&&i!=10){p[18]=p[22]=4;continue;}
 p[24]=0x60;p[25]=1;p[26]=1;p[27]=0x80;p[30]=1;p[32]=i?1:0;
 p[40]=64;p[41]=1;p[42]=240;
 }
 auto v=wcw::probe_str(str);
 if(v.complete!=2||v.audio!=9||v.width!=320||v.height!=240||v.fps_at_2x!=15||v.invalid)return 5;
 str[2352*10+30]=2;
 v=wcw::probe_str(str);if(v.complete!=1||v.incomplete!=1)return 6;
 if(wcw::caw_texture_menu_label("CHESTS.PSH","chcL")!="STINGER"||
    wcw::caw_texture_menu_label("heads.psh","chcL")!=""||
    wcw::caw_texture_menu_label("legs.psh","lf37")!="CUT JEANS"||
    wcw::caw_texture_menu_label("heads.psh","hg5")!="SHORT HAIR / BLONDE")return 7;
 auto alias=wcw::caw_texture_menu_label("arms.psh","acuD");
 if(alias.find("NINJA")==std::string::npos||alias.find("DARK LORD")==std::string::npos)return 8;
 if(wcw::caw_skin_menu_label("SKIN8.PSH")!="WASP"||
    wcw::caw_skin_menu_label("skin9.psh")!="BIONIC"||
    wcw::caw_skin_menu_label("skin10.psh")!="INVISIBLE"||
    wcw::caw_skin_menu_label("skin11.psh")!="GRID"||
    !wcw::caw_skin_menu_label("skin12.psh").empty())return 9;
 if(wcw::caw_retail_revision_matches(b,b)||wcw::caw_revision_crc(wcw::Bytes{'1','2','3','4','5','6','7','8','9'})!=0xcbf43926u)return 10;
 return 0;
 }catch(...){return 4;}
}
