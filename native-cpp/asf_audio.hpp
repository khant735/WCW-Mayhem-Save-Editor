#pragma once
// EA SCHl .asf playback using vgmstream-cli and Windows MCI (not archive compression).
// The CLI is a separate, pinned third-party dependency; never execute a shell.
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <stdexcept>
#include <vector>
#include <array>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include <set>
namespace mayhem {
inline bool asf_extension(std::string_view name) {
    if(name.size()<4)return false;
    auto suffix=name.substr(name.size()-4);
    auto lower=[](char c){return c>='A'&&c<='Z'?char(c+('a'-'A')):c;};
    return lower(suffix[0])=='.'&&lower(suffix[1])=='a'&&lower(suffix[2])=='s'&&lower(suffix[3])=='f';
}
inline bool ea_schl_header(std::span<const std::uint8_t> data) {
    // EA chunks start with SCHl and a LE32 chunk size (including its 8-byte prefix).
    if(data.size()<8||data[0]!='S'||data[1]!='C'||data[2]!='H'||data[3]!='l')return false;
    std::uint32_t size=std::uint32_t(data[4])|(std::uint32_t(data[5])<<8)|
        (std::uint32_t(data[6])<<16)|(std::uint32_t(data[7])<<24);
    return size>=8&&size<=data.size();
}
struct WavFormat { unsigned channels{},sampleRate{},bits{}; };
inline WavFormat wav_format(std::span<const std::uint8_t> bytes) {
    auto fourcc=[&](size_t at,const char* str){return at<=bytes.size()&&bytes.size()-at>=4&&
       bytes[at]==str[0]&&bytes[at+1]==str[1]&&bytes[at+2]==str[2]&&bytes[at+3]==str[3];};
    if(bytes.size()<12||!fourcc(0,"RIFF")||!fourcc(8,"WAVE"))return {};
    auto u16=[&](size_t at){return unsigned(bytes[at])|(unsigned(bytes[at+1])<<8);};
    auto u32=[&](size_t at){return std::uint32_t(bytes[at])|(std::uint32_t(bytes[at+1])<<8)|
        (std::uint32_t(bytes[at+2])<<16)|(std::uint32_t(bytes[at+3])<<24);};
    for(size_t p=12;p+8<=bytes.size();){
        auto len=u32(p+4);if(len>bytes.size()-p-8)return {};
        if(fourcc(p,"fmt ")&&len>=16){
            auto codec=u16(p+8),channels=u16(p+10),rate=u32(p+12),bits=u16(p+22);
            if((codec==1||codec==3)&&channels>=1&&channels<=8&&rate>=8000&&rate<=384000)
                return {channels,rate,bits};
            return {};
        }
        size_t step=8+size_t(len)+(len&1);if(step>bytes.size()-p)break;p+=step;
    }
    return {};
}

// Direct audio export keeps archive names instead of encoding dots into tree-directory names.
enum class AsfExportFormat {Original,Wav,Mp3};
inline std::string asf_ascii_lower(std::string value){
    for(auto& c:value)if(c>='A'&&c<='Z')c=char(c+('a'-'A'));
    return value;
}
inline std::string asf_export_filename(std::string_view nativeName,AsfExportFormat format){
    if(!asf_extension(nativeName)||nativeName.size()<=4||nativeName.size()>240)
        throw std::runtime_error("Invalid native ASF filename");
    for(unsigned char c:nativeName)
        if(c<32||c==127||std::string_view("/\\:*?\"<>|").find(char(c))!=std::string_view::npos)
            throw std::runtime_error("Unsafe native ASF filename");
    auto name=std::string(nativeName);
    auto stem=asf_ascii_lower(name.substr(0,name.find('.')));
    if(stem.empty()||stem=="con"||stem=="prn"||stem=="aux"||stem=="nul"||
       (stem.size()==4&&(stem.starts_with("com")||stem.starts_with("lpt"))&&stem[3]>='0'&&stem[3]<='9'))
        throw std::runtime_error("Reserved native ASF filename");
    if(format==AsfExportFormat::Original)return name;
    return name.substr(0,name.size()-4)+(format==AsfExportFormat::Wav?".wav":".mp3");
}
struct AsfExportTarget {AsfExportFormat format;std::filesystem::path path;};
inline bool asf_export_destination_exists(const std::filesystem::path& p){
    return std::filesystem::exists(std::filesystem::symlink_status(p));
}
inline std::vector<AsfExportTarget> asf_export_targets(
    const std::filesystem::path& dir,std::string_view nativeName,std::span<const AsfExportFormat> formats){
    std::vector<AsfExportTarget> targets;
    std::set<std::string> seen;
    for(auto format:formats){
        auto name=asf_export_filename(nativeName,format);
        if(!seen.insert(asf_ascii_lower(name)).second)throw std::runtime_error("Duplicate audio export format");
        targets.push_back({format,dir/name});
    }
    return targets;
}
inline void asf_check_export_targets(std::span<const AsfExportTarget> targets){
    std::set<std::wstring> paths;
    for(const auto& t:targets){
        auto key=std::filesystem::absolute(t.path).lexically_normal().wstring();
        for(auto& c:key)if(c>=L'A'&&c<=L'Z')c=wchar_t(c+(L'a'-L'A'));
        if(!paths.insert(key).second)throw std::runtime_error("Duplicate audio export filename");
        if(asf_export_destination_exists(t.path))throw std::runtime_error("Audio export destination already exists");
    }
}
// Write the original bytes unchanged, never silently overwrite an existing file.
inline void asf_write_original(const std::filesystem::path& p,std::span<const std::uint8_t> data){
    if(asf_export_destination_exists(p))throw std::runtime_error("Audio export destination already exists");
    std::ofstream file(p,std::ios::binary);
    if(!file)throw std::runtime_error("Cannot create ASF file");
    if(!data.empty())file.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size()));
    file.close();
    if(!file)throw std::runtime_error("ASF write failed");
}
}
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <filesystem>
#include <fstream>
#include <cwchar>
#include <array>
namespace mayhem {
inline std::wstring asf_quote(const std::filesystem::path& p){return L"\""+p.wstring()+L"\"";}
inline std::filesystem::path asf_decoder_path(){
        std::array<wchar_t,32768> path{};auto n=GetModuleFileNameW(nullptr,path.data(),DWORD(path.size()));
        if(!n||n>=path.size())throw std::runtime_error("Cannot locate executable for vgmstream");
        auto dir=std::filesystem::path(path.data()).parent_path();
        for(auto p:{dir/"vgmstream"/"vgmstream-cli.exe",dir/"vgmstream-cli.exe"})
            if(std::filesystem::is_regular_file(p))return p;
        std::array<wchar_t,32768> found{};
        auto size=SearchPathW(nullptr,L"vgmstream-cli.exe",nullptr,DWORD(found.size()),found.data(),nullptr);
        if(size>0&&size<found.size())return std::filesystem::path(found.data());
        throw std::runtime_error("vgmstream-cli.exe not found. Put the vgmstream Windows CLI in the vgmstream folder next to the asset browser, or on PATH.");
    }
inline std::filesystem::path asf_mp3_encoder_path(){
    std::array<wchar_t,32768> exe{};
    auto n=GetModuleFileNameW(nullptr,exe.data(),DWORD(exe.size()));
    if(n&&n<exe.size()){
        auto dir=std::filesystem::path(exe.data()).parent_path();
        for(auto p:{dir/"ffmpeg"/"ffmpeg.exe",dir/"ffmpeg.exe"})
            if(std::filesystem::is_regular_file(p))return p;
    }
    std::array<wchar_t,32768> found{};
    auto size=SearchPathW(nullptr,L"ffmpeg.exe",nullptr,DWORD(found.size()),found.data(),nullptr);
    if(size>0&&size<found.size())return std::filesystem::path(found.data());
    throw std::runtime_error("MP3 encoding requires FFmpeg with libmp3lame. Put ffmpeg.exe next to Asset Browser (or on PATH). ASF/WAV export does not require FFmpeg.");
}
inline std::filesystem::path asf_temp_folder(){
    std::array<wchar_t,32768> base{};
    auto len=GetTempPathW(DWORD(base.size()),base.data());
    if(!len||len>=base.size())throw std::runtime_error("No Windows temporary directory");
    wchar_t unique[MAX_PATH]{};
    if(!GetTempFileNameW(base.data(),L"MAH",0,unique))throw std::runtime_error("Cannot create temporary audio path");
    if(!DeleteFileW(unique)||!CreateDirectoryW(unique,nullptr))throw std::runtime_error("Cannot create temporary audio directory");
    return std::filesystem::path(unique);
}
class AsfTempFolder {
public:
    const std::filesystem::path path=asf_temp_folder();
    AsfTempFolder()=default;
    AsfTempFolder(const AsfTempFolder&)=delete;
    AsfTempFolder& operator=(const AsfTempFolder&)=delete;
    ~AsfTempFolder(){std::error_code ec;std::filesystem::remove_all(path,ec);}
};
inline void asf_run_tool(const std::filesystem::path& cli,std::wstring args,const char* error){
    STARTUPINFOW startup{};startup.cb=sizeof(startup);
    PROCESS_INFORMATION process{};
    // Explicit executable, no shell, no user-derived command options.
    if(!CreateProcessW(cli.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,cli.parent_path().c_str(),&startup,&process))
        throw std::runtime_error(error);
    CloseHandle(process.hThread);
    DWORD wait=WaitForSingleObject(process.hProcess,60000),exitCode=1;
    if(wait!=WAIT_OBJECT_0){TerminateProcess(process.hProcess,1);WaitForSingleObject(process.hProcess,INFINITE);}
    else GetExitCodeProcess(process.hProcess,&exitCode);
    CloseHandle(process.hProcess);
    if(wait!=WAIT_OBJECT_0||exitCode!=0)throw std::runtime_error(error);
}
inline WavFormat asf_decode_wav(std::span<const std::uint8_t> data,const std::filesystem::path& dir,
                               const std::filesystem::path& cli){
    if(!ea_schl_header(data))throw std::runtime_error("Selected ASF has no valid EA SCHl header");
    if(data.size()>128u*1024u*1024u)throw std::runtime_error("ASF decode exceeds 128 MiB limit");
    const auto input=dir/"music.asf",output=dir/"music.wav";
    asf_write_original(input,data);
    asf_run_tool(cli,asf_quote(cli)+L" -i -o "+asf_quote(output)+L" "+asf_quote(input),
                 "vgmstream failed to decode EA SCHl ASF");
    std::array<std::uint8_t,4096> prefix{};
    std::ifstream wav(output,std::ios::binary);wav.read(reinterpret_cast<char*>(prefix.data()),prefix.size());
    auto count=wav.gcount();if(count<=0)throw std::runtime_error("vgmstream produced an empty WAV");
    auto fmt=wav_format(std::span<const std::uint8_t>(prefix.data(),std::size_t(count)));
    if(!fmt.sampleRate)throw std::runtime_error("vgmstream output is not a supported WAV stream");
    return fmt;
}
inline void asf_encode_mp3(const std::filesystem::path& cli,const std::filesystem::path& dir){
    const auto wav=dir/"music.wav",mp3=dir/"music.mp3";
    // FFmpeg receives PCM WAV only. High-quality LAME VBR; no gain, filters or forced resampling.
    asf_run_tool(cli,asf_quote(cli)+L" -nostdin -hide_banner -loglevel error -n -i "+asf_quote(wav)+
        L" -map 0:a:0 -map_metadata -1 -c:a libmp3lame -q:a 0 "+asf_quote(mp3),
        "MP3 encoding failed: FFmpeg must support libmp3lame");
    if(!std::filesystem::is_regular_file(mp3)||std::filesystem::file_size(mp3)==0)
        throw std::runtime_error("MP3 encoder produced no output");
}
inline void asf_export_track(std::span<const std::uint8_t> data,std::span<const AsfExportTarget> targets,
                             const std::filesystem::path& decoder={},const std::filesystem::path& encoder={}){
    asf_check_export_targets(targets);
    if(targets.empty())return;
    const bool wav=std::any_of(targets.begin(),targets.end(),[](auto& t){return t.format==AsfExportFormat::Wav;});
    const bool mp3=std::any_of(targets.begin(),targets.end(),[](auto& t){return t.format==AsfExportFormat::Mp3;});
    AsfTempFolder temp;
    if(wav||mp3)asf_decode_wav(data,temp.path,decoder.empty()?asf_decoder_path():decoder);
    else asf_write_original(temp.path/"music.asf",data);
    if(mp3)asf_encode_mp3(encoder.empty()?asf_mp3_encoder_path():encoder,temp.path);
    // Convert in a private staging folder; only publish complete streams. Never overwrite.
    std::vector<std::filesystem::path> written;
    try{
        for(const auto& t:targets){
            const auto source=temp.path/(t.format==AsfExportFormat::Original?"music.asf":t.format==AsfExportFormat::Wav?"music.wav":"music.mp3");
            if(!std::filesystem::copy_file(source,t.path,std::filesystem::copy_options::none))
                throw std::runtime_error("Cannot copy completed audio export");
            written.push_back(t.path);
        }
    }catch(...){for(const auto& p:written){std::error_code ec;std::filesystem::remove(p,ec);}throw;}
}
class AsfAudioPlayer {
    std::filesystem::path folder;
    bool opened=false;
    WavFormat format_{};
    std::wstring alias=L"wcw_mayhem_asf_audio";
    void command(const std::wstring& s){
        MCIERROR error=mciSendStringW(s.c_str(),nullptr,0,nullptr);
        if(error)throw std::runtime_error("Windows WAV playback failed (MCI "+std::to_string(error)+")");
    }
    unsigned status_number(const wchar_t* field)const {
        if(!opened)return 0;
        wchar_t value[100]{};
        auto query=std::wstring(L"status ")+alias+L" "+field;
        if(mciSendStringW(query.c_str(),value,100,nullptr))return 0;
        return unsigned(std::wcstoul(value,nullptr,10));
    }
    std::wstring mode()const {
        if(!opened)return L"stopped";
        wchar_t value[100]{};
        if(mciSendStringW((L"status "+alias+L" mode").c_str(),value,100,nullptr))return {};
        return value;
    }
    void remove_folder() noexcept {
        std::error_code ec;if(!folder.empty())std::filesystem::remove_all(folder,ec);folder.clear();
    }
public:
    AsfAudioPlayer()=default;
    AsfAudioPlayer(const AsfAudioPlayer&)=delete;
    AsfAudioPlayer& operator=(const AsfAudioPlayer&)=delete;
    ~AsfAudioPlayer(){close();}
    bool loaded()const{return opened;}
    WavFormat format()const{return format_;}
    unsigned length_ms()const{return status_number(L"length");}
    unsigned position_ms()const{return status_number(L"position");}
    bool playing()const{return mode()==L"playing";}
    void close()noexcept{
        if(opened){mciSendStringW((L"close "+alias).c_str(),nullptr,0,nullptr);opened=false;}
        format_={};remove_folder();
    }
    void load(std::span<const std::uint8_t> data){
        if(!ea_schl_header(data))throw std::runtime_error("Selected ASF has no valid EA SCHl header");
        if(data.size()>128u*1024u*1024u)throw std::runtime_error("ASF preview exceeds 128 MiB limit");
        close();
        try{
            folder=asf_temp_folder();
            const auto output=folder/"music.wav";
            format_=asf_decode_wav(data,folder,asf_decoder_path());
            command(L"open "+asf_quote(output)+L" type waveaudio alias "+alias);
            opened=true;
            command(L"set "+alias+L" time format milliseconds");
        }catch(...){close();throw;}
    }
    void toggle(){
        if(!opened)throw std::runtime_error("No ASF audio loaded");
        if(playing()){command(L"pause "+alias);return;}
        if(mode()==L"paused"){command(L"resume "+alias);return;}
        if(position_ms()>=length_ms())command(L"seek "+alias+L" to start");
        command(L"play "+alias);
    }
    void stop(){
        if(!opened)return;
        command(L"stop "+alias);
        command(L"seek "+alias+L" to start");
    }
};
}
#endif
