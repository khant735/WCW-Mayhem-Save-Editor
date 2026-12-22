#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "p3o_gpu_hlsl.hpp"
#include <iostream>
int main(){try{
 for(const auto& p:{std::pair{"modelVS","vs_5_0"},std::pair{"modelPS","ps_5_0"},std::pair{"displayVS","vs_5_0"},std::pair{"displayPS","ps_5_0"}}) {
  auto b=mayhem::compileP3OHlsl(p.first,p.second);if(!b->GetBufferSize())return 1;
 }
 std::cout<<"Direct3D 11/12 shared HLSL compiled successfully\n";return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
