// Synthetic structural/PCM fixtures only; no game or copyrighted audio.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "asf_audio.hpp"
#include "resource_tree.hpp"
#include <array>
#include <cassert>
#include <vector>
#include <iterator>
#include <chrono>
#include <cstdlib>
#include <iostream>
using namespace mayhem;
namespace fs=std::filesystem;
static const std::array<std::uint8_t,12> schl{'S','C','H','l',12,0,0,0,0xFF,0,0,0};
static std::vector<std::uint8_t> pcm_fixture(){
    std::vector<std::uint8_t> wav{
        'R','I','F','F',36,0,0,0,'W','A','V','E',
        'f','m','t',' ',16,0,0,0,1,0,2,0,0x22,0x56,0,0,
        0x88,0x58,1,0,4,0,16,0,
        'd','a','t','a',0,0,0,0};
    // Short, low-amplitude alternating test samples; not music.
    for(unsigned i=0;i<5512;++i){
        std::uint16_t sample=std::uint16_t(i%64<32?1000:-1000);
        for(unsigned j=0;j<2;++j){wav.push_back(std::uint8_t(sample));wav.push_back(std::uint8_t(sample>>8));}
    }
    auto put=[&](std::size_t offset,std::uint32_t v){for(unsigned i=0;i<4;++i)wav[offset+i]=std::uint8_t(v>>(8*i));};
    put(4,std::uint32_t(wav.size()-8));put(40,std::uint32_t(wav.size()-44));return wav;
}
static std::vector<std::uint8_t> bytes(const fs::path& p){
    std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),std::istreambuf_iterator<char>()};
}
template<class F> static bool rejected(F f){try{f();}catch(const std::exception&){return true;}return false;}
struct LocalFixtureDir {
    fs::path path;
    LocalFixtureDir(){
        auto seed=std::chrono::steady_clock::now().time_since_epoch().count();
        path=fs::temp_directory_path()/("Mayhem ASF export regression "+std::to_string(seed));
        if(!fs::create_directory(path))throw std::runtime_error("Test directory exists");
    }
    ~LocalFixtureDir(){std::error_code ec;fs::remove_all(path,ec);}
};
#ifdef _WIN32
int wmain(int argc,wchar_t** argv){
    // The parent uses this executable as a deterministic subprocess fixture for
    // the vgmstream interface. It is NOT a decoder or a test of actual game audio.
    if(argc==5&&std::wstring_view(argv[1])==L"-i"&&std::wstring_view(argv[2])==L"-o"){
        if(bytes(argv[4])!=std::vector<std::uint8_t>(schl.begin(),schl.end()))return 2;
        asf_write_original(argv[3],pcm_fixture());return 0;
    }
    if(argc!=1)return 3;
#else
int main(){
#endif
    assert(asf_extension("WCW_MUSIC.ASF")&&asf_extension("foo.asf")&&!asf_extension("foo.psh"));
    assert(ea_schl_header(schl));
    wcw::TraversalBudget budget;
    auto node=wcw::resource_tree("test.ASF",schl,budget);
    assert(node.method=="EA SCHl ASF audio"&&node.children.empty());
    auto invalid=schl;
    invalid[0]='x';assert(!ea_schl_header(invalid));
    invalid=schl;invalid[4]=13;assert(!ea_schl_header(invalid));
    invalid=schl;invalid[4]=7;assert(!ea_schl_header(invalid));
    auto wav=pcm_fixture();auto fmt=wav_format(wav);
    assert(fmt.channels==2&&fmt.sampleRate==22050&&fmt.bits==16);
    wav[0]='X';assert(wav_format(wav).sampleRate==0);
    using F=AsfExportFormat;
    assert(asf_export_filename("mayhemfe.asf",F::Original)=="mayhemfe.asf");
    assert(asf_export_filename("mayhemfe.ASF",F::Original)=="mayhemfe.ASF");
    assert(asf_export_filename("m0015wr0.asf",F::Wav)=="m0015wr0.wav");
    assert(asf_export_filename("m03fcn00.asf",F::Mp3)=="m03fcn00.mp3");
    for(auto bad:{"../track.asf","fake\\track.asf","C:track.asf","NUL.asf","CON.foo.asf",".asf","file.psh","bad?.asf"})
        assert(rejected([&]{asf_export_filename(bad,F::Original);}));
    LocalFixtureDir temp;
    const std::array formats{F::Original,F::Wav,F::Mp3};
    auto targets=asf_export_targets(temp.path,"mayhemfe.asf",formats);
    assert(targets.size()==3&&targets[0].path.filename()=="mayhemfe.asf"&&targets[1].path.filename()=="mayhemfe.wav"&&targets[2].path.filename()=="mayhemfe.mp3");
    asf_check_export_targets(targets);
    auto duplicate=targets;duplicate.push_back({F::Original,temp.path/"MAYHEMFE.ASF"});
    assert(rejected([&]{asf_check_export_targets(duplicate);}));
    asf_write_original(targets[0].path,schl);
    assert(bytes(targets[0].path)==std::vector<std::uint8_t>(schl.begin(),schl.end()));
    assert(rejected([&]{asf_write_original(targets[0].path,invalid);}));
    assert(rejected([&]{asf_check_export_targets(targets);}));
    assert(bytes(targets[0].path)==std::vector<std::uint8_t>(schl.begin(),schl.end()));
#ifdef _WIN32
    auto fixtureExe=fs::absolute(argv[0]);
    auto raw=asf_export_targets(temp.path,"raw.ASF",std::array{F::Original});
    asf_export_track(schl,raw);
    assert(bytes(raw.front().path)==std::vector<std::uint8_t>(schl.begin(),schl.end()));
    auto pair=asf_export_targets(temp.path,"track.asf",std::array{F::Original,F::Wav});
    asf_export_track(schl,pair,fixtureExe);
    assert(bytes(pair[0].path)==std::vector<std::uint8_t>(schl.begin(),schl.end()));
    assert(bytes(pair[1].path)==pcm_fixture());
    auto fail=asf_export_targets(temp.path,"invalid.asf",std::array{F::Original,F::Wav});
    assert(rejected([&]{asf_export_track(invalid,fail,fixtureExe);}));
    assert(!fs::exists(fail[0].path)&&!fs::exists(fail[1].path));
    // CI stages pinned FFmpeg before running CTest and requires real MP3 encoding.
    if(std::getenv("MAYHEM_REQUIRE_MP3_TEST")){
        auto encoder=asf_mp3_encoder_path();
        auto three=asf_export_targets(temp.path,"triple.asf",formats);
        asf_export_track(schl,three,fixtureExe,encoder);
        assert(bytes(three[0].path)==std::vector<std::uint8_t>(schl.begin(),schl.end()));
        assert(bytes(three[1].path)==pcm_fixture());
        assert(fs::file_size(three[2].path)>0);
        auto decoded=temp.path/"test decoded.wav";
        asf_run_tool(encoder,asf_quote(encoder)+L" -nostdin -v error -n -i "+asf_quote(three[2].path)+
                     L" -c:a pcm_s16le "+asf_quote(decoded),"MP3 roundtrip failed");
        auto check=wav_format(bytes(decoded));
        assert(check.channels==2&&check.sampleRate==22050&&check.bits==16);
    }
#endif
    std::cout<<"ASF names, flat targets, no overwrite and original-byte preservation passed\n";
    return 0;
}
