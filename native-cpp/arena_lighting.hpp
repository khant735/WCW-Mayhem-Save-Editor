#pragma once
#include "p3o_obj.hpp"
#include <fstream>
#include <cmath>
#include <unordered_set>
#include <iomanip>
#include <limits>
namespace mayhem {
struct LightVec{double x{},y{},z{};LightVec operator+(LightVec b)const{return{x+b.x,y+b.y,z+b.z};}LightVec operator-(LightVec b)const{return{x-b.x,y-b.y,z-b.z};}LightVec operator*(double s)const{return{x*s,y*s,z*s};}};
inline double lightDot(LightVec a,LightVec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline LightVec lightCross(LightVec a,LightVec b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline LightVec lightUnit(LightVec v){auto l=std::sqrt(lightDot(v,v));if(l<1e-8)throw std::runtime_error("Invalid light direction");return v*(1/l);}
inline LightVec lightVec(std::array<int16_t,3> p){return{double(p[0]),double(p[1]),double(p[2])};}
inline std::array<int16_t,3> lightPoint(LightVec p){auto c=[](double v){return int16_t(std::clamp(std::lround(v),-32768l,32767l));};return{c(p.x),c(p.y),c(p.z)};}
struct ArenaFixture{std::string id;size_t base{},head{};LightVec pivot,rest;double offset{};};
struct ArenaLightRig{std::vector<ArenaFixture> fixtures;};
// Fixture values are independent overrides; absent entries retain V16 defaults.
struct FixtureSettings {
 bool enabled=true,beams=true;
 int mode=1,colour=0,speed=100,intensity=70,haze=35,rgbSpeed=100;
 int yaw=0,pitch=70,roll=0,beamWidth=22,beamLength=2200,r=255,g=255,b=255;
};
struct ArenaLightSettings{
 bool enabled=true,animate=true,sync=false,beams=true;
 int speed=100,intensity=70,haze=35,colour=0;
 bool defaultScene=true,blackout=false,emissive=true;
 int ambient=0,ambientR=255,ambientG=255,ambientB=255,emission=100,exposure=100,bloom=0;
 std::map<std::string,FixtureSettings> fixtures;
};
inline int percent(int v){return std::clamp(v,0,10000);}
inline FixtureSettings fixtureSettings(const ArenaLightSettings& s,const ArenaFixture& f){
 auto it=s.fixtures.find(f.id);if(it!=s.fixtures.end())return it->second;
 FixtureSettings p;p.mode=s.sync?2:1;p.speed=s.speed;p.intensity=s.intensity;p.haze=s.haze;p.colour=s.colour;
 p.yaw=int(std::lround(std::atan2(f.pivot.x,f.pivot.z)*180/3.141592653589793));if(p.yaw<0)p.yaw+=360;
 p.pitch=f.pivot.y>700?-16:70;if(f.pivot.y>700)p.yaw=(p.yaw+180)%360;
 return p;
}
inline bool validFixture(const FixtureSettings& p){
 return p.mode>=0&&p.mode<=2&&p.colour>=0&&p.colour<=4&&p.yaw>=0&&p.yaw<=360&&p.pitch>=-180&&p.pitch<=180&&p.roll>=0&&p.roll<=360&&p.beamWidth>=1&&p.beamWidth<=160&&p.beamLength>=1&&p.beamLength<=12000&&p.r>=0&&p.r<=255&&p.g>=0&&p.g<=255&&p.b>=0&&p.b<=255&&p.speed==percent(p.speed)&&p.intensity==percent(p.intensity)&&p.haze==percent(p.haze)&&p.rgbSpeed==percent(p.rgbSpeed);
}
inline bool validEnvironment(const ArenaLightSettings& s){
 return s.ambient==percent(s.ambient)&&s.emission==percent(s.emission)&&s.exposure==percent(s.exposure)&&s.bloom==percent(s.bloom)&&s.ambientR>=0&&s.ambientR<=255&&s.ambientG>=0&&s.ambientG<=255&&s.ambientB>=0&&s.ambientB<=255;
}
inline void writeLightingPreset(std::ostream& o,const ArenaLightSettings& s,const ArenaLightRig& rig,uint32_t hash){
 o<<"WCW_LIGHT_PRESET_V1 "<<hash<<" "<<rig.fixtures.size()<<"\n";
 o<<s.enabled<<" "<<s.animate<<" "<<s.beams<<" "<<s.defaultScene<<" "<<s.blackout<<" "<<s.emissive<<" "<<s.ambient<<" "<<s.ambientR<<" "<<s.ambientG<<" "<<s.ambientB<<" "<<s.emission<<" "<<s.exposure<<" "<<s.bloom<<"\n";
 for(auto& f:rig.fixtures){auto p=fixtureSettings(s,f);o<<f.id<<" "<<p.enabled<<" "<<p.beams<<" "<<p.mode<<" "<<p.colour<<" "<<p.speed<<" "<<p.intensity<<" "<<p.haze<<" "<<p.rgbSpeed<<" "<<p.yaw<<" "<<p.pitch<<" "<<p.roll<<" "<<p.beamWidth<<" "<<p.beamLength<<" "<<p.r<<" "<<p.g<<" "<<p.b<<"\n";}
 if(!o)throw std::runtime_error("Cannot write lighting preset");
}
inline ArenaLightSettings readLightingPreset(std::istream& in,const ArenaLightRig& rig,uint32_t hash){
 ArenaLightSettings s;std::string magic;uint32_t id;size_t count;
 if(!(in>>magic>>id>>count)||magic!="WCW_LIGHT_PRESET_V1"||id!=hash||count!=rig.fixtures.size())throw std::runtime_error("Preset does not match the selected arena");
 if(!(in>>s.enabled>>s.animate>>s.beams>>s.defaultScene>>s.blackout>>s.emissive>>s.ambient>>s.ambientR>>s.ambientG>>s.ambientB>>s.emission>>s.exposure>>s.bloom)||!validEnvironment(s))throw std::runtime_error("Invalid environment settings");
 for(size_t i=0;i<count;++i){std::string name;FixtureSettings p;
  if(!(in>>name>>p.enabled>>p.beams>>p.mode>>p.colour>>p.speed>>p.intensity>>p.haze>>p.rgbSpeed>>p.yaw>>p.pitch>>p.roll>>p.beamWidth>>p.beamLength>>p.r>>p.g>>p.b)||name!=rig.fixtures[i].id||!validFixture(p))throw std::runtime_error("Invalid fixture preset");
  s.fixtures.emplace(name,p);
 }std::string tail;if(in>>tail)throw std::runtime_error("Unexpected preset data");return s;
}

inline uint32_t lightHash(const std::vector<uint8_t>& b){uint32_t h=2166136261u;for(auto x:b)h=(h^x)*16777619u;return h;}
inline ArenaLightRig readArenaLightRig(std::istream& in,const ObjModel& m,uint32_t hash){
 std::string magic;size_t faces,count;uint32_t expected;
 if(!(in>>magic>>faces>>expected>>count)||magic!="WCW_LIGHT_RIG_V1"||faces!=m.faces.size()||expected!=hash||count>24)throw std::runtime_error("Lighting sidecar does not match P3O");
 ArenaLightRig r;std::unordered_set<size_t> used;std::unordered_set<std::string> names;
 for(size_t n=0;n<count;++n){ArenaFixture v;
  if(!(in>>v.id>>v.base>>v.head>>v.pivot.x>>v.pivot.y>>v.pivot.z>>v.rest.x>>v.rest.y>>v.rest.z>>v.offset)||v.id.size()>64||!names.insert(v.id).second||v.base>faces||v.head>faces||faces-v.base<6||faces-v.head<6||v.head!=v.base+6||!std::isfinite(v.offset)||v.offset<0||v.offset>1000)throw std::runtime_error("Invalid light fixture");
  for(double x:{v.pivot.x,v.pivot.y,v.pivot.z,v.rest.x,v.rest.y,v.rest.z})if(!std::isfinite(x)||std::abs(x)>32767)throw std::runtime_error("Invalid light pivot");
  for(size_t i=v.base;i<v.head+6;++i)if(!used.insert(i).second)throw std::runtime_error("Overlapping light face ranges");
  v.rest=lightUnit(v.rest);r.fixtures.push_back(v);
 }
 std::string extra;if(in>>extra)throw std::runtime_error("Unexpected light sidecar data");return r;
}
inline LightVec lightRotate(LightVec p,LightVec from,LightVec to){
 double c=std::clamp(lightDot(from,to),-1.,1.);auto v=lightCross(from,to);
 if(c<-.999999){auto axis=lightUnit(lightCross(from,std::abs(from.x)<.9?LightVec{1,0,0}:LightVec{0,1,0}));return axis*(2*lightDot(axis,p))-p;}
 return p+lightCross(v,p)+lightCross(v,lightCross(v,p))*(1/(1+c));
}
inline LightVec lightColour(double t,int preset,size_t i){
 constexpr double pi=3.141592653589793; if(preset==1)return{1,1,1};if(preset==2)return i%2?LightVec{1,.7,.08}:LightVec{.1,.35,1};if(preset==3)return i%2?LightVec{1,.08,.15}:LightVec{.6,.05,1};
 return{.5+.5*std::cos(t),.5+.5*std::cos(t-2*pi/3),.5+.5*std::cos(t+2*pi/3)};
}
// Float shade protocol: normal shade [0,1], wire -1; tint >1 packs
// three 7-bit gains (64=neutral, upper half logarithmic to 16384), beam <-1 packs 6-bit RGB and opacity.
inline float lightTint(LightVec c){auto q=[](double v){v=std::clamp(v,0.,16384.);return unsigned(std::clamp(std::lround(v<=1?v*64:64+63*std::log2(v)/14),0l,127l));};return float(2+q(c.x)+(q(c.y)<<7)+(q(c.z)<<14));}
inline float lightBeam(LightVec c,double alpha){auto q=[](double v){return unsigned(std::clamp(std::lround(std::clamp(v,0.,1.)*63),0l,63l));};return -float(2+q(c.x)+(q(c.y)<<6)+(q(c.z)<<12)+(q(alpha)<<18));}
inline LightVec unpackTint(float p){unsigned q=unsigned(p-2);auto u=[](unsigned v){return v<=64?double(v)/64:std::exp2((double(v)-64)*14/63);};return{u(q&127),u((q>>7)&127),u((q>>14)&127)};}
inline wcw::Pixel beamPixel(float p,int x,int y){unsigned q=unsigned(-p-2);unsigned a=(q>>18)&63;unsigned d=(unsigned(x)*13u+unsigned(y)*29u)&63;return{uint8_t((q&63)*255/63),uint8_t(((q>>6)&63)*255/63),uint8_t(((q>>12)&63)*255/63),uint8_t(d<a?255:0)};}
inline LightVec axisRotate(LightVec p,LightVec axis,double a){
 return p*std::cos(a)+lightCross(axis,p)*std::sin(a)+axis*(lightDot(axis,p)*(1-std::cos(a)));
}
inline bool emissiveScreen(const ObjModel& m,const ObjFace& f){
 if(!f.textured||f.material>=m.materials.size())return false;
 auto n=obj_lower(m.materials[f.material]);return n=="screenblue"||n=="screenblue.tim"||n.find("anim_jumbo")!=std::string::npos||n.find("trinitron")!=std::string::npos;
}
inline ObjModel animateArenaLights(const ObjModel& src,const ArenaLightRig& rig,const ArenaLightSettings& settings,double time,bool wire=false){
 if(rig.fixtures.empty())return src;
 if(!settings.enabled&&settings.defaultScene&&!settings.blackout&&settings.ambient==0&&settings.exposure==100&&settings.bloom==0&&settings.emissive)return src;
 ObjModel out=src;out.previewReference=src.previewReference.empty()?src.vertices:src.previewReference;
 out.previewDarkBackground=!settings.defaultScene||settings.blackout;
 out.previewBloom=settings.blackout?0:float(percent(settings.bloom)/100.);
 out.previewLightShade.assign(src.faces.size(),0);
 const double exposure=percent(settings.exposure)/100.;
 const bool dark=settings.blackout||exposure==0;
 constexpr double pi=3.141592653589793,rad=pi/180;
 struct Light{LightVec origin,dir,col;double power,haze,length,cosOuter,cosInner,radius;bool beam;};std::vector<Light> lamps;
 if(!std::isfinite(time))time=0;time=std::fmod(time,1e6);
 for(size_t n=0;n<rig.fixtures.size();++n){auto& f=rig.fixtures[n];auto p=fixtureSettings(settings,f);if(!validFixture(p))continue;
  double t=time*percent(p.speed)*.01,phase=p.mode==2?0:n*1.37;
  double yaw=p.yaw*rad,pitch=p.pitch*rad;
  if(p.mode!=0){yaw+=.75*std::sin(t*.8+phase);pitch+=.20*std::sin(t*.57+phase);}
  auto dir=lightUnit(LightVec{std::sin(yaw)*std::cos(pitch),std::sin(pitch),std::cos(yaw)*std::cos(pitch)});
  auto col=p.colour==4?LightVec{p.r/255.,p.g/255.,p.b/255.}:lightColour(time*p.rgbSpeed*.007+phase,p.colour,n);
  double power=percent(p.intensity)/100.,half=p.beamWidth*rad*.5;
  auto origin=f.pivot+dir*f.offset;
  if(settings.enabled&&p.enabled&&!dark&&power>0)lamps.push_back({origin,dir,col,power,percent(p.haze)/100.,double(p.beamLength),std::cos(half),std::cos(half*.65),p.beamLength*std::tan(half),settings.beams&&p.beams});
  std::map<unsigned,unsigned> remap;
  for(size_t i=f.head;i<f.head+6;++i)for(unsigned j=0;j<out.faces[i].count;++j){auto old=src.faces[i].index[j];auto [it,fresh]=remap.emplace(old,unsigned(out.vertices.size()));if(fresh)out.vertices.push_back(lightPoint(f.pivot+axisRotate(lightRotate(lightVec(src.vertices.at(old))-f.pivot,f.rest,dir),dir,p.roll*rad)));out.faces[i].index[j]=it->second;}
 }
 // A blackout also hides diagnostic wire geometry, while the host UI remains intact.
 if(dark){out.previewDarkBackground=true;out.previewBloom=0;if(wire){out.faces.clear();out.previewLightShade.clear();}else std::fill(out.previewLightShade.begin(),out.previewLightShade.end(),lightTint({0,0,0}));return out;}
 double ambient=percent(settings.ambient)/100.,base=settings.defaultScene?1.:0.;
 LightVec ambientGain{base+ambient*settings.ambientR/255.,base+ambient*settings.ambientG/255.,base+ambient*settings.ambientB/255.};
 if(wire&&!settings.defaultScene&&ambient==0&&lamps.empty()&&(!settings.emissive||settings.emission==0)){out.faces.clear();out.previewLightShade.clear();return out;}
 if(!wire)for(size_t i=0;i<src.faces.size();++i){
  LightVec p{};auto& f=out.faces[i];for(unsigned j=0;j<f.count;++j)p=p+lightVec(out.vertices[f.index[j]]);p=p*(1./f.count);
  auto a=lightVec(out.vertices[f.index[1]])-lightVec(out.vertices[f.index[0]]),b=lightVec(out.vertices[f.index[2]])-lightVec(out.vertices[f.index[0]]);
  auto normal=lightCross(a,b);double norm=std::sqrt(lightDot(normal,normal));
  LightVec gain=ambientGain;
  if(settings.emissive&&emissiveScreen(src,f))gain=gain+LightVec{1,1,1}*(percent(settings.emission)/100.);
  for(auto& l:lamps){auto delta=p-l.origin;double dist=std::sqrt(lightDot(delta,delta));if(dist<1||dist>l.length)continue;auto ray=delta*(1/dist);double cone=lightDot(ray,l.dir);
   double diffuse=norm>1e-8?std::abs(lightDot(normal,ray))/norm:0.;
   double fall=std::clamp((cone-l.cosOuter)/(l.cosInner-l.cosOuter),0.,1.)*l.power*diffuse/(1+dist*dist/1800000.);
   gain=gain+l.col*fall;
  }
  out.previewLightShade[i]=lightTint(gain*exposure);
 }
 if(!wire)for(auto& l:lamps){if(!l.beam||l.haze<=0)continue;
  // Restrict generated preview coordinates to the native signed coordinate range.
  double length=l.length,radius=std::min(l.radius,12000.);auto u=lightUnit(lightCross(l.dir,std::abs(l.dir.y)>.95?LightVec{1,0,0}:LightVec{0,1,0}));auto v=lightCross(l.dir,u);unsigned origin=unsigned(out.vertices.size());out.vertices.push_back(lightPoint(l.origin));
  constexpr unsigned segments=12;for(unsigned j=0;j<segments;++j){double a=2*pi*j/segments;out.vertices.push_back(lightPoint(l.origin+l.dir*length+(u*std::cos(a)+v*std::sin(a))*radius));}
  for(unsigned j=0;j<segments;++j){ObjFace f{};f.count=3;f.textured=false;f.index={origin,origin+1+j,origin+1+(j+1)%segments,0};out.faces.push_back(f);out.previewLightShade.push_back(lightBeam(l.col*std::min(1.,exposure),std::clamp(l.power*l.haze*.28*exposure,0.,1.)));}
 }
 return out;
}
}
