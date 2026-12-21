#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstddef>
#include <span>
#include <string>
#include <vector>
#include <stdexcept>
namespace mayhem {
struct P3OLayout {
 uint16_t groupCount{}, flags{}, unknown{};
 std::array<uint32_t,5> sections{};
 std::vector<std::array<int16_t,3>> vertices;
 std::vector<uint16_t> fourthWords; // semantics not established
};
inline uint16_t p3o_u16(std::span<const uint8_t> d,size_t p) {
 if(p>d.size()||d.size()-p<2)throw std::runtime_error("Truncated P3O field");
 return uint16_t(d[p]|(uint16_t(d[p+1])<<8));
}
inline P3OLayout decodeP3OLayout(std::span<const uint8_t> d) {
 auto require=[](bool ok,const char* reason){if(!ok)throw std::runtime_error(reason);};
 auto u16=[&](size_t p){return p3o_u16(d,p);};
 auto u32=[&](size_t p){return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);};
 auto s16=[&](size_t p){int v=u16(p);return int16_t(v>=32768?v-65536:v);};
 require(d.size()>=36&&u16(0)==0x0163,"Unsupported P3O header/signature");
 P3OLayout out{};
 out.groupCount=u16(2);out.flags=u16(4);out.unknown=u16(6);
 for(size_t i=0;i<5;++i)out.sections[i]=u32(8+4*i);
 const auto& a=out.sections;
 require(a[0]>=36&&a[4]<=d.size(),"P3O section outside file");
 for(size_t i=1;i<5;++i)require(a[i]>=a[i-1],"P3O section order");
 require((a[1]-a[0])%8==0,"P3O coordinate stride");
 // The original layout assumes equal length packet sections. Preserve this
 // structural check rather than showing points for an unknown revision.
 require(a[3]-a[2]==a[4]-a[3],"P3O paired section lengths");
 auto count=(a[1]-a[0])/8;
 require(count>0&&count<=1000000,"Empty or oversized P3O coordinate section");
 out.vertices.reserve(count);out.fourthWords.reserve(count);
 for(size_t p=a[0];p<a[1];p+=8){
  out.vertices.push_back({s16(p),s16(p+2),s16(p+4)});
  out.fourthWords.push_back(u16(p+6));
 }
 return out;
}
struct P3OFace {uint8_t count{};std::array<uint32_t,4> indices{};};
struct P3OTopology {
 std::vector<P3OFace> faces;
 unsigned divisor{};
 size_t triangles{},quads{};
 std::string reason;
};
// Experimental BSA-style packet cross-check, NOT a verified Mayhem decoder.
// Require a complete paired packet stream and unique index interpretation.
// No nearest-neighbour lines, fabricated faces or partial packet scan.
inline P3OTopology probeP3OTopology(std::span<const uint8_t> d,const P3OLayout& model) {
 P3OTopology out;
 auto fail=[&](const char* why){out.reason=why;return out;};
 const auto& s=model.sections;
 if(s[0]<36||s[4]>d.size()||!std::is_sorted(s.begin(),s.end()))
  return fail("Invalid candidate section bounds");
 if(s[2]<=s[1]||(s[2]-s[1])%8)return fail("No complete 8-byte index table");
 if(s[3]<=s[2]||s[3]-s[2]!=s[4]-s[3])return fail("No equal, nonempty packet pair");
 size_t rows=(s[2]-s[1])/8;
 if(rows>10000)return fail("Candidate table exceeds inspection limit");
 std::vector<P3OFace> raw;raw.reserve(rows);
 size_t p=s[2],q=s[3],tri=0,quad=0;
 while(p<s[3]){
  if(s[3]-p<8||s[4]-q<8||raw.size()==rows)return fail("Packet extent/count mismatch");
  unsigned family=d[p+7]&0xfc;
  if((family!=0x34&&family!=0x3c)||(d[q+7]&0xfc)!=family)
   return fail("Paired packet opcodes do not agree");
  unsigned count=family==0x34?3:4,length=4+12*count;
  if(length>s[3]-p||length>s[4]-q)return fail("Truncated candidate packet");
  P3OFace face{};face.count=uint8_t(count);
  auto row=s[1]+8*raw.size();
  for(unsigned j=0;j<count;++j)face.indices[j]=p3o_u16(d,row+2*j);
  if(count==3){
   auto pad=p3o_u16(d,row+6);
   if(pad!=0&&pad!=0xcdcd&&pad!=0xffff)return fail("Unrecognized triangle index padding");
   ++tri;
  }else ++quad;
  for(unsigned j=0;j<count;++j)for(unsigned k=0;k<j;++k)
   if(face.indices[j]==face.indices[k])return fail("Repeated candidate corner");
  raw.push_back(face);p+=length;q+=length;
 }
 if(raw.size()!=rows||q!=s[4])return fail("Packet/index count mismatch");
 unsigned divisor=0;
 for(unsigned candidate:{1u,4u,8u}){
  bool valid=true;
  for(const auto& f:raw)for(unsigned j=0;j<f.count;++j)
   if(f.indices[j]%candidate||f.indices[j]/candidate>=model.vertices.size())valid=false;
  if(valid){if(divisor)return fail("Ambiguous index units (direct/4-byte/8-byte)");divisor=candidate;}
 }
 if(!divisor)return fail("No valid index units");
 for(auto& f:raw)for(unsigned j=0;j<f.count;++j)f.indices[j]/=divisor;
 out.faces=std::move(raw);out.divisor=divisor;out.triangles=tri;out.quads=quad;
 out.reason="Unverified BSA-style packet/index candidate";
 return out;
}
}
