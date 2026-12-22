#pragma once
#include "../native/mayhem/p3o_layout.hpp"
#include "texture_core.hpp"
#include <cmath>
#include <limits>
#include <set>
#include <sstream>
namespace mayhem {
enum class P3OView { Original, Points, CandidateWire, CandidateSolid };
struct P3OCamera {double yaw=25,pitch=15,zoom=1,roll=0,panX=0,panY=0,panZ=0;};
struct P3OScreenPoint {double x,y,z;};
inline std::vector<P3OScreenPoint> projectP3O(const P3OLayout& m,P3OCamera c,P3OView mode,std::span<const std::array<int16_t,3>> reference={}) {
 if(m.vertices.empty())throw std::runtime_error("Empty P3O coordinates");
 if(!std::isfinite(c.yaw)||!std::isfinite(c.pitch)||!std::isfinite(c.zoom))
  throw std::runtime_error("Invalid P3O camera");
 std::vector<P3OScreenPoint> p;p.reserve(m.vertices.size());
 if(mode==P3OView::Original){
  double extent=1;for(const auto& v:m.vertices)for(auto x:v)extent=std::max(extent,std::abs(double(x)));
  for(const auto& v:m.vertices)p.push_back({256+220*(double(v[0])+.35*v[2])/extent/1.35,256-220*double(v[1])/extent,0});
  return p;
 }
 if(reference.empty())reference=m.vertices;
 std::array<double,3> lo{},hi{};
 for(unsigned i=0;i<3;++i)lo[i]=hi[i]=reference.front()[i];
 for(const auto& v:reference)for(unsigned i=0;i<3;++i){
  lo[i]=std::min(lo[i],double(v[i]));hi[i]=std::max(hi[i],double(v[i]));
 }
 const double yaw=c.yaw*3.141592653589793/180,pitch=c.pitch*3.141592653589793/180;
 const double cy=std::cos(yaw),sy=std::sin(yaw),cp=std::cos(pitch),sp=std::sin(pitch);
 double radius=1;
 for(const auto& v:reference){
  double x=v[0]-(lo[0]+hi[0])*.5,y=v[1]-(lo[1]+hi[1])*.5,z=v[2]-(lo[2]+hi[2])*.5;
  radius=std::max(radius,std::sqrt(x*x+y*y+z*z));
 }
 for(const auto& v:m.vertices){
  double x=v[0]-(lo[0]+hi[0])*.5,y=v[1]-(lo[1]+hi[1])*.5,z=v[2]-(lo[2]+hi[2])*.5;
  double a=x*cy+z*sy,b=-x*sy+z*cy;
  p.push_back({a,y*cp-b*sp,y*sp+b*cp});
 }
 double scale=220*std::clamp(c.zoom,.25,8.)/radius;
 const double roll=c.roll*3.141592653589793/180,cr=std::cos(roll),sr=std::sin(roll);
 for(auto& v:p){double x=v.x+c.panZ*radius*sy,y=v.y-c.panZ*radius*cy*sp;v.x=256+(x*cr-y*sr)*scale+c.panX;v.y=256-(x*sr+y*cr)*scale+c.panY;}
 return p;
}
inline wcw::Image renderP3O(const P3OLayout& m,const P3OTopology& topo,P3OCamera c,P3OView mode){
 constexpr int N=512;
 wcw::Image img{N,N,std::vector<wcw::Pixel>(N*N,{24,24,24,255})};
 const auto p=projectP3O(m,c,mode);
 auto pixel=[&](int x,int y,wcw::Pixel color){if(x>=0&&y>=0&&x<N&&y<N)img.pixels[size_t(y)*N+x]=color;};
 bool faces=(mode==P3OView::CandidateWire||mode==P3OView::CandidateSolid)&&!topo.faces.empty();
 if(!faces){
  for(auto v:p)for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx)
   pixel(int(v.x)+dx,int(v.y)+dy,{220,220,220,255});
  return img;
 }
 auto line=[&](P3OScreenPoint a,P3OScreenPoint b){
  int x=int(std::lround(a.x)),y=int(std::lround(a.y)),ex=int(std::lround(b.x)),ey=int(std::lround(b.y));
  int dx=std::abs(ex-x),sx=x<ex?1:-1,dy=-std::abs(ey-y),sy=y<ey?1:-1,err=dx+dy;
  for(;;){pixel(x,y,{100,205,235,255});if(x==ex&&y==ey)break;int e=2*err;if(e>=dy){err+=dy;x+=sx;}if(e<=dx){err+=dx;y+=sy;}}
 };
 std::vector<double> zbuf;
 size_t samples=0;
 if(mode==P3OView::CandidateSolid)zbuf.assign(N*N,-std::numeric_limits<double>::infinity());
 auto tri=[&](P3OScreenPoint a,P3OScreenPoint b,P3OScreenPoint c){
  auto cross=[](P3OScreenPoint a,P3OScreenPoint b,P3OScreenPoint c){return (b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);};
  double area=cross(a,b,c);if(std::abs(area)<1e-8)return;
  int x0=std::clamp(int(std::floor(std::min({a.x,b.x,c.x}))),0,N-1),x1=std::clamp(int(std::ceil(std::max({a.x,b.x,c.x}))),0,N-1);
  int y0=std::clamp(int(std::floor(std::min({a.y,b.y,c.y}))),0,N-1),y1=std::clamp(int(std::ceil(std::max({a.y,b.y,c.y}))),0,N-1);
  samples+=size_t(x1-x0+1)*(y1-y0+1);
  if(samples>50000000)throw std::runtime_error("Candidate solid raster budget exceeded");
  uint8_t g=area>0?185:120;
  for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
   P3OScreenPoint v{double(x)+.5,double(y)+.5,0};
   double u=cross(b,c,v)/area,w=cross(c,a,v)/area,t=1-u-w;
   if(u<0||w<0||t<0)continue;
   size_t i=size_t(y)*N+x;double z=u*a.z+w*b.z+t*c.z;
   if(z>zbuf[i]){zbuf[i]=z;img.pixels[i]={uint8_t(g/2),g,uint8_t(g+25),255};}
  }
 };
 for(const auto& f:topo.faces){
  if(f.count!=3&&f.count!=4)throw std::runtime_error("Invalid candidate corner count");
  for(unsigned j=0;j<f.count;++j)if(f.indices[j]>=p.size())throw std::runtime_error("Candidate corner outside coordinates");
  auto a=p[f.indices[0]],b=p[f.indices[1]],c=p[f.indices[2]];
  // PS1 quad packet strip convention is an explicit hypothesis for P3O.
  if(mode==P3OView::CandidateWire){line(a,b);line(a,c);
   if(f.count==3)line(b,c);else{auto d=p[f.indices[3]];line(b,d);line(c,d);}
  }else{tri(a,b,c);if(f.count==4)tri(b,p[f.indices[3]],c);}
 }
 return img;
}
inline std::string p3oReport(std::span<const uint8_t> d,const P3OLayout& m,const P3OTopology& t){
 std::ostringstream o;
 o<<"Signature 0x0163; bytes "<<d.size()<<"\nHeader +2/+4/+6: "<<m.groupCount<<" / "<<m.flags<<" / "<<m.unknown;
 o<<"\nSection offsets:";for(auto v:m.sections)o<<" "<<v;
 o<<"\nSection lengths:";for(unsigned i=0;i<4;++i)o<<" "<<m.sections[i+1]-m.sections[i];o<<" | tail "<<d.size()-m.sections[4];
 size_t indexBytes=m.sections[2]-m.sections[1],packetBytes=m.sections[3]-m.sections[2];
 o<<"\nIndex-table hypothesis: "<<indexBytes<<" bytes ("<<indexBytes/8<<" complete 8-byte rows, "<<indexBytes%8<<" remainder)";
 size_t rows=indexBytes/8;
 if(indexBytes%8==0&&rows&&rows<=packetBytes/40&&packetBytes<=52ull*rows&&(packetBytes-40*rows)%12==0){
  auto q=(packetBytes-40*rows)/12;
  o<<" | length-only 40/52-byte packet hypothesis: "<<rows-q<<" triangles, "<<q<<" quads";
 }else o<<" | length-only 40/52-byte hypothesis does not fit";
 o<<"\n8-byte coordinate records: "<<m.vertices.size();
 if(!m.vertices.empty())for(unsigned i=0;i<3;++i){
  auto [lo,hi]=std::minmax_element(m.vertices.begin(),m.vertices.end(),[i](const auto& a,const auto& b){return a[i]<b[i];});
  o<<" | "<<"XYZ"[i]<<" "<<(*lo)[i]<<".."<<(*hi)[i];
 }
 std::set<uint16_t> words(m.fourthWords.begin(),m.fourthWords.end());
 o<<"\nFourth-word distinct values: "<<words.size()<<"; first "<<std::min<size_t>(words.size(),16)<<":";
 size_t n=0;for(auto word:words){if(n++==16)break;o<<" "<<word;}
 o<<"\nTopology: "<<t.reason;
 if(!t.faces.empty())o<<" | "<<t.triangles<<" triangles, "<<t.quads<<" quads, divisor "<<t.divisor;
 o<<"\nProvisional local coordinates. Joint transforms, materials and UVs not decoded.";
 return o.str();
}
}
