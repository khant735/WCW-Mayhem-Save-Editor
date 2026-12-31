#include "psx_disc.hpp"
#include "p3o_obj.hpp"
#include "p3o_audit.hpp"
#include <iostream>
int main(int argc,char** argv){if(argc<2){std::cerr<<"Usage: MayhemP3OObjAudit <disc BIN/IMG/CCD/CUE/ISO> ...\n";return 2;}int result=0;try{for(int k=1;k<argc;k++){
 wcw::PSXDisc d(argv[k]);auto b=d.read("MOTEX.BIG");auto entries=wcw::big_entries(b,true);
 std::map<std::string,std::string> links;
 auto fs=d.read("FILESYS.BIG");for(auto e:wcw::big_entries(fs,true))if(mayhem::obj_lower(e.name)=="linkinfo.pln"){
 auto p=std::span<const uint8_t>(fs).subspan(e.offset,e.size);
 auto name=[&](size_t o){std::string v;if(o<2304||o>=p.size())return v;while(o<p.size()&&p[o]>=32&&p[o]<127&&v.size()<128)v+=char(p[o++]);if(o>=p.size()||p[o]!=0)return std::string{};return v;};
 for(size_t i=0;i<192;++i){auto m=name(wcw::tex_le(p,i*12,4)),t=name(wcw::tex_le(p,i*12+8,4));if(!m.empty()&&wcw::tex_le(p,i*12+4,4)!=0&&mayhem::obj_lower(t).ends_with(".ptl"))links[mayhem::obj_lower(m)]=mayhem::obj_lower(t);}
 }
 size_t models=0,faces=0,verts=0,quads=0,tri=0,untextured=0,linked=0,pngs=0,mapped=0,unmapped=0,missing=0;std::map<std::string,std::string> failures;
 for(auto e:entries)if(mayhem::p3o_name(e.name)){
 try{auto m=mayhem::decodeObjP3O(std::span<const uint8_t>(b).subspan(e.offset,e.size));
 auto key=mayhem::obj_lower(e.name);auto t=links.contains(key)?links[key]:mayhem::obj_lower(std::filesystem::path(e.name).stem().string()+".ptl");
 std::vector<mayhem::ObjTexture> textures;
 for(auto te:entries)if(mayhem::obj_lower(te.name)==t){wcw::TraversalBudget budget;auto node=wcw::resource_tree(te.name,std::span<const uint8_t>(b).subspan(te.offset,te.size),budget);if(!node.error.empty())throw std::runtime_error(node.error);textures=mayhem::objBindPtlTextures(m,mayhem::objTextures(node));break;}
 if(textures.empty())missing++;else linked++;
 auto bundle=mayhem::makeObjBundle(m,"asset",textures);models++;verts+=m.vertices.size();faces+=m.faces.size();for(auto f:m.faces){if(f.count==4)quads++;else tri++; if(!f.textured)untextured++;}
 pngs+=bundle.pngs.size();mapped+=bundle.mapped;unmapped+=bundle.unmapped;
 if(key=="ring.p3o"||key=="cage.p3o"||key=="mayhemh.p3o"||key=="aa_psx.p3o"||key=="entrance.p3o"||key=="bg_psx.p3o"||key=="ringpsx.p3o"){
 
 std::cout<<key<<" vertices="<<m.vertices.size()<<" faces="<<m.faces.size()<<" groups="<<m.groups.size()<<" pngs="<<bundle.pngs.size()<<" candidate mapped="<<bundle.mapped<<"\n";
 }
 }catch(const std::exception& ex){failures[e.name]=ex.what();}
 }
 std::cout<<argv[k]<<" models="<<models<<" vertices="<<verts<<" faces="<<faces<<" quads="<<quads<<" triangles="<<tri<<" untextured="<<untextured<<" linked="<<linked<<" no textures="<<missing<<" pngs="<<pngs<<" mapped="<<mapped<<" unmapped="<<unmapped<<" errors="<<failures.size()<<"\n";for(auto& [a,b]:failures)std::cout<<a<<": "<<b<<"\n";
 if(!failures.empty())result=1;
 }return result;}catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}}
