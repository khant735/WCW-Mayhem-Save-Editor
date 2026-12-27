#pragma once
#include "p3o_obj.hpp"
#include <fstream>
#include <cmath>
#include <unordered_set>
namespace mayhem {
struct LightVec{double x{},y{},z{};LightVec operator+(LightVec b)const{return{x+b.x,y+b.y,z+b.z};}LightVec operator-(LightVec b)const{return{x-b.x,y-b.y,z-b.z};}LightVec operator*(double s)const{return{x*s,y*s,z*s};}};
inline double lightDot(LightVec a,LightVec b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline LightVec lightCross(LightVec a,LightVec b){return{a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
inline LightVec lightUnit(LightVec v){auto l=std::sqrt(lightDot(v,v));if(l<1e-8)throw std::runtime_error("Invalid light direction");return v*(1/l);}
inline LightVec lightVec(std::array<int16_t,3> p){return{double(p[0]),double(p[1]),double(p[2])};}
inline std::array<int16_t,3> lightPoint(LightVec p){auto c=[](double v){return int16_t(std::clamp(std::lround(v),-32768l,32767l));};return{c(p.x),c(p.y),c(p.z)};}
struct ArenaFixture{std::string id;size_t base{},head{};LightVec pivot,rest;double offset{};};
struct ArenaLightRig{std::vector<ArenaFixture> fixtures;};
struct ArenaLightSettings{bool enabled=true,animate=true,sync=false,beams=true;int speed=100,intensity=70,haze=35,colour=0;};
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
// three 7-bit gains (64=neutral), beam <-1 packs 6-bit RGB and opacity.
inline float lightTint(LightVec c){auto q=[](double v){return unsigned(std::clamp(std::lround(v*64),0l,127l));};return float(2+q(c.x)+(q(c.y)<<7)+(q(c.z)<<14));}
inline float lightBeam(LightVec c,double alpha){auto q=[](double v){return unsigned(std::clamp(std::lround(v*63),0l,63l));};return -float(2+q(c.x)+(q(c.y)<<6)+(q(c.z)<<12)+(q(alpha)<<18));}
inline LightVec unpackTint(float p){unsigned q=unsigned(p-2);return{double(q&127)/64,double((q>>7)&127)/64,double((q>>14)&127)/64};}
inline wcw::Pixel beamPixel(float p,int x,int y){unsigned q=unsigned(-p-2);unsigned a=(q>>18)&63;unsigned d=(unsigned(x)*13u+unsigned(y)*29u)&63;return{uint8_t((q&63)*255/63),uint8_t(((q>>6)&63)*255/63),uint8_t(((q>>12)&63)*255/63),uint8_t(d<a?255:0)};}
inline ObjModel animateArenaLights(const ObjModel& src,const ArenaLightRig& rig,const ArenaLightSettings& settings,double time,bool wire=false){
 if(!settings.enabled||rig.fixtures.empty())return src;
 ObjModel out=src;out.previewReference=src.previewReference.empty()?src.vertices:src.previewReference;out.previewLightShade.assign(src.faces.size(),0);
 struct Light{LightVec origin,dir,col;};std::vector<Light> lamps;double power=std::clamp(settings.intensity,0,100)/100.;
 for(size_t n=0;n<rig.fixtures.size();++n){auto& f=rig.fixtures[n];double t=time*settings.speed*.01,phase=settings.sync?0:n*1.37;
  bool elevated=f.pivot.y>700;double pan=.75*std::sin(t*.8+phase),tilt=(elevated?-.28:2.7)+.25*std::sin(t*.57+phase);
  auto toward=lightUnit(LightVec{-f.pivot.x,0,-f.pivot.z});LightVec side{toward.z,0,-toward.x};auto dir=lightUnit(toward*(elevated?std::cos(pan):-.28)+side*std::sin(pan)+LightVec{0,tilt,0});
  auto col=lightColour(t*.7+phase,settings.colour,n);auto origin=f.pivot+dir*f.offset;lamps.push_back({origin,dir,col});
  // Duplicate only the animated head's vertices to ensure the stationary base
  // and any shared source coordinates cannot inherit the head transform.
  std::map<unsigned,unsigned> remap;
  for(size_t i=f.head;i<f.head+6;++i)for(unsigned j=0;j<out.faces[i].count;++j){auto old=src.faces[i].index[j];auto [it,fresh]=remap.emplace(old,unsigned(out.vertices.size()));if(fresh)out.vertices.push_back(lightPoint(f.pivot+lightRotate(lightVec(src.vertices.at(old))-f.pivot,f.rest,dir)));out.faces[i].index[j]=it->second;}
 }
 if(!wire)for(size_t i=0;i<src.faces.size();++i){
  LightVec p{};auto& f=out.faces[i];for(unsigned j=0;j<f.count;++j)p=p+lightVec(out.vertices[f.index[j]]);p=p*(1./f.count);
  LightVec gain{1,1,1};for(auto& l:lamps){auto delta=p-l.origin;double dist=std::sqrt(lightDot(delta,delta));if(dist<1||dist>3600)continue;double cone=lightDot(delta*(1/dist),l.dir);double fall=std::clamp((cone-.91)/.075,0.,1.)*power/(1+dist*dist/1800000.);gain=gain+l.col*(fall*.95);}
  out.previewLightShade[i]=lightTint(gain);
 }
 if(!wire&&settings.beams&&settings.haze>0&&power>0)for(auto& l:lamps){
  double length=2200,radius=length*.20;auto u=lightUnit(lightCross(l.dir,std::abs(l.dir.y)>.95?LightVec{1,0,0}:LightVec{0,1,0}));auto v=lightCross(l.dir,u);unsigned origin=unsigned(out.vertices.size());out.vertices.push_back(lightPoint(l.origin));
  constexpr unsigned segments=12;for(unsigned j=0;j<segments;++j){double a=6.283185307179586*j/segments;out.vertices.push_back(lightPoint(l.origin+l.dir*length+(u*std::cos(a)+v*std::sin(a))*radius));}
  for(unsigned j=0;j<segments;++j){ObjFace f{};f.count=3;f.textured=false;f.index={origin,origin+1+j,origin+1+(j+1)%segments,0};out.faces.push_back(f);out.previewLightShade.push_back(lightBeam(l.col,power*std::clamp(settings.haze,0,100)/100.*.28));}
 }
 return out;
}
}
