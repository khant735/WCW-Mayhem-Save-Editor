#pragma once
#include <windows.h>
#include <shellapi.h>
#include <filesystem>
#include <stdexcept>
#include <string>
namespace wcw {
inline bool movie_name(std::string n){
 for(auto& c:n)if(c>='a'&&c<='z')c-=32;
 auto p=n.find_last_of("/\\");if(p!=std::string::npos)n=n.substr(p+1);
 return n=="VHEAVY.XA"||n=="VCRUISE.XA"||n=="VEADOLBY.XA"||n=="VMAYHEM.XA";
}
inline std::filesystem::path ffmpeg_path(){
 wchar_t exe[32768]{};
 GetModuleFileNameW(nullptr,exe,32768);
 auto local=std::filesystem::path(exe).parent_path()/L"ffmpeg.exe";
 if(std::filesystem::is_regular_file(local))return local;
 wchar_t found[32768]{};
 auto n=SearchPathW(nullptr,L"ffmpeg.exe",nullptr,32768,found,nullptr);
 if(n&&n<32768)return found;
 throw std::runtime_error("FFmpeg not found. Place ffmpeg.exe beside the Asset Browser or install it on PATH.");
}
inline void convert_movie(const std::filesystem::path& input,const std::filesystem::path& output){
 auto exe=ffmpeg_path();
 if(std::filesystem::exists(output))throw std::runtime_error("Destination exists");
 std::wstring cmd=L"\""+exe.wstring()+L"\" -nostdin -n -f psxstr -i \""+input.wstring()+L"\" -map 0:v:0 -map 0:a:0? -c:v libx264 -pix_fmt yuv420p -c:a aac -movflags +faststart \""+output.wstring()+L"\"";
 STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))throw std::runtime_error("Cannot launch FFmpeg");
 CloseHandle(pi.hThread);WaitForSingleObject(pi.hProcess,INFINITE);DWORD code=1;GetExitCodeProcess(pi.hProcess,&code);CloseHandle(pi.hProcess);
 if(code||!std::filesystem::is_regular_file(output))throw std::runtime_error("FFmpeg conversion failed; check PSX STR stream compatibility.");
}
inline void play_movie(const std::filesystem::path& path,HWND owner){
 if(reinterpret_cast<INT_PTR>(ShellExecuteW(owner,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)throw std::runtime_error("No associated MP4 player");
}
}
