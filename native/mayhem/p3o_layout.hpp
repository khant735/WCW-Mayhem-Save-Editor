#pragma once
#include <array>
#include <cstdint>
#include <cstddef>
#include <vector>
#include <stdexcept>
namespace mayhem {
struct P3OLayout {
 uint16_t groupCount, flags, unknown;
 std::array<uint32_t,5> sections;
 std::vector<std::array<int16_t,3>> vertices;
};
inline P3OLayout decodeP3OLayout(const std::vector<uint8_t>& d) {
 auto require=[](bool ok){if(!ok)throw std::runtime_error("Invalid P3O layout");};
 auto u16=[&](size_t p)->uint16_t{require(p<=d.size()&&d.size()-p>=2);return uint16_t(d[p]|(uint16_t(d[p+1])<<8));};
 auto u32=[&](size_t p)->uint32_t{return uint32_t(u16(p))|(uint32_t(u16(p+2))<<16);};
 auto s16=[&](size_t p)->int16_t{int v=u16(p);return int16_t(v>=32768?v-65536:v);};
 require(d.size()>=36&&u16(0)==0x0163);
 P3OLayout out{};
 out.groupCount=u16(2);out.flags=u16(4);out.unknown=u16(6);
 for(size_t i=0;i<5;++i)out.sections[i]=u32(8+4*i);
 auto a=out.sections;
 require(a[0]>=36&&a[4]<=d.size());
 for(size_t i=1;i<5;++i)require(a[i]>=a[i-1]);
 require((a[1]-a[0])%8==0&&a[3]-a[2]==a[4]-a[3]);
 for(size_t p=a[0];p<a[1];p+=8)out.vertices.push_back({s16(p),s16(p+2),s16(p+4)});
 return out;
}
}
