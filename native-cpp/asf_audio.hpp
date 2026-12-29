#pragma once
// EA SCHl .asf playback using vgmstream-cli and Windows MCI (not archive compression).
// The CLI is a separate, pinned third-party dependency; never execute a shell.
#include <cstdint>
#include <span>
#include <string>
#include <string_view>
#include <stdexcept>
#include <vector>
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
}
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#include <filesystem>
#include <fstream>
#include <cwchar>
#include <array>
namespace mayhem {
class AsfAudioPlayer {
    std::filesystem::path folder;
    bool opened=false;
    WavFormat format_{};
    std::wstring alias=L"wcw_mayhem_asf_audio";
    static std::wstring quote(const std::filesystem::path& p){return L"\""+p.wstring()+L"\"";}
    static std::filesystem::path decoder_path(){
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
            std::array<wchar_t,32768> base{};
            auto len=GetTempPathW(DWORD(base.size()),base.data());
            if(!len||len>=base.size())throw std::runtime_error("No Windows temporary directory");
            wchar_t unique[MAX_PATH]{};
            if(!GetTempFileNameW(base.data(),L"MAH",0,unique))throw std::runtime_error("Cannot create temporary audio path");
            DeleteFileW(unique);
            folder=std::filesystem::path(unique);
            if(!CreateDirectoryW(folder.c_str(),nullptr))throw std::runtime_error("Cannot create temporary audio directory");
            const auto input=folder/"music.asf", output=folder/"music.wav";
            {
                std::ofstream file(input,std::ios::binary);
                if(!file||!file.write(reinterpret_cast<const char*>(data.data()),std::streamsize(data.size())))
                    throw std::runtime_error("Cannot write temporary ASF data");
            }
            const auto cli=decoder_path();
            std::wstring args=quote(cli)+L" -i -o "+quote(output)+L" "+quote(input);
            STARTUPINFOW startup{};startup.cb=sizeof(startup);
            PROCESS_INFORMATION process{};
            if(!CreateProcessW(cli.c_str(),args.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,cli.parent_path().c_str(),&startup,&process))
                throw std::runtime_error("Cannot start vgmstream-cli.exe");
            CloseHandle(process.hThread);
            DWORD wait=WaitForSingleObject(process.hProcess,60000),exitCode=1;
            if(wait==WAIT_TIMEOUT){TerminateProcess(process.hProcess,1);WaitForSingleObject(process.hProcess,INFINITE);}
            else if(wait==WAIT_OBJECT_0)GetExitCodeProcess(process.hProcess,&exitCode);
            CloseHandle(process.hProcess);
            if(wait!=WAIT_OBJECT_0||exitCode!=0||!std::filesystem::is_regular_file(output))
                throw std::runtime_error("vgmstream failed to decode EA SCHl ASF");
            std::array<std::uint8_t,4096> prefix{};
            std::ifstream wav(output,std::ios::binary);wav.read(reinterpret_cast<char*>(prefix.data()),prefix.size());
            auto count=wav.gcount();if(count<=0)throw std::runtime_error("vgmstream produced an empty WAV");
            format_=wav_format(std::span<const std::uint8_t>(prefix.data(),std::size_t(count)));
            if(!format_.sampleRate)throw std::runtime_error("vgmstream output is not a supported WAV stream");
            command(L"open "+quote(output)+L" type waveaudio alias "+alias);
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
