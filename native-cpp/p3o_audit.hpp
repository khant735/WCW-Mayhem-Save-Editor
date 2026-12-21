#pragma once
#include "p3o_preview.hpp"
#include "big_core.hpp"
#include <ostream>
namespace mayhem {
struct P3OAuditCounts {size_t inspected{},parsed{},candidates{};};
inline std::string p3o_field(std::string s){for(auto& c:s)if(c=='\r'||c=='\n'||c=='\t')c=' ';return s;}
inline bool p3o_name(std::string name){
 for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
 return name.ends_with(".p3o")||name.ends_with(".p30");
}
inline void p3o_audit_header(std::ostream& out){
 out<<"name\tbytes\tlayout\theader2\theader4\theader6\tsection0\tsection1\tsection2\tsection3\tsection4\tcoordinates\tcandidate_triangles\tcandidate_quads\tindex_divisor\tdiagnostic\n";
}
inline void p3o_audit_entry(std::ostream& out,P3OAuditCounts& counts,const std::string& name,std::span<const uint8_t> data){
 ++counts.inspected;
 out<<p3o_field(name)<<'\t'<<data.size()<<'\t';
 try{
  auto m=decodeP3OLayout(data);auto t=probeP3OTopology(data,m);
  auto diagnostic=p3o_field(p3oReport(data,m,t));
  ++counts.parsed;if(!t.faces.empty())++counts.candidates;
  out<<"ok\t"<<m.groupCount<<'\t'<<m.flags<<'\t'<<m.unknown;
  for(auto v:m.sections)out<<'\t'<<v;
  out<<'\t'<<m.vertices.size()<<'\t'<<t.triangles<<'\t'<<t.quads<<'\t'<<t.divisor<<'\t'<<diagnostic<<'\n';
 }catch(const std::exception& e){out<<"error";for(int i=0;i<13;++i)out<<'\t';out<<p3o_field(e.what())<<'\n';}
}
inline P3OAuditCounts p3o_audit_big(std::ostream& out,std::span<const uint8_t> data){
 P3OAuditCounts counts;
 p3o_audit_header(out);
 for(const auto& e:wcw::big_entries(data,true))
  if(p3o_name(e.name))p3o_audit_entry(out,counts,e.name,data.subspan(e.offset,e.size));
 return counts;
}
inline std::string p3o_audit_summary(const P3OAuditCounts& counts){
 return "Inspected "+std::to_string(counts.inspected)+"; coordinate layouts "+std::to_string(counts.parsed)+"; unverified topology candidates "+std::to_string(counts.candidates);
}
}
