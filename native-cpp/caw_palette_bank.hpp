#pragma once
#include "caw_audit.hpp"
namespace wcw {
inline constexpr unsigned caw_palette_count=7,caw_palette_bytes=512,caw_palette_colours=256;
inline bool caw_is_palette_bank(const ResourceNode& n){
    return caw_key(n.name)=="all.pal"&&n.original.size()==caw_palette_count*caw_palette_bytes;
}
inline std::array<ResourceNode,caw_palette_count> caw_virtual_palettes(const ResourceNode& bank){
    if(!caw_is_palette_bank(bank))throw std::runtime_error("Expected seven 512-byte raw CLUTs");
    std::array<ResourceNode,caw_palette_count> entries;
    for(unsigned i=0;i<caw_palette_count;++i){
        auto& n=entries[i];n.name="all_pal"+std::to_string(i)+".pal";
        n.method="Virtual CLUT (not an original file)";
        n.original.assign(bank.original.begin()+i*caw_palette_bytes,bank.original.begin()+(i+1)*caw_palette_bytes);
    }
    return entries;
}
struct CawColour {unsigned word,r,g,b,stp;};
inline CawColour caw_colour(std::span<const std::uint8_t> bytes,unsigned index){
    if(bytes.size()!=caw_palette_bytes||index>=caw_palette_colours)throw std::runtime_error("Invalid palette or colour index");
    auto v=tex_le(bytes,index*2,2);return {v,v&31,(v>>5)&31,(v>>10)&31,v>>15};
}
inline Image caw_swatch(std::span<const std::uint8_t> bytes){
    if(bytes.size()!=caw_palette_bytes)throw std::runtime_error("Expected 512-byte CLUT");
    Image im{16,16,{}};im.pixels.reserve(caw_palette_colours);
    for(unsigned i=0;i<caw_palette_colours;++i){
        auto p=psx_color(caw_colour(bytes,i).word);
        p[3]=255; // Raw RGB inspection; STP is reported separately, not baked into the swatch.
        im.pixels.push_back(p);
    }
    return im;
}
// Invent only a neutral index-ramp image and VRAM coordinates; preserve every original CLUT byte.
inline Bytes caw_reconstructed_tim(std::span<const std::uint8_t> bytes){
    if(bytes.size()!=caw_palette_bytes)throw std::runtime_error("Expected 512-byte CLUT");
    Bytes out;auto le=[&](unsigned value,unsigned n){for(unsigned i=0;i<n;++i)out.push_back(static_cast<std::uint8_t>(value>>(8*i)));};
    le(16,4);le(9,4); // 8bpp indexed TIM with CLUT.
    le(524,4);le(0,2);le(0,2);le(256,2);le(1,2);
    out.insert(out.end(),bytes.begin(),bytes.end());
    le(268,4);le(0,2);le(1,2);le(8,2);le(16,2); // 8 VRAM words = 16 8bpp pixels.
    for(unsigned i=0;i<caw_palette_colours;++i)out.push_back(static_cast<std::uint8_t>(i));
    return out;
}
// Require a complete 8bpp TIM with exactly one 256-colour CLUT and a valid image block.
inline Bytes caw_tim_clut(std::span<const std::uint8_t> b){
    if(b.size()<544||tex_le(b,0,4)!=16||tex_le(b,4,4)!=9||tex_le(b,8,4)!=524||tex_le(b,16,2)!=256||tex_le(b,18,2)!=1)
        throw std::runtime_error("Not a single-CLUT 8bpp TIM");
    auto size=tex_le(b,532,4),w=tex_le(b,540,2),h=tex_le(b,542,2);
    if(!w||!h||size<12||size!=b.size()-532||std::uint64_t(w)*h*2!=size-12)throw std::runtime_error("Invalid TIM image block");
    return Bytes(b.begin()+20,b.begin()+532);
}
struct CawPaletteDiff {unsigned bytes,words;};
inline CawPaletteDiff caw_palette_diff(std::span<const std::uint8_t> a,std::span<const std::uint8_t> b){
    if(a.size()!=512||b.size()!=512)throw std::runtime_error("CLUT comparison requires two 512-byte tables");
    CawPaletteDiff d{};
    for(unsigned i=0;i<512;++i)d.bytes+=a[i]!=b[i];
    for(unsigned i=0;i<256;++i)d.words+=tex_le(a,i*2,2)!=tex_le(b,i*2,2);
    return d;
}
// Archive-wide revision gate: this is the prior byte audit, not a live disc comparison.
inline std::string caw_audited_palette_comparison(unsigned archive_crc,unsigned i,bool alternate){
    if(archive_crc!=0xdbc10d70u||i>=7)return "Not audited for this archive revision";
    return alternate&&i==0?"Audited prototype CAW.BIG: 2 bytes (2 words) differ":"Audited prototype "+std::string(alternate?"CAW.BIG":"CAW_PSX.BIG")+": identical CLUT";
}
}
