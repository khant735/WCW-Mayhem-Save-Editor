// Read-only inspection: reports counts and diagnostics, never asset bytes.
#include "p3o_audit.hpp"
#include "psx_disc.hpp"
#include <iostream>
#include <filesystem>
#include <fstream>
using namespace wcw;
namespace {
Bytes read_file(const std::filesystem::path& p){
 auto size=std::filesystem::file_size(p);
 if(size>256ull*1024*1024)throw std::runtime_error("Archive/model too large");
 Bytes data(static_cast<size_t>(size));std::ifstream f(p,std::ios::binary);
 if(!f.read(reinterpret_cast<char*>(data.data()),static_cast<std::streamsize>(data.size())))throw std::runtime_error("Cannot read input");
 return data;
}
}
int main(int argc,char** argv){
 if(argc!=2){std::cerr<<"Usage: MayhemP3OAudit <disc BIN/CUE/ISO/IMG/CCD, MOTEX.BIG or individual P3O>\n";return 2;}
 try{
  std::filesystem::path p(argv[1]);auto name=p.filename().string(),ext=p.extension().string();
  for(auto& c:ext)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
  mayhem::P3OAuditCounts counts;
  if(mayhem::p3o_name(name)){mayhem::p3o_audit_header(std::cout);mayhem::p3o_audit_entry(std::cout,counts,name,read_file(p));}
  else if(ext==".big")counts=mayhem::p3o_audit_big(std::cout,read_file(p));
  else{PSXDisc disc(p);counts=mayhem::p3o_audit_big(std::cout,disc.read("MOTEX.BIG"));}
  std::cerr<<mayhem::p3o_audit_summary(counts)<<'\n';
  return counts.inspected&&counts.inspected==counts.parsed?0:1;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 2;}
}
