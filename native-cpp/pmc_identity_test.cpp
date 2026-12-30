#include "pmc_visual_names.hpp"
#include <iostream>
using namespace mayhem;
static void check(bool ok,const char* msg){if(!ok)throw std::runtime_error(msg);}
static void put(wcw::Bytes& b,size_t p,unsigned v){b.at(p)=uint8_t(v);b.at(p+1)=uint8_t(v>>8);}
// Artificial zero-channel key streams, not game data.
static wcw::Bytes fixture(bool compact,unsigned mode,unsigned id=12,unsigned root=0,unsigned duration=22){
 const size_t offset=compact?8:16,footer=356;
 wcw::Bytes b(offset+footer+(compact?4:8));
 put(b,0,1);b[2]=compact?1:0;put(b,4,unsigned(offset));
 if(!compact){b[8]='T';b[9]='E';b[10]='S';b[11]='T';}
 put(b,offset,0x105);put(b,offset+2,unsigned(footer));put(b,offset+332,344);b[offset+342]=uint8_t(mode);
 put(b,offset+344,root);
 size_t t=offset+footer;
 if(!compact){put(b,t,id);put(b,t+2,unsigned(b.size()-offset));t+=4;}
 b[t]=uint8_t(duration);b[t+1]=2;b[t+3]=uint8_t(duration-1);return b;
}
int main(){try{
 auto bytes=[](std::string_view s){return std::span<const uint8_t>(reinterpret_cast<const uint8_t*>(s.data()),s.size());};
 check(pmcHex(pmcSha256({}))=="e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855","empty SHA256");
 check(pmcHex(pmcSha256(bytes("abc")))=="ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad","abc SHA256");
 check(pmcHex(pmcSha256(bytes("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq")))=="248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1","two-block padding SHA256");
 check(pmcCrc32(bytes("123456789"))==0xcbf43926u,"CRC32 vector");
 auto a=fixture(false,0),b=fixture(true,2),differentId=fixture(false,0,13);
 const auto originalA=a,originalB=b;
 auto da=inspectPmc(a),db=inspectPmc(b),di=inspectPmc(differentId);
 auto ea=da.entries.at(0),eb=db.entries.at(0),ei=di.entries.at(0);
 auto x=decodePmcClip(a,ea),y=decodePmcClip(b,eb),z=decodePmcClip(differentId,ei);
 auto raw=pmcRecordBytes(a,ea),other=pmcRecordBytes(b,eb),idRaw=pmcRecordBytes(differentId,ei);
 auto i=pmcIdentity(raw,x),j=pmcIdentity(other,y),k=pmcIdentity(idRaw,z);
 check(i.raw!=j.raw&&i.crc!=j.crc&&i.decoded==j.decoded&&i.timing==j.timing&&i.rotation==j.rotation&&i.root==j.root,"same keys different layout");
 check(i.raw!=k.raw&&i.decoded==k.decoded,"footer ID excluded");
 check(pmcCompareIdentity(raw,x,raw,x)->tier==PmcMatchTier::BinaryAndDecoded,"exact raw");
 auto m=pmcCompareIdentity(raw,x,other,y);
 check(m&&m->tier==PmcMatchTier::Decoded&&!m->modeEqual&&m->timingEqual,"cross-mode exact");
 z.keys[1][0][0]=1;check(pmcCompareIdentity(raw,x,raw,z)->tier==PmcMatchTier::BinaryOnly,"raw only when decoded differs");
 check(pmcCompareIdentity(raw,x,idRaw,z)->tier==PmcMatchTier::Near,"near rotation");
 z.rootKeys[0][0]=3;check(pmcCompareIdentity(raw,x,idRaw,z)->tier==PmcMatchTier::Metadata,"far root");
 check(pmcIdentity(idRaw,z).rotation!=k.rotation&&pmcIdentity(idRaw,z).root!=k.root,"separate component fingerprints");
 z=x;z.duration=23;z.ticks.back()=22;check(!pmcCompareIdentity(raw,x,other,z),"different duration");
 auto bad=x;bad.keys.pop_back();try{pmcIdentity(raw,bad);throw std::logic_error("accepted bad clip");}catch(const std::runtime_error&){}
 PmcIdentityScan scan;pmcScanIdentityBank(scan,"base_pw.pmc",a,da,{},raw,x,0);
 pmcScanIdentityBank(scan,"anim01.pmc",b,db,{},raw,x);
 auto distant=fixture(false,0,12,12);pmcScanIdentityBank(scan,"test.pmc",distant,inspectPmc(distant),{},raw,x);
 auto longer=fixture(false,0,12,0,23);pmcScanIdentityBank(scan,"longer.pmc",longer,inspectPmc(longer),{},raw,x);
 auto invalid=da;invalid.entries[0].valid=false;pmcScanIdentityBank(scan,"invalid.pmc",a,invalid,{},raw,x);
 check(scan.banks==5&&scan.rows==5&&scan.self==1&&scan.excluded==1&&scan.invalid==1&&scan.counts[2]==1&&scan.counts[4]==1,"scan accounting");
 check(pmcIdentityScanReport(scan).find("anim01.pmc #1")!=std::string::npos,"scan report");
 check(pmcIdentityReport(a,ea,x).find(pmcHex(i.decoded))!=std::string::npos,"selected report");
 check(a==originalA&&b==originalB,"source preservation");
 check(std::size(pmcVisualNames)==844,"complete Build 174 group catalogue");
 std::set<unsigned> reviewedGroups;
 for(const auto& n:pmcVisualNames){
  check(n.group>=1&&n.group<=844&&reviewedGroups.insert(n.group).second,"unique reviewed group");
  check(!n.name.empty()&&!n.evidence.empty()&&(n.confidence=="high"||n.confidence=="medium"||n.confidence=="low"),"review evidence and confidence");
  check(pmcVisualLookup(n.decoded,n.mode,n.pair,n.pairMode)==&n,"exact visual group");
  check(!pmcVisualLookup(n.decoded,999,n.pair,n.pairMode),"mode gate");
  check(!pmcVisualLookup(n.decoded,n.mode,"wrong",n.pairMode),"response gate");
 }
 const auto& named=pmcVisualNames[55];
 check(named.group==56&&pmcVisualSearch("crippler crossface","",&named),"descriptive search without native label");
 check(pmcVisualSearch("CRIP FAC","CRIPFAC",&named),"case-insensitive multiple token search");
 check(pmcVisualSearch("running leg","PWRSLAM",nullptr,"RUNNING LEG DROP"),"roster title independently searchable");
 check(!pmcVisualSearch("diamond","PWRSLAM",nullptr),"no inferred alias");
 check(!pmcVisualLookup(pmcHex(i.decoded),x.mode),"unknown identity not visually named");
 check(pmcVisualBankNames("external:test.pmc",a,da,{},{}).at(0)==nullptr,"unverified external not named");
 std::cout<<"PMC fingerprint and comparison regression passed\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<"\n";return 1;}}
