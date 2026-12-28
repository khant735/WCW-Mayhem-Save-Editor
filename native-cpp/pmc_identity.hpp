#pragma once
// Read-only identification of user-supplied PMC records. No game data is stored.
#include "pmc_catalog.hpp"
#include <iomanip>
#include <sstream>
#include <limits>
namespace mayhem {
using PmcDigest=std::array<uint8_t,32>;
inline uint32_t pmcCrc32(std::span<const uint8_t> bytes){
 static const auto table=[]{
  std::array<uint32_t,256> t{};
  for(unsigned i=0;i<256;++i){uint32_t c=i;for(int j=0;j<8;++j)c=(c>>1)^((c&1)?0xedb88320u:0u);t[i]=c;}
  return t;
 }();
 uint32_t crc=0xffffffffu;for(auto b:bytes)crc=table[(crc^b)&255]^(crc>>8);return ~crc;
}
inline PmcDigest pmcSha256(std::span<const uint8_t> bytes){
 // FIPS 180-4 SHA-256. Process padding in a fixed-size block, not a second copy of the bank.
 constexpr uint32_t k[64]={
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
  0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
  0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
  0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
  0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
  0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
  0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
 std::array<uint32_t,8> h{0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
 auto block=[&](std::span<const uint8_t> data){
  uint32_t w[64]{};
  for(unsigned i=0;i<16;++i)for(unsigned j=0;j<4;++j)w[i]=(w[i]<<8)|data[4*i+j];
  for(unsigned i=16;i<64;++i){auto x=w[i-15],y=w[i-2];w[i]=w[i-16]+(std::rotr(x,7)^std::rotr(x,18)^(x>>3))+w[i-7]+(std::rotr(y,17)^std::rotr(y,19)^(y>>10));}
  auto [a,b,c,d,e,f,g,z]=h;
  for(unsigned i=0;i<64;++i){
   uint32_t t=z+(std::rotr(e,6)^std::rotr(e,11)^std::rotr(e,25))+((e&f)^(~e&g))+k[i]+w[i];
   uint32_t u=(std::rotr(a,2)^std::rotr(a,13)^std::rotr(a,22))+((a&b)^(a&c)^(b&c));
   z=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+u;
  }
  h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
 };
 const uint64_t bits=uint64_t(bytes.size())*8;
 while(bytes.size()>=64){block(bytes.first(64));bytes=bytes.subspan(64);}
 std::array<uint8_t,64> tail{};std::copy(bytes.begin(),bytes.end(),tail.begin());tail[bytes.size()]=0x80;
 if(bytes.size()>=56){block(tail);tail.fill(0);}
 for(unsigned i=0;i<8;++i)tail[63-i]=uint8_t(bits>>(8*i));
 block(tail);
 PmcDigest result{};for(unsigned i=0;i<8;++i)for(unsigned j=0;j<4;++j)result[i*4+j]=uint8_t(h[i]>>(24-j*8));
 return result;
}
inline std::string pmcHex(const PmcDigest& hash){
 std::ostringstream s;s<<std::hex<<std::setfill('0');for(auto b:hash)s<<std::setw(2)<<unsigned(b);return s.str();
}
inline std::string pmcCrcHex(uint32_t hash){
 std::ostringstream s;s<<std::hex<<std::setfill('0')<<std::setw(8)<<hash;return s.str();
}
inline std::span<const uint8_t> pmcRecordBytes(std::span<const uint8_t> bank,const PmcEntry& e){
 pmc_require(e.valid&&e.offset<e.end&&e.end<=bank.size(),"PMC identity: invalid record range");
 return bank.subspan(e.offset,e.end-e.offset);
}
inline void pmcValidateIdentityClip(const PmcClip& clip){
 pmc_require(clip.duration>0&&clip.duration<=255&&!clip.ticks.empty()&&clip.ticks.size()<=255&&
  clip.ticks.size()==clip.keys.size()&&clip.ticks.size()==clip.rootKeys.size()&&
  clip.ticks.front()==0&&clip.ticks.back()+1==clip.duration,"PMC identity: invalid decoded dimensions");
 for(size_t i=1;i<clip.ticks.size();++i)pmc_require(clip.ticks[i]>clip.ticks[i-1],"PMC identity: invalid tick order");
}
struct PmcIdentity {
 PmcDigest raw,timing,rotation,root,decoded;
 uint32_t crc{};
};
inline PmcIdentity pmcIdentity(std::span<const uint8_t> record,const PmcClip& clip){
 pmcValidateIdentityClip(clip);
 // Versioned canonical encoding: domain tag + duration/count/ticks or count
 // + signed 16-bit little-endian samples. No IDs, labels, bank offsets or modes.
 wcw::Bytes t{'P','M','C','T',1,uint8_t(clip.duration),uint8_t(clip.ticks.size())};
 for(auto tick:clip.ticks)t.push_back(uint8_t(tick));
 wcw::Bytes r{'P','M','C','R',1,uint8_t(clip.keys.size())};
 wcw::Bytes p{'P','M','C','P',1,uint8_t(clip.rootKeys.size())};
 auto append=[](wcw::Bytes& b,double value){
  pmc_require(std::isfinite(value)&&value>=-32768&&value<=32767&&std::trunc(value)==value,"PMC identity: non-native sample");
  auto word=uint16_t(int(value));b.push_back(uint8_t(word));b.push_back(uint8_t(word>>8));
 };
 for(const auto& frame:clip.keys)for(const auto& joint:frame)for(auto v:joint)append(r,v);
 for(const auto& frame:clip.rootKeys)for(auto v:frame)append(p,v);
 wcw::Bytes all{'P','M','C','D',1};
 all.insert(all.end(),t.begin(),t.end());all.insert(all.end(),r.begin(),r.end());all.insert(all.end(),p.begin(),p.end());
 return {pmcSha256(record),pmcSha256(t),pmcSha256(r),pmcSha256(p),pmcSha256(all),pmcCrc32(record)};
}
enum class PmcMatchTier {BinaryAndDecoded,BinaryOnly,Decoded,Near,Metadata,Count};
inline constexpr std::array<const char*,size_t(PmcMatchTier::Count)> pmcMatchNames{
 "Exact bytes + exact decoded keys","Exact bytes only","Exact decoded keys (different bytes)",
 "Near decoded keys (heuristic)","Matching duration/key counts only"};
struct PmcMatch {
 PmcMatchTier tier=PmcMatchTier::Metadata;
 bool timingEqual=false,modeEqual=false,rotationEqual=false,rootEqual=false;
 double maxRotation{},maxRoot{};
};
inline std::optional<PmcMatch> pmcCompareIdentity(std::span<const uint8_t> a,const PmcClip& x,
 std::span<const uint8_t> b,const PmcClip& y){
 pmcValidateIdentityClip(x);pmcValidateIdentityClip(y);
 const bool raw=a.size()==b.size()&&std::equal(a.begin(),a.end(),b.begin());
 if(x.duration!=y.duration||x.keys.size()!=y.keys.size()||x.rootKeys.size()!=y.rootKeys.size()){
  if(raw){PmcMatch m;m.tier=PmcMatchTier::BinaryOnly;m.modeEqual=x.mode==y.mode;return m;}
  return std::nullopt;
 }
 PmcMatch m;m.timingEqual=x.ticks==y.ticks;m.modeEqual=x.mode==y.mode;
 for(size_t i=0;i<x.keys.size();++i){
  for(size_t j=0;j<20;++j)for(size_t k=0;k<3;++k)m.maxRotation=std::max(m.maxRotation,std::abs(x.keys[i][j][k]-y.keys[i][j][k]));
  for(size_t k=0;k<3;++k)m.maxRoot=std::max(m.maxRoot,std::abs(x.rootKeys[i][k]-y.rootKeys[i][k]));
 }
 m.rotationEqual=m.maxRotation==0;m.rootEqual=m.maxRoot==0;
 const bool decoded=m.timingEqual&&m.rotationEqual&&m.rootEqual;
 if(raw)m.tier=decoded?PmcMatchTier::BinaryAndDecoded:PmcMatchTier::BinaryOnly;
 else if(decoded)m.tier=PmcMatchTier::Decoded;
 else if(m.timingEqual&&m.maxRotation<=16&&m.maxRoot<=2)m.tier=PmcMatchTier::Near;
 return m;
}
struct PmcIdentityHit {std::string bank,label;size_t row{};std::optional<unsigned> id;unsigned mode{};PmcMatch match;};
struct PmcIdentityScan {
 size_t banks{},rows{},invalid{},decodeErrors{},excluded{},self{};
 static constexpr size_t displayLimit=100;
 std::array<size_t,size_t(PmcMatchTier::Count)> counts{};
 std::array<std::vector<PmcIdentityHit>,size_t(PmcMatchTier::Count)> hits;
};
inline void pmcScanIdentityBank(PmcIdentityScan& scan,const std::string& name,std::span<const uint8_t> bank,
 const PmcDirectory& directory,const PmcProfile& profile,
 std::span<const uint8_t> target,const PmcClip& reference,std::optional<size_t> selfRow={}){
 ++scan.banks;
 for(size_t i=0;i<directory.entries.size();++i){
  ++scan.rows;
  if(selfRow&&i==*selfRow){++scan.self;continue;}
  const auto& e=directory.entries[i];
  if(!e.valid){++scan.invalid;continue;}
  try{
   auto bytes=pmcRecordBytes(bank,e);
   const size_t pos=e.footer+(e.hasId?4:0);
   // Valid structural timing lets us exclude different durations and key counts before decoding.
   if(pos>=bytes.size()||bytes.size()-pos<2)throw std::runtime_error("PMC identity: footer timing missing");
   if(bytes[pos]!=reference.duration||bytes[pos+1]!=reference.keys.size()){++scan.excluded;continue;}
   auto candidate=decodePmcClip(bank,e,profile);
   auto match=pmcCompareIdentity(target,reference,bytes,candidate);
   if(!match){++scan.excluded;continue;}
   size_t tier=size_t(match->tier);++scan.counts[tier];
   if(scan.hits[tier].size()<PmcIdentityScan::displayLimit)
    scan.hits[tier].push_back({name,e.label,i,e.hasId?std::optional<unsigned>(e.id):std::nullopt,candidate.mode,*match});
  }catch(const std::exception&){++scan.decodeErrors;}
 }
}
inline std::string pmcIdentityReport(std::span<const uint8_t> bank,const PmcEntry& entry,const PmcClip& clip){
 auto raw=pmcRecordBytes(bank,entry);auto id=pmcIdentity(raw,clip);
 std::ostringstream out;
 out<<"\nPMC identity fingerprints (v1; selected decoder profile)\n"
    <<"Bank bytes: "<<bank.size()<<" | CRC32: "<<pmcCrcHex(pmcCrc32(bank))<<"\nBank SHA-256: "<<pmcHex(pmcSha256(bank))<<"\n"
    <<"Selected record decode: "<<clip.duration<<" ticks | rotation keys "<<clip.keys.size()<<" | root keys "<<clip.rootKeys.size()<<" | mode "<<clip.mode<<"\n"
    <<"Record bytes: "<<raw.size()<<" | CRC32: "<<pmcCrcHex(id.crc)<<"\nRecord SHA-256: "<<pmcHex(id.raw)<<"\n"
    <<"Timing SHA-256: "<<pmcHex(id.timing)<<"\nRotation SHA-256: "<<pmcHex(id.rotation)
    <<"\nRoot SHA-256: "<<pmcHex(id.root)<<"\nDecoded SHA-256: "<<pmcHex(id.decoded)<<"\n"
    <<"Key ticks:";for(auto tick:clip.ticks)out<<" "<<tick;out<<"\n";
 return out.str();
}
inline std::string pmcIdentityScanReport(const PmcIdentityScan& scan){
 std::ostringstream out;
 out<<"\nSearch across loaded PMC banks (same decoder profile)\n"
    <<"Banks: "<<scan.banks<<" | Rows: "<<scan.rows<<" | Selected row excluded: "<<scan.self
    <<" | Duration/count rejected: "<<scan.excluded<<" | Invalid rows: "<<scan.invalid
    <<" | Candidate decode failures: "<<scan.decodeErrors<<"\n";
 for(size_t j=0;j<scan.counts.size();++j){
  out<<"\n"<<pmcMatchNames[j]<<": "<<scan.counts[j]<<"\n";
  for(const auto& hit:scan.hits[j]){
   const auto& m=hit.match;
   out<<"  "<<hit.bank<<" #"<<hit.row+1<<" ["<<(hit.label.empty()?"-":hit.label)<<"] ID "
      <<(hit.id?std::to_string(*hit.id):"-")<<" | mode "<<hit.mode<<(m.modeEqual?" (same)":" (different)")
      <<" | ticks "<<(m.timingEqual?"same":"differ")<<" | max rotation delta "<<m.maxRotation<<" | max root delta "<<m.maxRoot<<"\n";
  }
  if(scan.counts[j]>scan.hits[j].size())out<<"  ... "<<scan.counts[j]-scan.hits[j].size()<<" additional matching rows not displayed.\n";
 }
 out<<"Match tiers compare raw bytes and decoded signed keys directly. Near: same ticks, <=16 angle units and <=2 root units per component.\n"
    <<"Matching keys do not identify move semantics, actor roles, loader states or chaining. Alternate/fallback decoder results are provisional.\n";
 return out.str();
}
}
