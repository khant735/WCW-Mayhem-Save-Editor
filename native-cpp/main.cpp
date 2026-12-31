#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <shellapi.h>
#include <shlobj.h> // DROPFILES for native drag-and-drop smoke test
#include "external_assets.hpp"
#include "arena_lighting.hpp"
#include "ring_colours.hpp"
#include "ring_size.hpp"
#include <pdh.h>
#include <pdhmsg.h>
#include <memory>
#include <map>
#include <iterator>
#include <tuple>
#include "psx_disc.hpp"
#include "p3o_audit.hpp"
#include "p3o_render.hpp"
#include "pmc_motion.hpp"
#include "pmc_catalog.hpp"
#include "pmc_diagnostics.hpp"
#include "pmc_identity.hpp"
#include "pmc_visual_names.hpp"
#include "pmc_weapon.hpp"
#include "pmc_scene.hpp"
#include "p3o_opengl.hpp"
#include "p3o_d3d11.hpp"
#include "p3o_d3d12.hpp"
#ifdef MAYHEM_DIRECT_VULKAN
#include "p3o_vulkan.hpp"
#endif
#include "resource_export.hpp"
#include "video_core.hpp"
#include "str_probe.hpp"
#include "asf_audio.hpp"
#include "music_metadata.hpp"
#include "caw_composition.hpp"
#include <sstream>
#include <cstdio>
#include <iomanip>
#include <cmath>
#include <chrono>
#include <deque>
#include <string_view>
#include "p3o_display.hpp"
using namespace wcw;
static HWND files,tree,status,win,filter,keyToggle,cawFilter,cawCompare,cawPalette,expandPalettes,paletteIndex,paletteTim,paletteCompare;
static std::array<ResourceNode,caw_palette_count> virtualPalettes;
static std::array<HTREEITEM,caw_palette_count> virtualPaletteItems{};
static int virtual_palette_index(const ResourceNode* n){if(n)for(unsigned i=0;i<virtualPalettes.size();++i)if(n==&virtualPalettes[i])return int(i);return -1;}
static unsigned current_caw_crc=0;
static std::map<ResourceNode*,std::string> caw_descriptions;
static std::unique_ptr<PSXDisc> disc;
static std::vector<std::string> visible_files;
static std::unique_ptr<ResourceNode> root;
static ResourceNode* selected=nullptr;
static ExternalWorkspace externalAssets;
static ExternalTextureRef externalPreview;
static HWND externalCategoryCombo{},externalImportButton{},externalReloadButton{},externalRemoveButton{},externalClearButton{},externalOptionsButton{};
static std::array<HTREEITEM,std::size(external_categories)> externalCategoryItems{};
static constexpr int externalBaseTop=104;
enum ExternalCommand { EXT_OPTIONS=60,EXT_SHOW=61,EXT_IMPORT=62,EXT_RELOAD=63,EXT_REMOVE=64,EXT_CLEAR=65,EXT_CATEGORY=66 };
// Only enabled by the standalone CTest command-line smoke mode.
static bool externalSmoke=false;
static mayhem::AsfAudioPlayer asfPlayer;
static HWND asfPlayButton{},asfStopButton{},asfExportButton{},musicSearch{},musicResearchSearch{},musicResearchText{};
static bool musicIndexLayout=false;
static auto musicAnalysisRevision=mayhem::MusicAnalysisRevision::Unknown;
static std::string musicQuery, musicResearchQuery;
static std::vector<std::filesystem::path> externalSmokePaths;
static unsigned externalSmokeContextCommand=0;
static int externalSmokeOptionChoice=-1;
static std::string externalSmokeError;

static bool external_active(){return root&&root->name=="External Assets";}
static std::string external_key(std::string name){return ExternalWorkspace::key(name);}
static bool external_model_key(std::string_view s){return s.starts_with("external:");}
static std::string external_slot_key(const std::string& s){return "external:"+external_key(s);}
static std::string selected_external_key(){if(!external_active()||!selected)return {};auto k=external_key(selected->name);for(auto& n:root->children)if(&n==selected&&externalAssets.files.count(k))return k;return {};}
static void show_external(const std::string& selectKey={});
static void external_menu(HWND h);
static void external_import_drop(HDROP drop,HWND source);
static void external_update_controls();
static const ResourceNode& scene_caw_archive();
static std::vector<mayhem::ObjTexture> external_textures(const std::string& key,const mayhem::ObjModel& model);

static Image image{};
static unsigned frame=0,frameCount=0;static bool playing=false;static HWND playSprite,fpsBox,frameLabel;
static std::vector<unsigned char> bgra;
static HWND modelMode,modelObj,modelEffect,textureFilter,modelBackend,mipFilter,anisoFilter;
static bool gpuActive=false;
static bool previewFullscreen=false;
static unsigned uiDpi=96;
static HFONT uiFont{};
static int ui_px(int n){return MulDiv(n,int(uiDpi),96);}
static int ui_logical(int n){return MulDiv(n,96,int(uiDpi));}
static void uiMove(HWND h,int x,int y,int w,int height,BOOL paint){MoveWindow(h,ui_px(x),ui_px(y),ui_px(w),ui_px(height),paint);}
static HWND uiCreate(LPCSTR cls,LPCSTR title,DWORD style,int x,int y,int w,int h,HWND parent,HMENU id,HINSTANCE instance,LPVOID param){
 auto child=CreateWindowA(cls,title,style,ui_px(x),ui_px(y),ui_px(w),ui_px(h),parent,id,instance,param);
 if(child&&uiFont)SendMessageA(child,WM_SETFONT,WPARAM(uiFont),FALSE);return child;
}
static void make_ui_font(){uiFont=CreateFontA(-ui_px(13),0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,"Segoe UI");}
static unsigned renderPreset=0,renderAspect=0,ssHalf=2,aaSamples=1,diagnosticMode=1;
static bool fxaa=false,vsync=true,actualSync=false;
static mayhem::RenderSize renderCustom{0,0};
static mayhem::RenderPlan actualPlan{},requestedPlan{};
static HWND diagnostics{},graphicsButton{};
static bool haveRender=false;
static std::string diagnosticText;
class GpuProcessCounters{
 PDH_HQUERY query{};PDH_HCOUNTER engine{},memory{};bool attempted=false;
 std::wstring prefix=L"pid_"+std::to_wstring(GetCurrentProcessId())+L"_";
 bool read(PDH_HCOUNTER counter,double& value,bool sum){
  if(!counter)return false;
  DWORD bytes=0,count=0;auto result=PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&bytes,&count,nullptr);
  if(result!=PDH_MORE_DATA||!bytes)return false;
  std::vector<uint64_t> data((bytes+7)/8);auto entries=reinterpret_cast<PDH_FMT_COUNTERVALUE_ITEM_W*>(data.data());
  if(PdhGetFormattedCounterArrayW(counter,PDH_FMT_DOUBLE,&bytes,&count,entries)!=ERROR_SUCCESS)return false;
  bool found=false;value=0;
  for(DWORD i=0;i<count;i++){auto& e=entries[i];if(!e.szName||std::wstring_view(e.szName).starts_with(prefix)==false)continue;
   if(e.FmtValue.CStatus!=PDH_CSTATUS_VALID_DATA&&e.FmtValue.CStatus!=PDH_CSTATUS_NEW_DATA)continue;
   double n=e.FmtValue.doubleValue;if(n<0||!std::isfinite(n))continue;value=sum?value+n:std::max(value,n);found=true;
  }
  return found;
 }
 public:
 bool engineValid=false,memoryValid=false;double utilization=0,dedicatedBytes=0;
 void collect(){
  if(!attempted){attempted=true;if(PdhOpenQueryW(nullptr,0,&query)!=ERROR_SUCCESS)return;
   if(PdhAddEnglishCounterW(query,L"\\GPU Engine(*)\\Utilization Percentage",0,&engine)!=ERROR_SUCCESS)engine=nullptr;
   if(PdhAddEnglishCounterW(query,L"\\GPU Process Memory(*)\\Dedicated Usage",0,&memory)!=ERROR_SUCCESS)memory=nullptr;
  }
  engineValid=memoryValid=false;if(!query||PdhCollectQueryData(query)!=ERROR_SUCCESS)return;
  engineValid=read(engine,utilization,false);memoryValid=read(memory,dedicatedBytes,true);
 }
 ~GpuProcessCounters(){if(query)PdhCloseQuery(query);}
};
static GpuProcessCounters gpuCounters;
using PreviewClock=std::chrono::steady_clock;
static PreviewClock::time_point lastPresentation{},lastRenderStart{};
static std::deque<double> frameIntervals;
static double lastFrameMs=0;
static void hide_diagnostics(){haveRender=false;if(diagnostics)ShowWindow(diagnostics,SW_HIDE);frameIntervals.clear();lastPresentation={};}

static WINDOWPLACEMENT savedPlacement{sizeof(WINDOWPLACEMENT)};
static LONG_PTR savedStyle=0;
static std::vector<HWND> fullscreenHidden;
static bool motion_controls_visible();
static int preview_size(HWND h){RECT r{};GetClientRect(h,&r);return std::min(int(r.right)-(previewFullscreen?0:ui_px(572)),int(r.bottom)-(previewFullscreen?0:ui_px(motion_controls_visible()?332:282)));}
static int preview_width(HWND h){RECT r{};GetClientRect(h,&r);return previewFullscreen?std::max(1,int(r.right)):preview_size(h);}
static int preview_height(HWND h){RECT r{};GetClientRect(h,&r);return previewFullscreen?std::max(1,int(r.bottom)):preview_size(h);}
static int preview_x(HWND h){RECT r{};GetClientRect(h,&r);return previewFullscreen?0:ui_px(564);}
static int preview_y(HWND h){RECT r{};GetClientRect(h,&r);return previewFullscreen?0:ui_px(motion_controls_visible()?260:210);}
static double modelPhase=0;
static HWND arenaEditorWindow{},ringEditorWindow{},ringSizeWindow{};
static mayhem::RingSize ringSize;
static mayhem::RingColours ringSettings;
static std::optional<mayhem::RingAssembly> ringAssembly;
static std::optional<mayhem::ObjModel> ringPreviewModel;
static std::vector<wcw::Image> ringOriginalTextures;
static std::optional<mayhem::RingRgb> ringSmokeColour;
static void clear_ring_preview(){
 if(ringEditorWindow)DestroyWindow(ringEditorWindow);
 if(ringSizeWindow)DestroyWindow(ringSizeWindow);
 ringSize={};
 ringAssembly.reset();ringPreviewModel.reset();ringOriginalTextures.clear();ringSettings={};
}
static mayhem::ArenaLightRig arenaRig;
static mayhem::ArenaLightSettings arenaLighting;
static double arenaClock=0;
static ULONGLONG arenaLast=0;
static std::string arenaLightNote;

static std::string gpuFault;
#ifdef MAYHEM_DIRECT_VULKAN
static std::unique_ptr<mayhem::VulkanP3OPreview> gpu;
#endif
static HWND gpuChild{};
static std::unique_ptr<mayhem::OpenGLP3OPreview> glGpu;
static std::unique_ptr<mayhem::D3D11P3OPreview> dx11Gpu;
static std::unique_ptr<mayhem::D3D12P3OPreview> dx12Gpu;
static constexpr int softwareBackend=4;
static LRESULT CALLBACK gpu_child_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCHITTEST)return HTTRANSPARENT; // parent retains existing camera input
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT p{};BeginPaint(h,&p);EndPaint(h,&p);return 0;}
 return DefWindowProcA(h,m,w,l);
}
static void hide_gpu(){
 gpuActive=false;
 if(gpuChild)ShowWindow(gpuChild,SW_HIDE);
}
static void reset_gpu(){
 hide_gpu();
#ifdef MAYHEM_DIRECT_VULKAN
 gpu.reset();
#endif
 glGpu.reset();dx11Gpu.reset();dx12Gpu.reset();
 if(gpuChild){DestroyWindow(gpuChild);gpuChild=nullptr;}
}
static std::vector<wcw::Image> modelTextureImages;
static std::vector<mayhem::ModelMipChain> modelMipChains;
static mayhem::TextureFilter texture_sampler(){int n=int(SendMessageA(textureFilter,CB_GETCURSEL,0,0));return static_cast<mayhem::TextureFilter>(n==3?1:std::clamp(n,0,2));}
static mayhem::ModelSampling model_sampling(){
 if(SendMessageA(textureFilter,CB_GETCURSEL,0,0)==3)return {mayhem::MipFilter::BlendLevels,1u<<std::clamp(int(SendMessageA(anisoFilter,CB_GETCURSEL,0,0)),0,4)};
 return {static_cast<mayhem::MipFilter>(std::clamp(int(SendMessageA(mipFilter,CB_GETCURSEL,0,0)),0,2)),
  1u<<std::clamp(int(SendMessageA(anisoFilter,CB_GETCURSEL,0,0)),0,4)};
}
static const std::vector<mayhem::ModelMipChain>* model_mips(mayhem::ModelSampling sampling){
 if(sampling.mip==mayhem::MipFilter::Off)return nullptr;
 if(modelMipChains.size()!=modelTextureImages.size())modelMipChains=mayhem::makeModelMipChains(modelTextureImages);
 return &modelMipChains;
}
static std::string model_sampling_label(mayhem::ModelSampling s){
 return std::string("Mipmaps: ")+(s.mip==mayhem::MipFilter::Off?"Off":s.mip==mayhem::MipFilter::NearestLevel?"Nearest level":"Blend levels")+" | Anisotropic: "+(s.anisotropy==1?"Off":std::to_string(s.anisotropy)+"x");
}
static std::vector<HWND> spriteControls,modelControls;
static mayhem::P3OCamera modelCamera{};
static HWND cameraGuide; static UINT cameraDrag=0; static POINT cameraLast{}; static bool cameraFocus=false;
static std::string modelReport;
static HWND motionBank{},motionClip{},motionPlay{},motionPrev{},motionNext{},motionRoot{},motionCategory{},motionPair{},motionType{},motionParticipants{},motionOpponents{},motionSearch{},motionSearchLabel{};
static std::vector<const mayhem::PmcVisualName*> motionVisualNames;
static Bytes motionData;
static std::vector<BigEntry> motionBanks;
static bool motionCatalogLoaded=false,motionPlaying=false;
static mayhem::PmcProfile motionProfile{};
static mayhem::PmcDirectory motionDirectory;
static mayhem::PmcMetadataTable motionMetadata;
static mayhem::PmcRosterRoles motionRoles;
static std::optional<mayhem::PmcContextRules> motionContextRules;
static mayhem::PmcTitles motionTitles;
static mayhem::PmcRosterTitles motionRosterTitles;
static bool motion_controls_visible(){return motionType&&IsWindowVisible(motionType);}
static std::vector<size_t> motionVisibleEntries;
static std::optional<mayhem::PmcClip> activeMotion,pairedMotion,rosterIdleAlternate;
static bool verifiedPrototypeIdleCycle=false;
static std::optional<mayhem::PmoClip> activePropMotion;
static std::optional<mayhem::ObjModel> motionPropModel;
static std::vector<mayhem::PmoEntry> motionPropRows;
static std::optional<BigEntry> motionPropBank;
static std::optional<std::array<unsigned,14>> motionPropSlots;
static bool motionNativePropLink=false;
static char motionStandalone=0;
static size_t motionBaseTextureCount=0,motionPrimaryPropCount=0;
static std::array<mayhem::PmcSceneSlot,mayhem::pmcAdditionalSlots> sceneSlots=mayhem::pmcSceneDefaults();
static bool sceneAutoFirst=true,sceneDirty=true;
static bool sceneAuthoredPair=true,scenePairAlignedLast=false;
static size_t sceneVisibleCount=0,sceneAutoCount=0,sceneStaticCount=0,sceneUniquePoses=0;
static unsigned motionDuration=1;
static std::string sceneNote,scenePlaybackReport;
struct SceneAsset {
 mayhem::ObjModel raw,bind;Bytes bytes;size_t joints{};
 std::vector<wcw::Image> textures;
};
static std::map<std::string,SceneAsset> sceneAssets;
static std::unique_ptr<ResourceNode> sceneCawArchive;
static std::vector<ResourceNode> sceneCawPreviews;
static std::map<std::string,HTREEITEM> sceneCawItems;
static SceneAsset& scene_asset(const std::string& name);
static void populate_caw_previews();
static bool sceneCawChecked=false;
static std::map<std::string,mayhem::PmcDirectory> sceneDirectories;
static std::map<std::pair<std::string,size_t>,std::shared_ptr<const mayhem::PmcClip>> sceneClips;
static std::map<std::string,mayhem::PmcSceneMaterialRange> sceneTextureSlots;
static mayhem::GpuP3OMaterialCache sceneMaterialCache;
static void invalidate_scene(){scenePairAlignedLast=false;scenePlaybackReport.clear();sceneDirty=true;sceneTextureSlots.clear();sceneMaterialCache.clear();}
static bool scenePrimaryMirror=false;
static void reset_scene(){sceneAuthoredPair=true;scenePrimaryMirror=false;sceneSlots=mayhem::pmcSceneDefaults();sceneAutoFirst=true;sceneAssets.clear();sceneCawPreviews.clear();sceneCawItems.clear();sceneCawArchive.reset();sceneCawChecked=false;sceneDirectories.clear();sceneClips.clear();invalidate_scene();}

static std::string motionPropName;
static bool motion_model_available();
static void clear_motion_prop(){
 activePropMotion.reset();motionPropModel.reset();motionPropName.clear();motionNativePropLink=false;motionPrimaryPropCount=0;motionDuration=1;invalidate_scene();
 if(modelTextureImages.size()>motionBaseTextureCount){modelTextureImages.resize(motionBaseTextureCount);modelMipChains.clear();}
}
static std::optional<mayhem::ObjModel> bindModel,localModel,displayModel;
static bool motion_model_available(){return bindModel&&(bindModel->skeletalPose||motionStandalone);}
static size_t motionJointOffset=0;
static unsigned motionTick=0,motionStartTick=0;
static ULONGLONG motionStarted=0;
static std::string motionProfileNote,motionError;
static unsigned primary_motion_span(){
 return activeMotion?activeMotion->duration+(rosterIdleAlternate?rosterIdleAlternate->duration:0):1;
}
static const mayhem::PmcClip* primary_motion_sample(unsigned& tick){
 if(!activeMotion)return nullptr;
 if(rosterIdleAlternate){
  auto phase=mayhem::pmcPrototypeIdleSample(tick,activeMotion->duration,rosterIdleAlternate->duration);
  tick=phase.tick;return phase.id==1?&*activeMotion:&*rosterIdleAlternate;
 }
 tick=mayhem::pmcHoldTick(tick,activeMotion->duration);return &*activeMotion;
}

static void stop_motion(){
 if(win)KillTimer(win,3);motionPlaying=false;
 if(motionPlay)SetWindowTextA(motionPlay,"Play PMC");
}
static void start_motion(){
 if(motionDuration<=1)return;
 motionStarted=GetTickCount64();motionStartTick=motionTick;motionPlaying=true;
 SetWindowTextA(motionPlay,"Pause PMC");if(!SetTimer(win,3,10,nullptr))stop_motion();
}
static void motion_buttons(){
 const bool ready=activeMotion.has_value();
 for(auto h:{motionPlay,motionPrev,motionNext})if(h)EnableWindow(h,motionDuration>1);
 if(motionRoot)EnableWindow(motionRoot,ready&&!motionStandalone);
 if(motionOpponents)EnableWindow(motionOpponents,bindModel&&bindModel->skeletalPose&&!motionStandalone);
 if(motionPair){SetWindowTextA(motionPair,activePropMotion&&!motionStandalone?"Show prop":"Compare pair");
  bool explicitScene=mayhem::pmcImplicitResponse(sceneSlots[0],sceneAutoFirst)||std::any_of(sceneSlots.begin(),sceneSlots.end(),[](const auto& s){return !s.model.empty()&&s.visible;});
  EnableWindow(motionPair,ready&&!motionStandalone&&(motionPropModel||(!explicitScene&&pairedMotion)));}
}
static void show_motion_controls(bool show){
 if(previewFullscreen)return;
 for(auto h:{motionBank,motionClip,motionPlay,motionPrev,motionNext,motionRoot,motionCategory,motionPair,motionType,motionParticipants,motionOpponents,motionSearch,motionSearchLabel})if(h)ShowWindow(h,show?SW_SHOW:SW_HIDE);
}
static void reset_motion_selection(){
 stop_motion();activeMotion.reset();pairedMotion.reset();rosterIdleAlternate.reset();motionDirectory={};motionVisibleEntries.clear();motionError.clear();
 clear_motion_prop();motionStandalone=0;motionBaseTextureCount=0;
 sceneVisibleCount=sceneAutoCount=sceneStaticCount=sceneUniquePoses=0;sceneNote.clear();scenePlaybackReport.clear();scenePairAlignedLast=false;
 motionTick=0;motionStartTick=0;bindModel.reset();localModel.reset();displayModel.reset();motionJointOffset=0;
 if(motionBank)SendMessageA(motionBank,CB_RESETCONTENT,0,0);
 if(motionClip)SendMessageA(motionClip,CB_RESETCONTENT,0,0);
 if(motionCategory){SendMessageA(motionCategory,CB_SETCURSEL,0,0);EnableWindow(motionCategory,FALSE);}
 if(motionType){SendMessageA(motionType,CB_SETCURSEL,0,0);EnableWindow(motionType,FALSE);}
 if(motionParticipants){SendMessageA(motionParticipants,CB_SETCURSEL,0,0);EnableWindow(motionParticipants,FALSE);}
 if(motionRoot)SendMessageA(motionRoot,BM_SETCHECK,BST_UNCHECKED,0);
 if(motionPair)SendMessageA(motionPair,BM_SETCHECK,BST_UNCHECKED,0);
 motion_buttons();show_motion_controls(false);
}
static void reset_motion_catalog(){
 reset_scene();
 motionPropBank.reset();motionPropSlots.reset();motionPropRows.clear();motionData.clear();motionBanks.clear();motionMetadata.clear();motionRoles.clear();motionContextRules.reset();motionTitles.clear();motionRosterTitles.clear();motionCatalogLoaded=false;verifiedPrototypeIdleCycle=false;motionProfile={};motionProfileNote.clear();
}

static bool is_model_name(const std::string& name){return mayhem::p3o_name(name)||caw_composition_recipe(name)!=nullptr;}
static void show_model_controls(bool show){
 if(previewFullscreen)return;
 for(auto h:spriteControls)ShowWindow(h,show?SW_HIDE:SW_SHOW);
 for(auto h:modelControls)ShowWindow(h,show?SW_SHOW:SW_HIDE);
 if(modelObj)EnableWindow(modelObj,show);
 if(keyToggle)ShowWindow(keyToggle,show?SW_HIDE:SW_SHOW);
}
static void palette_controls(bool show){
 if(previewFullscreen)return;
 for(auto h:{paletteIndex,paletteTim,paletteCompare})if(h)ShowWindow(h,show?SW_SHOW:SW_HIDE);
 if(show)for(auto h:spriteControls)ShowWindow(h,SW_HIDE);
 if(filter)EnableWindow(filter,!show);if(keyToggle)EnableWindow(keyToggle,!show);
}
static bool selected_asf(const ResourceNode* n){return n&&mayhem::asf_extension(n->name);}
static void show_asf_controls(bool show){
 if(previewFullscreen)return;
 if(show)for(auto h:spriteControls)ShowWindow(h,SW_HIDE);
 for(auto h:{asfPlayButton,asfStopButton})if(h)ShowWindow(h,show?SW_SHOW:SW_HIDE);
 if(asfExportButton)ShowWindow(asfExportButton,show?SW_SHOW:SW_HIDE);
 if(asfStopButton)EnableWindow(asfStopButton,show&&asfPlayer.loaded());
}
static void update_asf_status(){
 if(!selected_asf(selected))return;
 if(asfPlayButton)SetWindowTextA(asfPlayButton,asfPlayer.playing()?"Pause ASF":"Play ASF");
 if(asfStopButton)EnableWindow(asfStopButton,asfPlayer.loaded());
 if(!asfPlayer.loaded())return;
 auto fmt=asfPlayer.format();
 auto timestamp=[](unsigned ms){char out[32]{};std::snprintf(out,sizeof(out),"%02u:%02u",ms/60000,(ms/1000)%60);return std::string(out);};
 auto text=timestamp(asfPlayer.position_ms())+" / "+timestamp(asfPlayer.length_ms())+
    " | "+std::to_string(fmt.sampleRate)+" Hz | "+std::to_string(fmt.channels)+" channels | "+std::to_string(fmt.bits)+"-bit decoded PCM";
 SetWindowTextA(frameLabel,text.c_str());
}
static void info(const std::string& s){SetWindowTextA(status,s.c_str());}
static void error(const std::exception& e){info(e.what());if(externalSmoke){externalSmokeError=e.what();return;}MessageBoxA(win,e.what(),"Asset browser",MB_OK|MB_ICONERROR);}
static void redraw_preview(){RECT r{};GetClientRect(win,&r);if(!previewFullscreen){r.left=ui_px(564);r.top=ui_px(132);r.bottom=std::max(r.top,r.bottom-ui_px(36));}InvalidateRect(win,&r,FALSE);}
static void clear_preview(){clear_ring_preview();for(auto h:{musicResearchSearch,musicResearchText})if(h)ShowWindow(h,SW_HIDE);asfPlayer.close();if(win)KillTimer(win,8);show_asf_controls(false);KillTimer(win,7);if(arenaEditorWindow)DestroyWindow(arenaEditorWindow);arenaLighting={};arenaRig={};arenaLightNote.clear();arenaLast=0;arenaClock=0;hide_gpu();hide_diagnostics();KillTimer(win,2);reset_motion_selection();selected=nullptr;image={};bgra.clear();modelReport.clear();modelCamera={};modelTextureImages.clear();modelMipChains.clear();show_model_controls(false);palette_controls(false);redraw_preview();}
static std::map<std::string,std::string> roster_names;
static std::map<std::string,std::string> model_textures;
static std::map<std::string,std::string> linked_identities;
static std::map<std::string,std::string> verified_asset_identities;
static std::map<unsigned,std::string> roster_row_codes, model_slot_names;
static std::map<std::string,std::string> native_model_banks;
static bool verified_caw_labels=false;
static std::string lower_asset(std::string s){for(auto& c:s)if(c>='A'&&c<='Z')c=char(c-'A'+'a');return s;}
static void load_model_links(){
 model_textures.clear();linked_identities.clear();model_slot_names.clear();
 try{
 auto data=disc->read("FILESYS.BIG");auto b=std::span<const std::uint8_t>(data);
 for(const auto& e:big_entries(b,true)){
 if(lower_asset(e.name)!="linkinfo.pln")continue;
 auto p=b.subspan(e.offset,e.size);if(p.size()<2304||tex_le(p,0,4)!=2304)continue;
 auto name=[&](std::size_t off){std::string v;if(off<2304||off>=p.size())return v;while(off<p.size()&&p[off]>=32&&p[off]<127&&v.size()<128)v+=char(p[off++]);if(off>=p.size()||p[off]!=0)return std::string{};return v;};
 for(std::size_t i=0;i<192;++i){auto m=name(tex_le(p,i*12,4)),t=name(tex_le(p,i*12+8,4));if(!m.empty())model_slot_names[static_cast<unsigned>(i)]=lower_asset(m);if(!m.empty()&&tex_le(p,i*12+4,4)!=0&&lower_asset(t).ends_with(".ptl"))model_textures[lower_asset(m)]=t;}
 }
 }catch(const std::exception&){}
}
static std::string roster_diagnostic;
static void load_roster_names(){
 roster_diagnostic="wrestler.pch not found";
 roster_names.clear();roster_row_codes.clear();
 try{
 auto data=disc->read("DATA.BIG");
 auto b=std::span<const std::uint8_t>(data);
 auto entries=big_entries(b,true);
 for(bool primary_pass:{true,false})for(const auto& e:entries){
 auto name=e.name;for(auto& c:name)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
 if(name!="wrestler.pch"&&name!="tom.pch")continue;
 const bool primary=name=="wrestler.pch";
 if(primary!=primary_pass)continue;
 auto p=b.subspan(e.offset,e.size);
 if(p.size()<16)throw std::runtime_error("Short PCH header");
 if(tex_le(p,0,4)!=0x5248434b)throw std::runtime_error("PCH signature mismatch");
 // Both retail and prototype report zero at +0x0C; use the documented record layout.
 const std::size_t stride=tex_le(p,8,4);
 if(stride!=508)throw std::runtime_error("Unsupported PCH stride");
 if(primary)roster_diagnostic="PCH count "+std::to_string(tex_le(p,4,4));
 auto count=tex_le(p,4,4);
 if(count>(p.size()-16)/stride)throw std::runtime_error("PCH count exceeds file");
 auto base=16+std::size_t(count)*stride;
 unsigned bad_offset=0,bad_name=0,bad_code=0;
 std::ostringstream dump;
 dump<<"PCH roster diagnostic: "<<name<<"\r\n";
 for(unsigned i=0;i<count;++i){
 auto row=16+std::size_t(i)*stride;
 dump<<"Row "<<i<<" ";for(std::size_t j=0;j<stride;++j)dump<<std::hex<<std::setw(2)<<std::setfill('0')<<unsigned(p[row+j]);dump<<std::dec<<"\r\n";
 auto off=tex_le(p,row,4);
 if(off>=p.size()-base){++bad_offset;continue;}
 auto start=base+off,end=start;
 while(end<p.size()&&p[end]>=32&&p[end]<127&&end-start<128)++end;
 if(end==start||end==p.size()||p[end]!=0){++bad_name;continue;}
 std::string key;
 for(unsigned j=0;j<2;++j){auto c=char(p[row+0x1f4+j]);if(c>='A'&&c<='Z')c=char(c-'A'+'a');if(c<'a'||c>'z')break;key+=c;}
 if(key.size()!=2){++bad_code;continue;}
 if(primary)roster_row_codes[i]=key;
 std::string label(p.begin()+start,p.begin()+end);
 // Preserve the disc's display name while expanding confirmed ring-name aliases.
 if(key=="aa"&&lower_asset(label)=="double a")label="Arn Anderson ("+label+")";
 dump<<"Code "<<key<<" | ";for(unsigned field:{0u,4u,8u}){auto o=tex_le(p,row+field,4);if(o<p.size()-base){auto x=base+o,y=x;while(y<p.size()&&p[y]>=32&&p[y]<127&&y-x<128)++y;if(y<p.size()&&p[y]==0)dump<<std::string(p.begin()+x,p.begin()+y);}dump<<" | ";}dump<<"\r\n";
 if(lower_asset(label)=="default")continue;
 if(!primary&&roster_names.count(key))continue;
 auto& value=roster_names[key];
 if(value.empty())value=label;else if(value!=label)value+=" / "+label;
 }
 {auto path=std::filesystem::temp_directory_path()/(primary?"wcw-mayhem-roster-diagnostic.txt":"wcw-mayhem-tom-diagnostic.txt");std::ofstream out(path);out<<dump.str();}
 if(primary)roster_diagnostic+=" | Offset/name/code rejects: "+std::to_string(bad_offset)+"/"+std::to_string(bad_name)+"/"+std::to_string(bad_code)+" | First offset: "+std::to_string(tex_le(p,16,4))+" | Header +8: "+std::to_string(tex_le(p,8,4))+" | Code bytes: "+std::to_string(tex_le(p,16+0x1f4,1))+","+std::to_string(tex_le(p,16+0x1f5,1))+","+std::to_string(tex_le(p,16+0x1f6,1))+","+std::to_string(tex_le(p,16+0x1f7,1));
 }
 }catch(const std::exception& e){roster_diagnostic=e.what();}
}
// Central display-only identity aliases. Match confirmed names, not arbitrary filenames.
// Keep variant qualifiers and shared ownership; never infer a wrestler from an unknown resource.
// Public ring-name/real-name reference: smackdownzone.co.uk/info-real-names-wcw-past.php
// WCW roster: wcwsite.com/video-games/wcw-mayhem
static std::string expand_wrestler_identity(const std::string& label){
 static const std::pair<const char*,const char*> identities[]={
  {"Alex Wright|Das Wunderkind|Berlyn","Das Wunderkind|Berlyn|Alexander Wright"},
  {"Bret Hart|Hitman|Bret Hitman Hart","Hitman|Bret Hart"},
  {"Billy Kidman|Kidman","Billy Kidman|Peter Gruner"},
  {"Booker T","Booker T|Booker Huffman"},
  {"Chris Benoit","The Crippler|Chris Benoit"},
  {"Chavo Guerrero Jr.|Chavo Guerrero, Jr.|Chavo Guerrero","Chavo Guerrero Jr.|Salvador Guerrero IV"},
  {"Curt Hennig|Mr. Perfect","Mr. Perfect|Curt Hennig"},
  {"Chris Jericho","Lionheart|Chris Irvine"},
  {"Disco Inferno","Disco Inferno|Glenn Gilbertti"},
  {"Dean Malenko","The Man of 1,000 Holds|Dean Simon"},
  {"Diamond Dallas Page|DDP","Diamond Dallas Page|DDP|Page Joseph Falkinburg Jr."},
  {"Eddy Guerrero|Eddie Guerrero","Eddy Guerrero|Eddie Guerrero|Eduardo Guerrero"},
  {"Goldberg|Bill Goldberg","Bill Goldberg"},
  {"Hollywood Hogan|Hulk Hogan","Hollywood Hogan|Hulk Hogan|Terry Bollea"},
  {"Juventud Guerrera","The Juice|Eduardo Gonzalez"},
  {"Chris Kanyon|Kanyon","Chris Kanyon|Christopher Klucsarits"},
  {"Kevin Nash","Big Sexy|Kevin Nash"},
  {"Konnan","Konnan|K-Dogg|Charles Ashenoff"},
  {"Kaz Hayashi","Kaz Hayashi|Kazuhiro Hayashi"},
  {"Lex Luger","The Total Package|Lawrence Pfohl"},
  {"Lizmark Jr.|Lizmark, Jr.","Lizmark Jr."},
  {"La Parka","La Parka|Adolfo Tapia"},
  {"Buff Bagwell|Marcus Bagwell","Buff Bagwell|Marcus Bagwell"},
  {"Randy Savage|Macho Man","Macho Man|Randy Poffo"},
  {"Psychosis|Psicosis","Psychosis|Psicosis|Dionicio Castellanos"},
  {"Raven","Raven|Scott Levy"},
  {"Rey Mysterio Jr.|Rey Mysterio, Jr.|Rey Mysterio","Rey Mysterio Jr.|Oscar Gutierrez"},
  {"Rick Steiner","The Dog-Faced Gremlin|Robert Rechsteiner"},
  {"Perry Saturn|Saturn","Perry Saturn|Perry Satullo"},
  {"Scott Hall","The Bad Guy|Scott Hall"},
  {"Steve McMichael|Mongo","Steve McMichael|Mongo"},
  {"Scott Norton","Flash|Scott Norton"},
  {"Stevie Ray","Stevie Ray|Lash Huffman"},
  {"Scott Steiner|Big Poppa Pump","Scott Steiner|Big Poppa Pump|Scott Rechsteiner"},
  {"Sting|Crow Sting|Wolfpac Sting","Sting|The Stinger|Steve Borden"},
  {"Arn Anderson|Double A","Arn Anderson|Double A|Martin Lunde"},
  {"Bam Bam Bigelow","The Beast from the East|Scott Bigelow"},
  {"Bobby Eaton|Beautiful Bobby","Beautiful Bobby|Bobby Eaton"},
  {"Bobby Blaze","Bobby Blaze|Robert Smedley"},
  {"Doug Dellinger","Doug Dellinger"},
  {"Jimmy Hart","The Mouth of the South|Jimmy Hart"},
  {"Lash LeRoux","Lash LeRoux|Mark LeRoux"},
  {"Mean Gene Okerlund|Mean Gene|Gene Okerlund","Mean Gene Okerlund|Gene Okerlund"},
  {"Ric Flair","The Nature Boy|Richard Fliehr"},
  {"SARGE|Sgt. Buddy Lee Parker|Buddy Lee Parker|DeWayne Bruce","SARGE|Sgt. Buddy Lee Parker|DeWayne Bruce"},
  {"Sonny Onoo","Sonny Onoo|Kazuo Onoo"},
  {"Wrath","Wrath|Bryan Clark"},
  {"Ernest Miller|The Cat|Cat","The Cat|Ernest Miller"},
  {"Prince Iaukea","Prince Iaukea|Michael Hayner"},
  {"Eric Bischoff","Easy E|Eric Bischoff"},
  {"Bobby Duncum Jr.|Bobby Duncum, Jr.","Bobby Duncum Jr.|Robert Duncum Jr."},
  {"Barry Windham","Barry Windham"},
  {"Horace Hogan|Horace","Horace Hogan|Michael Bollea"},
  {"Norman Smiley","Norman Smiley|Black Magic"},
  {"Kenny Kaos|Kaos","Kenny Kaos|Kenneth Stasiowski"},
  {"Meng","Meng|Haku|Tonga Fifita"},
  {"Tokyo Magnum|Magnum Tokyo","Tokyo Magnum|Magnum Tokyo|Katsumasa Kuroki"},
 };
 auto split=[](const std::string& s,char delim){
  std::vector<std::string> parts;std::size_t start=0;
  for(;;){auto end=s.find(delim,start);parts.push_back(s.substr(start,end==std::string::npos?end:end-start));if(end==std::string::npos)break;start=end+1;}
  return parts;
 };
 auto one=[&](const std::string& original){
  const std::string prefix="Shared texture link: ";
  auto name=original.rfind(prefix,0)==0?original.substr(prefix.size()):original;
  auto normalize=[](std::string value){value=lower_asset(value);value.erase(std::remove_if(value.begin(),value.end(),[](char c){return c=='.'||c==','||c=='"';}),value.end());return value;};
  auto base=normalize(name.substr(0,name.find(" (")));
  for(const auto& [keys,aliases]:identities){
   auto alternatives=split(keys,'|');
   if(std::none_of(alternatives.begin(),alternatives.end(),[&](const auto& value){return normalize(value)==base;}))continue;
   std::string extra,existing=lower_asset(name);
   for(const auto& alias:split(aliases,'|')){
    auto needle=lower_asset(alias);bool present=false;
    auto word=[](char ch){return (ch>='a'&&ch<='z')||(ch>='0'&&ch<='9');};
    for(auto pos=existing.find(needle);pos!=std::string::npos;pos=existing.find(needle,pos+1)){
     if((pos==0||!word(existing[pos-1]))&&(pos+needle.size()==existing.size()||!word(existing[pos+needle.size()]))){present=true;break;}
    }
    if(!present){if(!extra.empty())extra+=" / ";extra+=alias;}
   }
   if(extra.empty())return original;
   if(!original.empty()&&original.back()==')'&&original.find(" (")!=std::string::npos)return original.substr(0,original.size()-1)+" / "+extra+")";
   return original+" ("+extra+")";
  }
  return original;
 };
 std::string result;std::size_t start=0;unsigned depth=0;
 for(std::size_t i=0;i<label.size();++i){
  if(label[i]=='(')++depth;else if(label[i]==')'&&depth)--depth;
  if(!depth&&label.compare(i,3," / ")==0){result+=one(label.substr(start,i-start))+" / ";i+=2;start=i+1;}
 }
 return result+one(label.substr(start));
}
// Confirmed ring-name expansions, keyed by PCH identity, not model ordinal.
static std::string roster_display_raw(const std::string& key,const std::string& label){
 if(lower_asset(label)=="sarge"||lower_asset(label)=="sgt. buddy lee parker")return "SARGE (Sgt. Buddy Lee Parker)";
 // Both Eddy and Eddie are authentic ring-name spellings; preserve the disc spelling first.
 if(key=="eg"){auto original=lower_asset(label);if(original=="eddy guerrero")return label+" (Eddie Guerrero)";if(original=="eddie guerrero")return label+" (Eddy Guerrero)";}
 static const std::map<std::string,std::string> full={
 {"be","Bobby Eaton"},{"bd","Bobby Duncum Jr."},{"lx","Lash LeRoux"},{"ho","Horace Hogan"},{"em","Ernest Miller"},{"ka","Chris Kanyon"},{"mg","Gene Okerlund"},{"wr","Wrath"},{"aa","Arn Anderson"},{"bb","Bam Bam Bigelow"},{"bt","Booker T"},{"bh","Bret Hart"},{"mb","Buff Bagwell"},{"cg","Chavo Guerrero Jr."},{"cb","Chris Benoit"},{"cj","Chris Jericho"},{"ch","Curt Hennig"},{"dm","Dean Malenko"},{"dp","Diamond Dallas Page"},{"di","Disco Inferno"},{"eg","Eddie Guerrero"},{"go","Goldberg"},{"hh","Hulk Hogan"},{"jg","Juventud Guerrera"},{"kn","Kevin Nash"},{"bk","Billy Kidman"},{"ko","Konnan"},{"ll","Lex Luger"},{"ps","Psychosis"},{"mm","Randy Savage"},{"ra","Raven"},{"rm","Rey Mysterio Jr."},{"rf","Ric Flair"},{"sa","Perry Saturn"},{"sh","Scott Hall"},{"ss","Scott Steiner"},{"sm","Steve McMichael"}};
 auto it=full.find(key);if(it==full.end())return label;
 if(label.empty()||lower_asset(label)=="default"||lower_asset(label)==lower_asset(it->second))return it->second;
 if(label.rfind(it->second+" (",0)==0)return label;
 return it->second+" ("+label+")";
}
static std::string roster_display(const std::string& key,const std::string& label){return expand_wrestler_identity(roster_display_raw(key,label));}
static std::string pmc_bank_label(const std::string& name){
 auto stem=mayhem::pmcBankStem(name);
 auto association=mayhem::pmcBankAssociation(name);
 if(association=="retail wrestler bank"){
  auto code=stem.substr(0,2);
  auto it=roster_names.find(code);
  auto label=roster_display(code,it==roster_names.end()?std::string{}:it->second);
  if(!label.empty())return label;
 }
 if(disc&&disc->prototype&&association=="not in retail wrestler loader table")return "Legacy bank; prototype assignment unverified";
 return association.empty()?"Unassociated PMC bank":association;
}
// Retail PS1 canvas artwork identified from ring_canvas.png in the repository.
// mat16 is generic WCW branding, reused by the verified Mayhem restoration;
// both mat0 and mat17 show the Classic Nitro branding (distinct packages).
static std::string ring_canvas_arena(const std::string& stem){
 static const std::map<std::string,std::string> canvases={
  {"mat0","Classic Nitro"},{"mat1","Monday Nitro"},{"mat2","Thursday Thunder"},
  {"mat3","Saturday Night"},{"mat4","Souled Out"},{"mat5","SuperBrawl"},
  {"mat6","Uncensored"},{"mat7","Spring Stampede"},{"mat8","Slamboree"},
  {"mat9","Great American Bash"},{"mat10","Bash at the Beach"},{"mat11","Road Wild"},
  {"mat12","Fall Brawl"},{"mat13","Halloween Havoc"},{"mat14","World War III"},
  {"mat15","Starrcade"},{"mat16","Mayhem"},{"mat17","Classic Nitro"}
 };
 auto it=canvases.find(stem);return it==canvases.end()?std::string{}:it->second;
}
static std::string environment_identity(const std::string& stem){
 // Disc-indexed environment model names; suffix semantics remain unverified.
 static const std::map<std::string,std::string> environment={
 {"ambash","Great American Bash arena resource"},
 {"ambashfx","Great American Bash arena resource"},
 {"ambashh","Great American Bash arena resource"},
 {"ambashl","Great American Bash arena resource"},
 {"ambashb","Great American Bash arena resource"},
 {"bbeachfx","Bash at the Beach arena resource"},
 {"bshbeach","Bash at the Beach arena resource"},
 {"bshbeacl","Bash at the Beach arena resource"},
 {"bshbeacb","Bash at the Beach arena resource"},
 {"fallbrah","Fall Brawl arena resource"},
 {"fallbral","Fall Brawl arena resource"},
 {"fallbrfx","Fall Brawl arena resource"},
 {"fallbrab","Fall Brawl arena resource"},
 {"hallowfx","Halloween Havoc arena resource"},
 {"haloweeh","Halloween Havoc arena resource"},
 {"haloweel","Halloween Havoc arena resource"},
 {"haloween","Halloween Havoc arena resource"},
 {"haloweeb","Halloween Havoc arena resource"},
 {"mayhem","Mayhem arena resource"},
 {"mayhemh","Mayhem arena resource"},
 {"mayheml","Mayhem arena resource"},
 {"mayhemb","Mayhem arena resource"},
 {"nitro","Classic Nitro arena resource"},
 {"nitrofx","Classic Nitro arena resource"},
 {"nitroh","Classic Nitro arena resource"},
 {"nitrol","Classic Nitro arena resource"},
 {"nitrob","Classic Nitro arena resource"},
 {"nnitro","Monday Nitro arena resource"},
 {"nnitrofx","Monday Nitro arena resource"},
 {"nnitroh","Monday Nitro arena resource"},
 {"nnitrol","Monday Nitro arena resource"},
 {"nnitrob","Monday Nitro arena resource"},
 {"roadwdfx","Road Wild arena resource"},
 {"roadwilh","Road Wild arena resource"},
 {"roadwill","Road Wild arena resource"},
 {"roadwilb","Road Wild arena resource"},
 {"sat","Saturday Night arena resource"},
 {"saturdah","Saturday Night arena resource"},
 {"saturdal","Saturday Night arena resource"},
 {"saturday","Saturday Night arena resource"},
 {"saturdfx","Saturday Night arena resource"},
 {"saturdab","Saturday Night arena resource"},
 {"slambore","Slamboree arena resource"},
 {"slamborh","Slamboree arena resource"},
 {"slamborl","Slamboree arena resource"},
 {"slmbrefx","Slamboree arena resource"},
 {"slamborb","Slamboree arena resource"},
 {"souledfx","Souled Out arena resource"},
 {"souledoh","Souled Out arena resource"},
 {"souledol","Souled Out arena resource"},
 {"souledob","Souled Out arena resource"},
 {"sprbrlfx","SuperBrawl arena resource"},
 {"suprbrwh","SuperBrawl arena resource"},
 {"suprbrwl","SuperBrawl arena resource"},
 {"suprbrwb","SuperBrawl arena resource"},
 {"stampdfx","Spring Stampede arena resource"},
 {"stampede","Spring Stampede arena resource"},
 {"stampedh","Spring Stampede arena resource"},
 {"stampedl","Spring Stampede arena resource"},
 {"stampedb","Spring Stampede arena resource"},
 {"starcade","Starrcade arena resource"},
 {"starcadh","Starrcade arena resource"},
 {"starcadl","Starrcade arena resource"},
 {"starcafx","Starrcade arena resource"},
 {"starrcade","Starrcade arena resource"},
 {"starcadb","Starrcade arena resource"},
 {"thnderfx","Thunder arena resource"},
 {"thunder","Thunder arena resource"},
 {"thunderh","Thunder arena resource"},
 {"thunderl","Thunder arena resource"},
 {"thunderb","Thunder arena resource"},
 {"uncensfx","Uncensored arena resource"},
 {"uncensrd","Uncensored arena resource"},
 {"uncensrh","Uncensored arena resource"},
 {"uncensrl","Uncensored arena resource"},
 {"uncensrb","Uncensored arena resource"},
 {"ww3fx","World War III arena resource"},
 {"ww3h","World War III arena resource"},
 {"ww3l","World War III arena resource"},
 {"ww3b","World War III arena resource"},
 {"bathroom","Bathroom"},
 {"boilroom","Boiler room"},
 {"dcarpark","Car Park (Day)"},
 {"ncarprk","Car Park (Night)"},
 {"dyoffice","Office (Day)"},
 {"ntoffice","Office (Night)"},
 {"tkoffice","Ticket Office"},
 {"firstaid","First aid room"},
 {"loading","Loading area"},
 {"locker","Locker room"},
 {"mediarm","Media room"},
 {"storage","Storage room"},
 {"lastroom","Room (lastroom)"},
 {"secret","Secret room"},
 {"bat","Baseball bat"},
 {"bat2","Baseball bat variant"},
 {"cane","Cane"},
 {"chair","Chair"},
 {"crutch","Crutch"},
 {"fry_pan","Frying pan"},
 {"guitar","Guitar"},
 {"ladder","Ladder"},
 {"mailbox","Mailbox"},
 {"sink","Sink"},
 {"stopsign","Stop sign"},
 {"trashcan","Trash can"},
 {"grate","Grate"},
 {"pipe","Pipe"},
 {"table","Table"},
 {"tazer","Taser"},
 {"tt_belt","Tag team belt"},
 {"ring","Wrestling ring"},
 {"ringpsx","Wrestling ring (PSX)"},
 {"ringhigh","Wrestling ring (high variant)"},
 {"cage","Steel cage"},
 {"entrance","Entrance geometry"},
 {"shadow","Shadow geometry"},
 {"sphere","Sphere geometry"},
 {"noaccess","No-access geometry"},
 {"fencehi","Fence (high variant)"},
 {"arena1","Generic arena variant 1"},
 {"stadium1","Stadium variant 1"},
 {"tbuckle1","Turnbuckle 1"},
 {"arena2","Generic arena variant 2"},
 {"stadium2","Stadium variant 2"},
 {"tbuckle2","Turnbuckle 2"},
 {"arena3","Generic arena variant 3"},
 {"stadium3","Stadium variant 3"},
 {"tbuckle3","Turnbuckle 3"},
 {"arena4","Generic arena variant 4"},
 {"stadium4","Stadium variant 4"},
 {"tbuckle4","Turnbuckle 4"},
 {"arena","Generic arena"},
 {"fence","Fence"},
 {"fence1","Fence variant 1"},
 {"fence2","Fence variant 2"},
 {"fence3","Fence variant 3"},
 {"fence4","Fence variant 4"},
 {"fence5","Fence variant 5"},
 {"fence6","Fence variant 6"}
 };
 auto env=environment.find(stem);return env==environment.end()?std::string{}:env->second;
}
// Confirmed Mayhem resource identities; shared assets retain their original names.
static std::string asset_identity_raw(const std::string& name,bool caw_context){
 if(auto* r=caw_composition_recipe(name)){
  auto label=std::string(r->key);if(label=="super-calo")label="Super Calo";for(auto& c:label)if(c>='a'&&c<='z')c=char(c-'a'+'A');
  auto v=*caw_variant(name);
  return "CAW "+label+" ("+std::string(caw_body_names[v.body])+", "+std::string(caw_hair_names[v.hair])+(caw_is_reconstructed(name)?", provisional, CLUT "+std::to_string(v.palette):"")+(disc&&disc->prototype?", retail-reference)":", composed)");
 }
 auto hud_stem=lower_asset(std::filesystem::path(name).stem().string());
 if(hud_stem=="hud"||hud_stem.rfind("hud_",0)==0)return "HUD (Heads-Up Display)";
 if(lower_asset(std::filesystem::path(name).filename().string())=="cb1.psh")return "Chris Benoit";
 // Shared retail/prototype portrait mapping from supplied Mayhem-portrait-mapping.csv.
 static const std::map<std::string,std::string> portraits={
 {"port0000.tim","Alex Wright"},
 {"port0002.tim","Bret Hart"},
 {"port0003.tim","Billy Kidman"},
 {"port0005.tim","Booker T"},
 {"port0006.tim","Chris Benoit"},
 {"port0007.tim","Chavo Guerrero Jr."},
 {"port0008.tim","Curt Hennig"},
 {"port0009.tim","Chris Jericho"},
 {"port0010.tim","Disco Inferno"},
 {"port0011.tim","Dean Malenko"},
 {"port0012.tim","Diamond Dallas Page"},
 {"port0013.tim","Eddy Guerrero (Eddie Guerrero)"},
 {"port0015.tim","Goldberg"},
 {"port0016.tim","Hollywood Hogan (Hulk Hogan)"},
 {"port0017.tim","Juventud Guerrera"},
 {"port0018.tim","Chris Kanyon"},
 {"port0019.tim","Kevin Nash"},
 {"port0020.tim","Konnan"},
 {"port0021.tim","Kaz Hayashi"},
 {"port0022.tim","Lex Luger"},
 {"port0023.tim","Lizmark Jr."},
 {"port0024.tim","La Parka"},
 {"port0025.tim","Buff Bagwell"},
 {"port0027.tim","Randy Savage"},
 {"port0028.tim","Psychosis"},
 {"port0029.tim","Raven"},
 {"port0030.tim","Rey Mysterio Jr. (Unmasked)"},
 {"port0031.tim","Rick Steiner"},
 {"port0032.tim","Perry Saturn"},
 {"port0034.tim","Scott Hall"},
 {"port0035.tim","Steve McMichael"},
 {"port0036.tim","Scott Norton"},
 {"port0037.tim","Stevie Ray"},
 {"port0038.tim","Scott Steiner"},
 {"port0039.tim","Sting (Crow)"},
 {"port0042.tim","Arn Anderson"},
 {"port0043.tim","Bam Bam Bigelow"},
 {"port0044.tim","Bobby Eaton"},
 {"port0046.tim","Bobby Blaze"},
 {"port0047.tim","Doug Dellinger"},
 {"port0048.tim","Jimmy Hart"},
 {"port0049.tim","Lash LeRoux"},
 {"port0050.tim","Mean Gene Okerlund"},
 {"port0052.tim","Ric Flair"},
 {"port0053.tim","SARGE (Sgt. Buddy Lee Parker)"},
 {"port0054.tim","Sonny Onoo"},
 {"port0056.tim","Wrath"},
 {"port0057.tim","Ernest Miller"},
 {"port0059.tim","Prince Iaukea"},
 {"port0064.tim","Eric Bischoff"},
 {"port0067.tim","Bobby Duncum Jr."},
 {"port0069.tim","Barry Windham"},
 {"port0070.tim","Horace Hogan"},
 {"port0071.tim","Norman Smiley"},
 {"port0073.tim","Kenny Kaos"},
 {"port0079.tim","Sting (Wolfpac - duplicate portrait)"},
 {"port0094.tim","Sting (Wolfpac)"},
 {"portffff.tim","Wireframe placeholder"}
 };
 auto portrait=portraits.find(lower_asset(std::filesystem::path(name).filename().string()));
 if(portrait!=portraits.end())return portrait->second;

 // Explicit owner-confirmed development models take priority over roster aliases.
 auto originalStem=lower_asset(std::filesystem::path(name).stem().string());
 if(originalStem=="ta_psx")return "Tom Angus (developer)";
 if(originalStem=="nn_psx")return "Nolan Nelson (developer)";
 if(originalStem=="bg_psx")return "Goldberg (static model; use GO_psx.p3o for PMC)";
 if(originalStem=="go_psx")return "Goldberg";
 if(originalStem=="sj_psx"||originalStem=="tf_psx")return "Test-case / jobber candidate ("+originalStem.substr(0,2)+")";
 auto exact=verified_asset_identities.find(lower_asset(name));if(exact!=verified_asset_identities.end())return exact->second;
 auto stem=std::filesystem::path(name).stem().string();
 for(auto& c:stem)if(c>='A'&&c<='Z')c=char(c-'A'+'a');
 if(stem=="sr_psx")return "Stevie Ray";
 if(stem=="mg_psx")return "Mean Gene";
 if(stem=="kn_psx")return "Kevin Nash";
 if(stem=="go_pw")return "Goldberg";
 if(stem=="sy_pw")return "Stevie Ray";
 if(stem=="me_psx")return "Meng";
 if(stem=="tm_psx")return "Tokyo Magnum";
 if(stem=="fu_psx")return "Shared texture link: Tokyo Magnum";
 if(stem=="st_psx")return "Wolfpac Sting";
 if(stem=="ws_psx")return "Crow Sting";
 if(stem=="wf_psx")return "Wireframe CAW";
 if(auto g=caw_geometry(stem);g&&lower_asset(std::filesystem::path(name).extension().string())==".p3o")return caw_geometry_label(*g);
 if(stem=="at_psx"&&lower_asset(std::filesystem::path(name).extension().string())==".ptl")return "CAW shared family material source";
 if(auto ext=lower_asset(std::filesystem::path(name).extension().string());ext==".p3o"||ext==".ptl"){
  auto canvas=ring_canvas_arena(stem);
  if(!canvas.empty())return stem=="mat16"?"Generic WCW ring canvas (Mayhem restoration)":canvas+" ring canvas";
  auto env=environment_identity(stem);if(!env.empty())return env;
 }
 if(stem.rfind("cw_",0)==0){
 auto part=stem.substr(3);
 static const std::map<std::string,std::string> components={{"head1","Head"},{"hair","Hair"},{"chest1","Chest"},{"back1","Back"},{"armul","Upper left arm"},{"armur","Upper right arm"},{"armdl","Lower left arm"},{"armdr","Lower right arm"},{"legf1","Front leg"},{"legb1","Back leg"},{"boot1","Boot"}};
 auto component=components.find(part);if(component!=components.end())return "CAW "+component->second+" component";
 if(part.rfind("head",0)==0)return "CAW head component";
 if(part.rfind("chest",0)==0)return "CAW chest component";
 if(part.rfind("boot",0)==0)return "CAW boot component";
 if(part.rfind("arm",0)==0)return "CAW arm component";
 return "CAW model component";
 }
 // Explicit name matches only; do not infer applied preset membership.
 if(caw_context)for(const auto* preset:{"none","wasp","bionic","invisible","grid","mayhem","samurai","samuari","death","diablo","hillbilly","nuke","ciclope","ref"}){
 std::string key=preset;
 if(stem==key||stem.rfind(key+"_",0)==0){
 if(key=="samuari")key="samurai";
 return "CAW template name match: "+key;
 }
 }
 if(stem.size()==6&&stem.substr(2)=="_psx"){auto it=roster_names.find(stem.substr(0,2));if(it!=roster_names.end())return roster_display(it->first,it->second);auto label=roster_display(stem.substr(0,2),"");if(!label.empty())return label;}
 if(stem.size()==5&&stem.substr(2)=="_pw"){auto it=roster_names.find(stem.substr(0,2));if(it!=roster_names.end())return roster_display(it->first,it->second);auto label=roster_display(stem.substr(0,2),"");if(!label.empty())return label;}
 return {};
}
static std::string asset_identity(const std::string& name,bool caw_context=false){return expand_wrestler_identity(asset_identity_raw(name,caw_context));}
// Resolve texture ownership from the actual disc link table, retaining shared owners.
static void load_linked_identities(){
 linked_identities.clear();
 for(const auto& [model,texture]:model_textures){
 auto identity=asset_identity(model);if(identity.empty())continue;
 auto& owners=linked_identities[lower_asset(texture)];
 if(owners.empty())owners=identity;
 else if(owners!=identity&&owners.find(" / "+identity)==std::string::npos&&owners.rfind(identity+" / ",0)!=0)owners+=" / "+identity;
 }
}
static std::string resolved_identity(const std::string& name,bool caw_context=false){
 auto direct=asset_identity(name,caw_context);
 auto it=linked_identities.find(lower_asset(name));
 if(it==linked_identities.end())return direct;
 if(direct.empty()||direct==it->second)return it->second;
 return direct+" | Linked models: "+it->second;
}
static std::string asset_label(const std::string& name){
 auto identity=resolved_identity(name);
 return identity.empty()?name:name+" ["+identity+"]";
}
// MOTEX contains model (.p3o) and texture-list (.ptl) resources, not TitanTron PSH sequences.
// Keep every real ResourceNode exactly once; grouping is solely a tree presentation.
struct MotexGroup {std::string category,owner;};
static MotexGroup motex_character_group(const std::string& model){
 // Keep the static asset accessible, but group both Goldberg files under the roster name.
 if(lower_asset(model)=="bg_psx.p3o"||lower_asset(model)=="go_psx.p3o")return {"Wrestlers","Goldberg"};
 auto label=asset_identity(model);
 if(label.empty()||label.size()<=2||lower_asset(label)=="default"||
    label.rfind("Unidentified",0)==0||label.rfind("Shared texture link:",0)==0)
  return {"Wrestlers","Unidentified characters"};
 return {"Wrestlers",label};
}
static MotexGroup motex_group(const std::string& name){
 auto key=lower_asset(name),stem=std::filesystem::path(key).stem().string();
 auto ext=std::filesystem::path(key).extension().string();
 if(ext!=".ptl"&&ext!=".p3o")return {"Shared / Unidentified","Other resources"};
 const std::string arena_suffix=" arena resource";
 auto env=environment_identity(stem);
 if(env.ends_with(arena_suffix)){
  auto event=env.substr(0,env.size()-arena_suffix.size());
  if(event=="Thunder")event="Thursday Thunder";
  return {"Arenas",event};
 }
 static const std::map<std::string,std::string> backstage={
  {"bathroom","Bathroom"},{"boilroom","Boiler room"},{"dcarpark","Car Park (Day)"},{"ncarprk","Car Park (Night)"},
  {"dyoffice","Office (Day)"},{"ntoffice","Office (Night)"},{"tkoffice","Ticket Office"},{"firstaid","First aid room"},
  {"loading","Loading area"},{"locker","Locker room"},{"mediarm","Media room"},{"storage","Storage room"},
  {"lastroom","Last room"},{"secret","Secret room"}
 };
 if(auto room=backstage.find(stem);room!=backstage.end())return {"Arenas","Backstage - "+room->second};
 auto number_suffix=[&](const std::string& prefix){
  return stem.size()>prefix.size()&&stem.rfind(prefix,0)==0&&std::all_of(stem.begin()+prefix.size(),stem.end(),[](char c){return c>='0'&&c<='9';});
 };
 if(auto canvas=ring_canvas_arena(stem);!canvas.empty())return {"Arenas",canvas};
 if(number_suffix("mat"))return {"Arenas","Unidentified ring canvases"};
 if(stem=="arena"||number_suffix("arena")||number_suffix("stadium"))return {"Arenas","Shared arena structures"};
 if(stem=="ring"||stem=="ringpsx"||stem=="ringhigh"||number_suffix("tbuckle")||stem=="cage"||
    stem=="fence"||stem=="fencehi"||number_suffix("fence")||stem=="entrance"||stem=="noaccess")
  return {"Arenas","Shared ring / entrance structures"};
 static const std::string props[]={"bat","bat2","cane","chair","cookie","crutch","fry_pan","guitar","ladder","mailbox","sink","stopsign","trashcan","grate","pipe","table","tazer","tt_belt"};
 if(std::find(std::begin(props),std::end(props),stem)!=std::end(props))return {"Props / Weapons","Objects"};
 if(stem=="wf_psx"||stem.rfind("cw_",0)==0)return {"Create a Wrestler","Wireframe / components"};
 if(auto g=caw_geometry(stem))return {"Create a Wrestler","CAW "+std::string(caw_body_names[g->body])+" ("+std::string(caw_model_families[g->body])+") family"};
 // A texture can be used by more than one model. Use actual LINKINFO owners
 // rather than trusting a matching filename alone. Do not duplicate shared textures.
 if(ext==".ptl"){
  std::map<std::string,MotexGroup> matches;
  for(const auto& [model,texture]:model_textures){
   if(lower_asset(texture)!=key)continue;
   auto ms=lower_asset(std::filesystem::path(model).stem().string());
   if(ms.size()!=6||!ms.ends_with("_psx")||ms=="wf_psx"||ms=="at_psx"||ms=="lu_psx"||ms=="po_psx")continue;
   auto g=motex_character_group(model);
   // Keep distinct unresolved model codes separate while checking shared ownership.
   auto identity=g.owner=="Unidentified characters"?ms:lower_asset(g.owner);
   matches.emplace(identity,g);
  }
  if(matches.size()>1)return {"Wrestlers","Shared wrestler textures"};
  if(matches.size()==1)return matches.begin()->second;
 }
 // A matching model stem provides the same identity for a PTL/P3O pair,
 // including verified revision-specific model IDs and portrait-name aliases.
 if(stem.size()==6&&stem.ends_with("_psx"))return motex_character_group(stem+".p3o");
 return {"Shared / Unidentified","Other resources"};
}
// Filename sets are a display-only layer. Pair stems case-insensitively before
// assigning groups, including when LINKINFO references a differently named texture.
struct MotexFileSet {
 std::string stem;
 std::vector<ResourceNode*> textures,models,other;
};
using MotexFileGroups=std::map<std::string,std::map<std::string,std::vector<MotexFileSet>>>;
static MotexFileGroups motex_file_groups(std::vector<ResourceNode>& children){
 std::map<std::pair<std::string,bool>,MotexFileSet> sets;
 for(auto& child:children){
  const auto path=std::filesystem::path(child.name);
  const auto ext=lower_asset(path.extension().string());
  const bool pairable=ext==".ptl"||ext==".p3o";
  auto& set=sets[{lower_asset(pairable?path.stem().string():child.name),pairable}];
  if(set.stem.empty())set.stem=path.stem().string();
  if(ext==".ptl")set.textures.push_back(&child);
  else if(ext==".p3o")set.models.push_back(&child);
  else set.other.push_back(&child);
 }
 MotexFileGroups grouped;
 for(auto& [key,set]:sets){
  // A same-named model determines the display folder. Actual texture links
  // are still resolved separately and annotated on each original file node.
  auto* representative=!set.models.empty()?set.models.front():
                       !set.textures.empty()?set.textures.front():set.other.front();
  auto g=motex_group(representative->name);
  grouped[g.category][g.owner].push_back(std::move(set));
 }
 return grouped;
}
static bool caw_active(){return root&&caw_archive(root->name);}
static ResourceNode* palette_bank(){
 if(!caw_active()||!disc||disc->prototype||caw_key(root->name)!="caw_psx.big")return nullptr;
 for(auto& n:root->children)if(caw_is_palette_bank(n))return &n;
 return nullptr;
}
static bool music_active(){return root&&lower_asset(root->name)=="zzmusic.big";}
static int music_index(const ResourceNode* n){
 if(!music_active()||!musicIndexLayout||!n)return -1;
 for(size_t i=0;i<root->children.size();++i)if(&root->children[i]==n)return int(i);
 return -1;
}
static void update_music_research(){
 if(!musicResearchText||!selected||!music_active()||previewFullscreen)return;
 if(selected!=root.get()&&!selected_asf(selected))return;
 auto report=mayhem::music_research_text(music_index(selected),selected->name,selected==root.get(),musicResearchQuery,musicAnalysisRevision);
 SetWindowTextA(musicResearchText,report.c_str());
}
static void show_music_research(bool show){
 if(previewFullscreen)return;
 if(show)for(auto h:spriteControls)ShowWindow(h,SW_HIDE);
 for(auto h:{musicResearchSearch,musicResearchText})if(h)ShowWindow(h,show?SW_SHOW:SW_HIDE);
 if(show)update_music_research();
}
static int caw_tree_top(){return externalBaseTop+(music_active()?28:caw_active()?(palette_bank()?106:80):0);}
static bool palettes_expanded(){return palette_bank()&&SendMessageA(expandPalettes,BM_GETCHECK,0,0)==BST_CHECKED;}
static char caw_state(const ResourceNode& n,const std::string& package){
 bool alternate=disc&&!disc->prototype&&SendMessageA(cawCompare,CB_GETCURSEL,0,0)==1;
 return caw_comparison(current_caw_crc,package,n.shpp_index,alternate);
}
static std::string caw_identity(const ResourceNode& n,const std::string& package){
 return caw_menu_identity(current_caw_crc,package,n.name,n.shpp_index,disc&&disc->prototype,verified_caw_labels);
}
static bool caw_filter_record(const ResourceNode& n,const std::string& package){
 auto mode=SendMessageA(cawFilter,CB_GETCURSEL,0,0);auto state=caw_state(n,package);
 if(mode>=6&&size_t(mode-6)<caw_named_presets.size())return caw_preset_source(current_caw_crc,package,n.name,n.shpp_index,disc&&disc->prototype,verified_caw_labels,caw_named_presets[size_t(mode-6)]);
 switch(mode){case 1:return state=='I';case 2:return state=='M'||state=='D';case 3:return state=='X';case 4:return caw_identity(n,package).empty();case 5:return state=='?';default:return true;}
}
static bool caw_visible(const ResourceNode& n,const std::string& package){
 if(SendMessageA(cawFilter,CB_GETCURSEL,0,0)<=0)return true;
 if(n.shpp_offset)return caw_filter_record(n,package);
 auto p=n.method=="SHPP"?n.name:package;
 return std::any_of(n.children.begin(),n.children.end(),[&](const auto& c){return caw_visible(c,p);});
}
static void insert(ResourceNode& n,HTREEITEM parent,std::string inherited={},std::string caw_package={}){
 auto identity=external_active()?std::string{}:resolved_identity(n.name,root&&(root->name=="CAW_DATA.BIG"||caw_archive(root->name)));
 if(caw_active()){
 if(parent!=TVI_ROOT&&!caw_visible(n,caw_package)&& &n!=palette_bank())return;
 if(parent==TVI_ROOT)identity=disc&&disc->prototype?"Prototype CAW archive":"Retail CAW archive";
 else if(n.method=="SHPP"){caw_package=n.name;identity=caw_package_label(n.name);if(!caw_skin_menu_label(n.name).empty()&&!caw_package_audit(current_caw_crc,n.name)&&!verified_caw_labels)identity="Skin package / unverified revision";}
 else if(n.shpp_offset){
   auto menu=caw_identity(n,caw_package);
   identity=caw_body(caw_package,n.name);
   if(!identity.empty())identity+=" / ";
   identity+=menu.empty()?"Unidentified menu identity":((disc&&disc->prototype?"Retail equivalent: ":"")+menu);
   if(auto context=caw_context(current_caw_crc,caw_package,n.name,n.shpp_index,disc&&disc->prototype,verified_caw_labels)){
    if(*context->categories)identity+=" / "+std::string(context->categories);
    if(*context->preset_refs)identity+=" / Retail preset key: "+std::string(context->preset_refs);
   }
   identity+=" / "+caw_comparison_label(caw_state(n,caw_package),disc&&disc->prototype);
   identity+=" / #"+std::to_string(n.shpp_index);
 }else identity=caw_package_label(n.name);
 caw_descriptions[&n]=identity;
 }
 if(!external_active()&&lower_asset(n.name).ends_with(".pmc"))identity=pmc_bank_label(n.name);
 if(music_active()){
  if(&n==root.get())identity="Music / Entrance Themes";
  else if(selected_asf(&n)){
   const int index=music_index(&n);
   if(!mayhem::music_matches(n.name,index,musicQuery,musicAnalysisRevision))return;
   identity=mayhem::music_label(index,musicAnalysisRevision);if(index>=0)identity+=mayhem::music_context_note(musicQuery);
  }
 }
 if(identity.empty())identity=inherited;
 std::string label=n.name+(identity.empty()?"":" ["+identity+"]")+"  "+n.method;
 auto link=model_textures.find(lower_asset(n.name));if(!external_active()&&link!=model_textures.end())label+=" [Texture: "+link->second+"]";
 TVINSERTSTRUCTA t{};t.hParent=parent;t.hInsertAfter=TVI_LAST;t.item.mask=TVIF_TEXT|TVIF_PARAM;t.item.pszText=label.data();t.item.lParam=reinterpret_cast<LPARAM>(&n);
 auto item=reinterpret_cast<HTREEITEM>(SendMessageA(tree,TVM_INSERTITEMA,0,reinterpret_cast<LPARAM>(&t)));
 if(caw_composition_recipe(n.name))sceneCawItems[n.name]=item;
 if(parent==TVI_ROOT&&external_active()){
 for(unsigned c=0;c<std::size(external_categories);++c){
  TVINSERTSTRUCTA t{};t.hParent=item;t.hInsertAfter=TVI_LAST;t.item.mask=TVIF_TEXT|TVIF_PARAM;t.item.lParam=0;t.item.pszText=const_cast<char*>(external_categories[c]);
  auto group=reinterpret_cast<HTREEITEM>(SendMessageA(tree,TVM_INSERTITEMA,0,reinterpret_cast<LPARAM>(&t)));
  externalCategoryItems[c]=group;
  for(auto& child:n.children)if(externalAssets.files.at(external_key(child.name)).category==c)insert(child,group);
  TreeView_Expand(tree,group,TVE_EXPAND);
 }
 }else if(parent==TVI_ROOT&&lower_asset(n.name)=="motex.big"){
 // Virtual display groups only: preserve ResourceNode ownership and extraction paths.
 auto group=[&](HTREEITEM p,std::string label,ResourceNode* defaultPreview=nullptr){
 TVINSERTSTRUCTA g{};g.hParent=p;g.hInsertAfter=TVI_LAST;g.item.mask=TVIF_TEXT|TVIF_PARAM;g.item.pszText=label.data();g.item.lParam=reinterpret_cast<LPARAM>(defaultPreview);
 return reinterpret_cast<HTREEITEM>(SendMessageA(tree,TVM_INSERTITEMA,0,reinterpret_cast<LPARAM>(&g)));
 };
 // Build matching filename sets first, then render each nonempty category.
 auto grouped=motex_file_groups(n.children);
 for(const auto* category:{"Arenas","Wrestlers","Create a Wrestler","Props / Weapons","Shared / Unidentified"}){
  auto cat=grouped.find(category);if(cat==grouped.end())continue;
  auto dest=group(item,category);
  for(auto& [owner,sets]:cat->second){
   ResourceNode* defaultPreview=nullptr;
   if(owner=="Goldberg"){
    for(auto& set:sets)for(auto* model:set.models)if(lower_asset(model->name)=="go_psx.p3o")defaultPreview=model;
    std::stable_partition(sets.begin(),sets.end(),[](const auto& set){return lower_asset(set.stem)=="go_psx";});
   }
   auto subgroup=group(dest,owner,defaultPreview);
   for(auto& set:sets){
    // The pair folder is virtual; unpaired files remain directly selectable.
    auto folder=!set.textures.empty()&&!set.models.empty()?group(subgroup,set.stem):subgroup;
    for(auto* child:set.textures)insert(*child,folder,owner,caw_package);
    for(auto* child:set.models)insert(*child,folder,owner,caw_package);
    for(auto* child:set.other)insert(*child,folder,owner,caw_package);
   }
  }
  if(std::string_view(category)=="Create a Wrestler"&&!sceneCawPreviews.empty()){
   auto previews=group(dest,"Composed CAW templates (virtual previews)");
   sceneCawItems.clear();
   std::map<std::string,HTREEITEM> presets,variants;
   HTREEITEM reconstructed=nullptr;
   for(auto& model:sceneCawPreviews){
    auto base=std::string(caw_preset_id(model.name));auto [it,added]=presets.try_emplace(base,nullptr);
    if(caw_is_reconstructed(base)){
     if(!reconstructed)reconstructed=group(previews,"Reconstructed CAW Wrestlers");
     if(added)it->second=group(reconstructed,base=="caw:damian"?"Damian (provisional)":"Super Calo (provisional)");
     auto v=*caw_variant(model.name);auto bodyKey=base+"/"+std::to_string(v.body);
     auto [bi,created]=variants.try_emplace(bodyKey,nullptr);
     if(created)bi->second=group(it->second,std::string(caw_body_names[v.body]));
     auto hairKey=bodyKey+"/"+std::to_string(v.hair);auto [hi,hcreated]=variants.try_emplace(hairKey,nullptr);
     if(hcreated)hi->second=group(bi->second,std::string(caw_hair_names[v.hair]));
     insert(model,hi->second);
    }else{if(added)it->second=group(previews,base);insert(model,it->second);}
   }
  }
 }
 }else if(parent==TVI_ROOT&&lower_asset(n.name)=="data.big"){
 auto group=[&](HTREEITEM p,std::string label){
  TVINSERTSTRUCTA g{};g.hParent=p;g.hInsertAfter=TVI_LAST;g.item.mask=TVIF_TEXT|TVIF_PARAM;g.item.pszText=label.data();g.item.lParam=0;
  return reinterpret_cast<HTREEITEM>(SendMessageA(tree,TVM_INSERTITEMA,0,reinterpret_cast<LPARAM>(&g)));
 };
 HTREEITEM wrestlers=nullptr,shared=nullptr;
 for(auto& c:n.children){
  if(!lower_asset(c.name).ends_with(".pmc")){insert(c,item,identity,caw_package);continue;}
  bool own=mayhem::pmcBankAssociation(c.name)=="retail wrestler bank";
  auto& dest=own?wrestlers:shared;
  if(!dest)dest=group(item,own?"Wrestler PMC banks":"Shared / unassociated PMC banks");
  insert(c,own?group(dest,pmc_bank_label(c.name)):dest,{},caw_package);
 }
 }else for(auto& c:n.children)insert(c,item,identity,caw_package);
 if(&n==palette_bank()&&palettes_expanded()){
   for(unsigned i=0;i<virtualPalettes.size();++i){
     auto& v=virtualPalettes[i];
     auto name="Palette "+std::to_string(i)+" [pal"+std::to_string(i)+".tim CLUT equivalent; virtual]";
     TVINSERTSTRUCTA child{};child.hParent=item;child.hInsertAfter=TVI_LAST;child.item.mask=TVIF_TEXT|TVIF_PARAM;
     child.item.pszText=name.data();child.item.lParam=reinterpret_cast<LPARAM>(&v);
     virtualPaletteItems[i]=reinterpret_cast<HTREEITEM>(SendMessageA(tree,TVM_INSERTITEMA,0,reinterpret_cast<LPARAM>(&child)));
   }
   TreeView_Expand(tree,item,TVE_EXPAND);
 }
 if(parent==TVI_ROOT)TreeView_Expand(tree,item,TVE_EXPAND);
}
static void open_disc(){
 wchar_t path[32768]{};OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrFilter=L"PS1 disc images\0*.bin;*.cue;*.iso;*.ccd;*.img\0All files\0*.*\0";f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetOpenFileNameW(&f))return;
 auto next=std::make_unique<PSXDisc>(path);
 TreeView_DeleteAllItems(tree);externalCategoryItems.fill(nullptr);clear_preview();caw_descriptions.clear();root.reset();for(auto h:{cawFilter,cawCompare,cawPalette,expandPalettes,musicSearch})ShowWindow(h,SW_HIDE);musicIndexLayout=false;musicAnalysisRevision=mayhem::MusicAnalysisRevision::Unknown;disc=std::move(next);reset_motion_catalog();load_roster_names();load_model_links();verified_asset_identities.clear();native_model_banks.clear();verified_caw_labels=false;
 if(!disc->prototype){
 try{auto exe=disc->read("SLUS_009.63");auto fluff=disc->read("FLUFF.OVR");
  if(motionContextRules)motionContextRules->abilityFluffVerified=mayhem::pmcVerifyAbilityFluff(fluff,disc->prototype);verified_caw_labels=caw_retail_revision_matches(exe,fluff);}catch(const std::exception&){}
 verified_asset_identities["port0037.tim"]="Stevie Ray (retail portrait)";
 try{auto exe=disc->read("SLUS_009.63");constexpr std::size_t table=0x7f4d8;
 if(exe.size()>=table+56&&exe[table+42]==0x10&&exe[table+35]==0xba&&exe[table+39]==0x34){
 unsigned mapped=0;
 for(const auto& [row,key]:roster_row_codes){
 if(row>=56)continue;
 auto model=model_slot_names.find(exe[table+row]);if(model==model_slot_names.end())continue;
 auto label=roster_names.find(key);
 auto identity=roster_display(key,label==roster_names.end()?std::string{}:label->second);
 if(identity.empty())continue;
 auto bank=key+"_pw.pmc";
 if(mayhem::pmcBankAssociation(bank)=="retail wrestler bank"){
  auto [it,added]=native_model_banks.emplace(model->second,bank);
  if(!added&&it->second!=bank)it->second.clear(); // ambiguous selector: no automatic choice
 }
 auto& owner=verified_asset_identities[model->second];
 if(owner.empty())owner=identity;else if(owner!=identity)owner+=" / "+identity;
 ++mapped;
 }
 auto rey=model_slot_names.find(0);if(rey!=model_slot_names.end()){verified_asset_identities[rey->second]="Rey Mysterio Jr. (masked)";native_model_banks[rey->second]="rm_pw.pmc";}
 auto unmasked=model_slot_names.find(16);if(unmasked!=model_slot_names.end()){verified_asset_identities[unmasked->second]="Rey Mysterio Jr. (unmasked)";native_model_banks[unmasked->second]="rm_pw.pmc";}
 roster_diagnostic="Retail selectors: "+std::to_string(mapped)+"/56";
 }else roster_diagnostic+=" | Retail selector anchors unmatched";
 }catch(const std::exception&){roster_diagnostic+=" | Retail selector unavailable";}
 }
 if(disc->prototype){
 try{
 auto exe=disc->read("PSX.EXE");constexpr std::size_t table=0x838d8;
 unsigned mapped=0;
 if(exe.size()>=table+56&&roster_row_codes.size()==56){
 std::map<std::string,std::string> candidate,bankCandidate;
 for(const auto& [row,key]:roster_row_codes){
 if(row>=56)continue;
 auto model=model_slot_names.find(exe[table+row]);if(model==model_slot_names.end())continue;
 auto stem=std::filesystem::path(model->second).stem().string();
 if(stem.size()!=6||stem.substr(2)!="_psx")continue;
 if(stem.substr(0,2)!=key&&!(key=="go"&&stem=="bg_psx")&&!(key=="sy"&&stem=="sr_psx"))continue;
 auto label=roster_names.find(key);
 auto identity=roster_display(key,label==roster_names.end()?std::string{}:label->second);
 if(identity.empty())identity=key;
 candidate[model->second]=identity;
 auto bank=key+"_pw.pmc";
 if(mayhem::pmcPrototypeGameplayBank(bank)) {auto [it,added]=bankCandidate.emplace(model->second,bank);if(!added&&it->second!=bank)it->second.clear();}
 ++mapped;
 }
 if(mapped==56){verified_asset_identities.insert(candidate.begin(),candidate.end());native_model_banks=std::move(bankCandidate);}
 }
 roster_diagnostic="Prototype selectors: "+std::to_string(mapped)+"/56"+(mapped==56?"":" (not applied)");
 }catch(const std::exception&){roster_diagnostic="Prototype selector unavailable";}
 }
 if(!disc->prototype)roster_diagnostic+=verified_caw_labels?" | CAW menu labels verified":" | CAW menu labels unavailable for this revision";
 // Locate literal portrait names and format strings in executable and front-end archives.
 try{
 std::ofstream out(std::filesystem::temp_directory_path()/(disc->prototype?"wcw-mayhem-prototype-portrait-refs.tsv":"wcw-mayhem-retail-portrait-refs.tsv"));
 out<<"Resource\tOffset\tString\r\n";
 for(const auto& file: {std::string(disc->prototype?"PSX.EXE":"SLUS_009.63"),std::string("FE_MAIN.BIG"),std::string("FE_PORT.BIG"),std::string("DATA.BIG")}){
 try{
 auto bytes=disc->read(file);
 for(std::size_t i=0;i<bytes.size();){
 auto start=i;while(i<bytes.size()&&bytes[i]>=32&&bytes[i]<127)++i;
 if(i-start>=4&&i-start<=256){
 std::string v(reinterpret_cast<const char*>(bytes.data()+start),i-start);auto low=lower_asset(v);
 if(low.find("port")!=std::string::npos||low.find("pinup")!=std::string::npos||low.find("portrait")!=std::string::npos)
 out<<file<<"\t0x"<<std::hex<<start<<std::dec<<"\t"<<v<<"\r\n";
 }
 ++i;
 }
 }catch(const std::exception&){}
 }
 }catch(const std::exception&){}
 // Export code around confirmed FE_PORT.BIG references and direct call targets.
 try{
 auto exe=disc->read(disc->prototype?"PSX.EXE":"SLUS_009.63");
 auto p=std::span<const std::uint8_t>(exe);
 auto base=tex_le(p,0x18,4);
 std::size_t anchor=disc->prototype?0x12dac:0x11aec;
 std::ofstream out(std::filesystem::temp_directory_path()/(disc->prototype?"wcw-mayhem-prototype-portrait-code.tsv":"wcw-mayhem-retail-portrait-code.tsv"));
 out<<"Region\tFile offset\tRAM address\tWord\tDirect call target\r\n";
 auto dump=[&](const char* region,std::size_t start,std::size_t end){
 for(auto i=start;i+4<=p.size()&&i<end;i+=4){
 auto w=tex_le(p,i,4);auto pc=static_cast<std::uint32_t>(base+i-2048);
 out<<region<<"\t0x"<<std::hex<<i<<"\t0x"<<pc<<"\t0x"<<w<<"\t";
 if((w>>26)==3)out<<"0x"<<(((pc+4)&0xf0000000u)|((w&0x03ffffffu)<<2));
 out<<std::dec<<"\r\n";
 }
 };
 if(anchor+256<p.size()){
 dump("archive caller",anchor-256,anchor+256);
 for(auto i=anchor;i<anchor+128;i+=4){
 auto w=tex_le(p,i,4);if((w>>26)!=3)continue;
 auto pc=static_cast<std::uint32_t>(base+i-2048);
 auto target=((pc+4)&0xf0000000u)|((w&0x03ffffffu)<<2);
 if(target>=base&&target-base<p.size()-2048)dump("direct callee",2048+target-base,2048+target-base+512);
 }
 }
 }catch(const std::exception&){}
 // Export printable executable strings with original addresses for CAW menu analysis.
 try{
 auto exe=disc->read(disc->prototype?"PSX.EXE":"SLUS_009.63");
 auto p=std::span<const std::uint8_t>(exe);
 if(p.size()>=2048){
 auto base=tex_le(p,0x18,4);
 std::ofstream out(std::filesystem::temp_directory_path()/(disc->prototype?"wcw-mayhem-prototype-menu-strings.tsv":"wcw-mayhem-retail-menu-strings.tsv"));
 out<<"File offset\tRAM address\tText\r\n";
 for(std::size_t i=2048;i<p.size();){
 auto start=i;while(i<p.size()&&p[i]>=32&&p[i]<127)++i;
 if(i<p.size()&&p[i]==0&&i-start>=3&&i-start<=256)
 out<<"0x"<<std::hex<<start<<"\t0x"<<(base+start-2048)<<std::dec<<"\t"<<std::string(p.begin()+start,p.begin()+i)<<"\r\n";
 ++i;
 }
 }
 }catch(const std::exception&){}
 // Trace MIPS address construction for portrait archive/name strings.
 try{
 auto exe=disc->read(disc->prototype?"PSX.EXE":"SLUS_009.63");
 auto p=std::span<const std::uint8_t>(exe);
 if(p.size()>=2048){
 auto base=tex_le(p,0x18,4);
 std::ofstream out(std::filesystem::temp_directory_path()/(disc->prototype?"wcw-mayhem-prototype-portrait-xrefs.tsv":"wcw-mayhem-retail-portrait-xrefs.tsv"));
 out<<"String offset\tRAM address\tString\tLUI offset\tConsumer offset\tInstruction\r\n";
 for(std::size_t pos=2048;pos<p.size();++pos){
 if(pos>2048&&p[pos-1]!=0)continue;
 auto end=pos;while(end<p.size()&&p[end]>=32&&p[end]<127&&end-pos<128)++end;
 if(end==p.size()||p[end]!=0||end-pos<4)continue;
 std::string name(p.begin()+pos,p.begin()+end);auto low=lower_asset(name);
 if(low.find("port")==std::string::npos&&low.find("pinup")==std::string::npos)continue;
 auto addr=static_cast<std::uint32_t>(base+pos-2048);
 for(std::size_t i=2048;i+4<=p.size();i+=4){
 auto w=tex_le(p,i,4);if((w>>26)!=15)continue;
 auto reg=(w>>16)&31,hi=w&65535;
 if(hi!=(addr>>16)&&hi!=((addr+0x8000u)>>16))continue;
 for(std::size_t j=i+4;j+4<=p.size()&&j<=i+64;j+=4){
 auto q=tex_le(p,j,4),op=q>>26;
 if(((q>>21)&31)!=reg)continue;
 if(op!=9&&op!=8&&op!=13)continue;
 auto lo=q&65535;
 auto target=op==13?((hi<<16)|lo):static_cast<std::uint32_t>((hi<<16)+static_cast<std::int16_t>(lo));
 if(target==addr)out<<"0x"<<std::hex<<pos<<"\t0x"<<addr<<"\t"<<name<<"\t0x"<<i<<"\t0x"<<j<<"\t0x"<<q<<std::dec<<"\r\n";
 }
 }
 }
 }
 }catch(const std::exception&){}
 // Portrait selectors are independent of the model selectors. Export plausible
 // roster-indexed permutations without applying unverified identities.
 try{
 auto exe=disc->read(disc->prototype?"PSX.EXE":"SLUS_009.63");
 auto p=std::span<const std::uint8_t>(exe);
 std::ofstream out(std::filesystem::temp_directory_path()/(disc->prototype?"wcw-mayhem-prototype-portrait-selectors.tsv":"wcw-mayhem-retail-portrait-selectors.tsv"));
 out<<"Offset\tWidth\tDistinct\tRow52\tRoster-order portrait indices\r\n";
 bool portrait_ids[95]={};
 auto archive=disc->read("FE_PORT.BIG");
 for(const auto& e:big_entries(std::span<const std::uint8_t>(archive),true)){
 auto n=lower_asset(e.name);
 if(n.size()!=12||n.substr(0,4)!="port"||n.substr(8)!=".tim")continue;
 unsigned v=0;bool numeric=true;
 for(unsigned j=4;j<8;++j){if(n[j]<'0'||n[j]>'9'){numeric=false;break;}v=v*10+unsigned(n[j]-'0');}
 if(numeric&&v<95)portrait_ids[v]=true;
 }
 for(unsigned width:{1u,2u,4u})for(std::size_t off=0;off+56*width<=p.size();off+=width){
 if(!disc->prototype&&tex_le(p,off+52*width,width)!=37)continue;
 bool seen[96]={};unsigned distinct=0;bool valid=true;
 for(unsigned row=0;row<56;++row){auto v=tex_le(p,off+row*width,width);if(v>=95||!portrait_ids[v]){valid=false;break;}if(!seen[v]){seen[v]=true;++distinct;}}
 if(!valid||distinct<54)continue;
 out<<"0x"<<std::hex<<off<<std::dec<<"\t"<<width<<"\t"<<distinct<<"\t"<<tex_le(p,off+52*width,width)<<"\t";
 for(unsigned row=0;row<56;++row){if(row)out<<",";out<<tex_le(p,off+row*width,width);}out<<"\r\n";
 }
 }catch(const std::exception&){}
 load_linked_identities();
 // Export resolved relationships for auditing against the actual disc and portraits.
 {
 std::ofstream out(std::filesystem::temp_directory_path()/"wcw-mayhem-identity-map.tsv");
 out<<"Model slot\tModel\tTexture\tModel identity\tTexture identity\r\n";
 for(const auto& [slot,model]:model_slot_names){
 auto t=model_textures.find(model);
 auto texture=t==model_textures.end()?std::string{}:t->second;
 out<<slot<<"\t"<<model<<"\t"<<texture<<"\t"<<resolved_identity(model)<<"\t"<<resolved_identity(texture)<<"\r\n";
 }
 }
 SendMessageA(files,LB_RESETCONTENT,0,0);
 visible_files.clear();
 visible_files.push_back("External Assets");SendMessageA(files,LB_ADDSTRING,0,reinterpret_cast<LPARAM>("External Assets"));
 for(auto& e:disc->entries)if(PSXDisc::asset_allowed(e.first,disc->boot_executable) && !(disc->prototype && (e.first=="FE_MAIN.BIG" || e.first=="FE_PORT.BIG" || e.first=="FILESYS.BIG" || e.first=="VCRUISE.XA" || e.first=="VEADOLBY.XA" || e.first=="VHEAVY.XA" || e.first=="VMAYHEM.XA"))){visible_files.push_back(e.first);SendMessageA(files,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(e.first.c_str()));}
 external_update_controls();
 info(std::string(disc->prototype?"Prototype":"US retail")+" | Roster names: "+std::to_string(roster_names.size())+" | Model links: "+std::to_string(model_textures.size())+" | Linked texture identities: "+std::to_string(linked_identities.size())+" | "+roster_diagnostic);
}
static void preview(ResourceNode* n);
static void caw_layout(){
 RECT rc{};GetClientRect(win,&rc);int top=caw_tree_top();
 for(auto h:{cawFilter,cawCompare,cawPalette})ShowWindow(h,caw_active()?SW_SHOW:SW_HIDE);
 ShowWindow(musicSearch,music_active()?SW_SHOW:SW_HIDE);
 ShowWindow(expandPalettes,palette_bank()?SW_SHOW:SW_HIDE);
 SendMessageA(cawCompare,CB_RESETCONTENT,0,0);
 if(disc&&disc->prototype)SendMessageA(cawCompare,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Compared with retail CAW_PSX.BIG"));
 else for(auto s:{"Compare: prototype CAW_PSX.BIG","Compare: prototype CAW.BIG"})SendMessageA(cawCompare,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));
 SendMessageA(cawCompare,CB_SETCURSEL,0,0);EnableWindow(cawCompare,caw_active()&&disc&&!disc->prototype);
 uiMove(tree,236,top,320,std::max(0,ui_logical(rc.bottom)-top-36),TRUE);
}
static void refresh_caw_tree(){
 if(!caw_active())return;
 int old=virtual_palette_index(selected);
 TreeView_DeleteAllItems(tree);clear_preview();caw_descriptions.clear();virtualPaletteItems.fill(nullptr);
 insert(*root,TVI_ROOT);if(old>=0&&virtualPaletteItems[old])TreeView_SelectItem(tree,virtualPaletteItems[old]);else preview(root.get());
}
static void load_file(){
 auto i=SendMessageA(files,LB_GETCURSEL,0,0);if(i==LB_ERR)return;
 if(static_cast<std::size_t>(i)>=visible_files.size())return;
 if(visible_files[size_t(i)]=="External Assets"){show_external();return;}
 if(!disc)return;
 sceneAssets.clear();invalidate_scene();
 auto it=disc->entries.find(visible_files[static_cast<std::size_t>(i)]);
 auto b=disc->read(it->first);TraversalBudget budget;
 auto next=std::make_unique<ResourceNode>();if(movie_name(it->first)){next->name=it->first;next->method="PS1 XA movie";next->original=std::move(b);}else *next=resource_tree(it->first,b,budget);
 TreeView_DeleteAllItems(tree);externalCategoryItems.fill(nullptr);clear_preview();caw_descriptions.clear();virtualPaletteItems.fill(nullptr);root=std::move(next);
 musicIndexLayout=false;musicAnalysisRevision=mayhem::MusicAnalysisRevision::Unknown;
 if(music_active()&&root->children.size()==mayhem::musicMetadata.size()&&
    std::all_of(root->children.begin(),root->children.end(),[](const auto& child){return selected_asf(&child)&&mayhem::ea_schl_header(child.original);})){
   try{
    auto exe=disc->read(disc->prototype?"PSX.EXE":"SLUS_009.63");
    auto digest=mayhem::pmcHex(mayhem::pmcSha256(exe));
    musicIndexLayout=digest==(disc->prototype?
      "e9e68ac2f9e9f71c43526ea2744555849bb5f2ae1a622e36305f1080a1cefd8a":
      "967b20ebba4f6ef1eda9a2c52ca4c449fbc28d579794e071d2099fcdb6c9092a");
   }catch(const std::exception&){}
   // Native selector provenance and measured audio payload provenance are separate.
   if(musicIndexLayout)musicAnalysisRevision=mayhem::music_analysis_revision(mayhem::pmcHex(mayhem::pmcSha256(b)));
 }
 populate_caw_previews();
 current_caw_crc=caw_active()?caw_revision_crc(root->original):0;
 if(auto* bank=palette_bank())virtualPalettes=caw_virtual_palettes(*bank);
 SendMessageA(cawFilter,CB_SETCURSEL,0,0);SendMessageA(cawCompare,CB_SETCURSEL,0,0);
 // Only the audited native CAW_PSX.BIG archives have verified working palettes.
 while(SendMessageA(cawPalette,CB_GETCOUNT,0,0)>8)SendMessageA(cawPalette,CB_DELETESTRING,8,0);
 if(caw_verified_working_palettes(current_caw_crc))for(unsigned i=0;i<7;++i){
  auto label="Preview: native working CLUT "+std::to_string(i);
  SendMessageA(cawPalette,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
 }
 SendMessageA(cawPalette,CB_SETCURSEL,0,0);
 caw_layout();insert(*root,TVI_ROOT);preview(root.get());external_update_controls();
}
// External source files remain owned by the user's filesystem. The tree is a
// disposable copy of validated snapshots; no operation writes to those paths.
static int external_category_for_item(HTREEITEM item){
 if(!external_active())return -1;
 for(;item;item=TreeView_GetParent(tree,item))
  for(size_t i=0;i<externalCategoryItems.size();++i)if(item==externalCategoryItems[i])return int(i);
 return -1;
}
static unsigned external_current_category(){
 auto c=SendMessageA(externalCategoryCombo,CB_GETCURSEL,0,0);
 return c>=0&&size_t(c)<std::size(external_categories)?unsigned(c):0u;
}
static void external_update_controls(){
 if(!externalImportButton)return;
 EnableWindow(externalImportButton,TRUE);
 EnableWindow(externalReloadButton,!externalAssets.files.empty());
 EnableWindow(externalClearButton,!externalAssets.files.empty());
 EnableWindow(externalRemoveButton,!selected_external_key().empty());
 EnableWindow(externalOptionsButton,TRUE);
}
static HTREEITEM external_find_item(HTREEITEM item,const ResourceNode* n){
 for(;item;item=TreeView_GetNextSibling(tree,item)){
  TVITEMA t{};t.hItem=item;t.mask=TVIF_PARAM;TreeView_GetItem(tree,&t);
  if(reinterpret_cast<ResourceNode*>(t.lParam)==n)return item;
  if(auto found=external_find_item(TreeView_GetChild(tree,item),n))return found;
 }
 return nullptr;
}
static void show_external(const std::string& selectKey){
 auto slots=sceneSlots;auto autoFirst=sceneAutoFirst;auto authored=sceneAuthoredPair;
 TreeView_DeleteAllItems(tree);externalCategoryItems.fill(nullptr);clear_preview();reset_motion_catalog();sceneSlots=std::move(slots);sceneAutoFirst=autoFirst;sceneAuthoredPair=authored;
 caw_descriptions.clear();virtualPaletteItems.fill(nullptr);current_caw_crc=0;
 root=std::make_unique<ResourceNode>();root->name="External Assets";root->method=externalAssets.baseline?"First-import comparison baseline":"Read-only current snapshots";
 for(auto& [key,f]:externalAssets.files)root->children.push_back(externalAssets.get(key));
 caw_layout();insert(*root,TVI_ROOT);
 SendMessageA(files,LB_SETCURSEL,0,0);
 external_update_controls();
 for(auto& n:root->children)if(external_key(n.name)==selectKey){
  if(auto item=external_find_item(TreeView_GetRoot(tree),&n))TreeView_SelectItem(tree,item);else preview(&n);
  external_update_controls();return;
 }
 if(auto group=externalCategoryItems[external_current_category()])TreeView_SelectItem(tree,group);
 else preview(root.get());
 info("External Assets: choose a category, then Import external files or drop files here.");
 external_update_controls();
}
// A regular modal list replaces chained TrackPopupMenu calls, which could
// dismiss immediately when opened from a menu command.
struct ExternalChoice {const std::vector<std::string>* labels;int value=-1;};
static INT_PTR CALLBACK external_choice_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto* choice=reinterpret_cast<ExternalChoice*>(GetWindowLongPtrA(h,DWLP_USER));
 if(m==WM_INITDIALOG){
  choice=reinterpret_cast<ExternalChoice*>(l);SetWindowLongPtrA(h,DWLP_USER,l);SetWindowTextA(h,"External Asset Tester");
  SetWindowPos(h,nullptr,0,0,ui_px(480),ui_px(440),SWP_NOMOVE|SWP_NOZORDER);
  auto list=uiCreate("LISTBOX","",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL|WS_TABSTOP|LBS_NOTIFY,12,12,440,340,h,(HMENU)121,nullptr,nullptr);
  for(auto& label:*choice->labels)SendMessageA(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
  SendMessageA(list,LB_SETCURSEL,0,0);
  uiCreate("BUTTON","OK",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,250,362,94,28,h,(HMENU)IDOK,nullptr,nullptr);
  uiCreate("BUTTON","Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,356,362,94,28,h,(HMENU)IDCANCEL,nullptr,nullptr);
  SetFocus(list);
  if(externalSmoke&&externalSmokeOptionChoice>=0){SendMessageA(list,LB_SETCURSEL,externalSmokeOptionChoice,0);externalSmokeOptionChoice=-1;PostMessageA(h,WM_COMMAND,MAKEWPARAM(IDOK,BN_CLICKED),0);}
  return FALSE;
 }
 if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(w)==IDCANCEL)){EndDialog(h,IDCANCEL);return TRUE;}
 if(m==WM_COMMAND&&choice&&(LOWORD(w)==IDOK||(LOWORD(w)==121&&HIWORD(w)==LBN_DBLCLK))){
  auto v=SendDlgItemMessageA(h,121,LB_GETCURSEL,0,0);if(v!=LB_ERR){choice->value=int(v);EndDialog(h,IDOK);}return TRUE;
 }
 return FALSE;
}
static int external_popup(HWND h,const std::vector<std::string>& labels){
 if(labels.empty())return -1;
 ExternalChoice choice{&labels};
 struct alignas(DWORD) Template{DLGTEMPLATE dlg;WORD menu,cls,title;};Template t{};t.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;t.dlg.cx=260;t.dlg.cy=230;
 if(DialogBoxIndirectParamW(GetModuleHandleA(nullptr),&t.dlg,h,external_choice_proc,reinterpret_cast<LPARAM>(&choice))==IDOK)return choice.value;
 return -1;
}
static std::vector<std::filesystem::path> external_dialog(HWND h){
 if(externalSmoke){auto paths=std::move(externalSmokePaths);externalSmokePaths.clear();return paths;}
 std::vector<wchar_t> buffer(65536);OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=h;f.lpstrFile=buffer.data();f.nMaxFile=DWORD(buffer.size());
 f.lpstrFilter=L"Mayhem external assets (.p3o, .ptl, .tim, .shpp, .psh, .pmc, .pmo, .pal)\0*.p3o;*.ptl;*.tim;*.shpp;*.psh;*.pmc;*.pmo;*.pal\0All files\0*.*\0";
 f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR|OFN_ALLOWMULTISELECT|OFN_EXPLORER;
 if(!GetOpenFileNameW(&f)){auto err=CommDlgExtendedError();if(err)throw std::runtime_error("External file dialog failed: "+std::to_string(err));return {};}
 auto first=std::wstring(buffer.data());auto* p=buffer.data()+first.size()+1;
 if(!*p)return {std::filesystem::path(first)};
 std::vector<std::filesystem::path> result;for(;*p;p+=wcslen(p)+1)result.emplace_back(std::filesystem::path(first)/p);return result;
}
static void external_import(const std::vector<std::filesystem::path>& paths,unsigned category){
 std::string last,errors;size_t imported=0;
 for(auto& p:paths)try{
  auto key=externalAssets.add(p,category);if(last.empty()||external_extension(key)==".p3o")last=key;++imported;
 }catch(const std::exception& e){errors+=p.filename().string()+": "+e.what()+"\n";}
 if(imported)show_external(last);
 if(!errors.empty()){if(externalSmoke)externalSmokeError=errors;else MessageBoxA(win,errors.c_str(),"External import diagnostics",MB_OK|MB_ICONWARNING);}
}
static void external_import_drop(HDROP drop,HWND source){
 // DragQueryPoint is relative to the accepting HWND, not always the main window.
 POINT pt{};bool client=DragQueryPoint(drop,&pt)!=FALSE;
 unsigned category=external_current_category();
 if(client&&external_active()){
  MapWindowPoints(source,tree,&pt,1);RECT rect{};GetClientRect(tree,&rect);
  if(PtInRect(&rect,pt)){TVHITTESTINFO hit{};hit.pt=pt;TreeView_HitTest(tree,&hit);
   auto c=external_category_for_item(hit.hItem);if(c>=0)category=unsigned(c);}
 }
 struct DropGuard{HDROP handle;~DropGuard(){if(handle)DragFinish(handle);}} guard{drop};
 std::vector<std::filesystem::path> paths;auto n=DragQueryFileW(drop,0xffffffff,nullptr,0);
 for(UINT i=0;i<n&&i<256;++i){auto len=DragQueryFileW(drop,i,nullptr,0);std::wstring p(len+1,L'\0');DragQueryFileW(drop,i,p.data(),len+1);p.resize(len);paths.emplace_back(p);}
 DragFinish(drop);guard.handle=nullptr;SendMessageA(externalCategoryCombo,CB_SETCURSEL,category,0);external_import(paths,category);
}
struct ExternalInput {std::string caption,prompt,value;};
static INT_PTR CALLBACK external_input_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 auto* ed=reinterpret_cast<ExternalInput*>(GetWindowLongPtrA(h,DWLP_USER));
 if(m==WM_INITDIALOG){
  ed=reinterpret_cast<ExternalInput*>(l);SetWindowLongPtrA(h,DWLP_USER,l);SetWindowTextA(h,ed->caption.c_str());
  SetWindowPos(h,nullptr,0,0,ui_px(510),ui_px(160),SWP_NOMOVE|SWP_NOZORDER);
  uiCreate("STATIC",ed->prompt.c_str(),WS_CHILD|WS_VISIBLE,12,10,470,38,h,nullptr,nullptr,nullptr);
  auto e=uiCreate("EDIT",ed->value.c_str(),WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,12,47,470,26,h,(HMENU)120,nullptr,nullptr);
  uiCreate("BUTTON","OK",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,284,84,94,28,h,(HMENU)IDOK,nullptr,nullptr);
  uiCreate("BUTTON","Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,388,84,94,28,h,(HMENU)IDCANCEL,nullptr,nullptr);
  SetFocus(e);SendMessageA(e,EM_SETSEL,0,-1);return FALSE;
 }
 if(m==WM_CLOSE||(m==WM_COMMAND&&LOWORD(w)==IDCANCEL)){EndDialog(h,IDCANCEL);return TRUE;}
 if(m==WM_COMMAND&&LOWORD(w)==IDOK&&ed){char b[512]{};GetDlgItemTextA(h,120,b,512);ed->value=b;EndDialog(h,IDOK);return TRUE;}
 return FALSE;
}
static std::optional<std::string> external_input(HWND h,std::string caption,std::string prompt,std::string value){
 ExternalInput ed{std::move(caption),std::move(prompt),std::move(value)};
 struct alignas(DWORD) Template{DLGTEMPLATE dlg;WORD menu,cls,title;};Template t{};t.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;t.dlg.cx=280;t.dlg.cy=90;
 if(DialogBoxIndirectParamW(GetModuleHandleA(nullptr),&t.dlg,h,external_input_proc,reinterpret_cast<LPARAM>(&ed))==IDOK)return ed.value;return {};
}
static std::optional<std::string> external_pick(HWND h,std::initializer_list<std::string_view> extensions,bool none=true){
 std::vector<std::string> labels,keys;if(none){labels.push_back("Automatic / none");keys.emplace_back();}
 for(auto& [k,f]:externalAssets.files)if(std::find(extensions.begin(),extensions.end(),external_extension(k))!=extensions.end()){labels.push_back(f.current.name);keys.push_back(k);}
 if(labels.empty()){info("Import matching external files first.");return {};}
 auto i=external_popup(h,labels);if(i<0)return {};return keys[size_t(i)];
}
static void external_prune_scene(const std::string& key){
 auto id=external_slot_key(key);
 for(auto& slot:sceneSlots){
  if(slot.model==id){slot.model.clear();slot.bank.clear();slot.row=0;}
  else if(slot.bank==id){slot.bank.clear();slot.row=0;slot.mode=mayhem::PmcSceneMode::Bind;}
 }
}
static void external_remove_selected(){
 auto key=selected_external_key();if(key.empty()){info("Select a top-level external file to remove.");return;}
 externalAssets.remove(key);external_prune_scene(key);show_external();
 info("Removed external snapshot; source file unchanged.");
}
static void external_clear(HWND h){
 if(externalAssets.files.empty())return;
 if(!externalSmoke&&MessageBoxA(h,"Clear imported snapshots and associations? Source files will not be changed.","External Assets",MB_OKCANCEL|MB_ICONQUESTION)!=IDOK)return;
 for(auto& [key,file]:externalAssets.files)external_prune_scene(key);
 externalAssets={};show_external();
}
static void external_reload(){auto key=selected_external_key();externalAssets.reload();show_external(key);}
static void external_import_selected(HWND h){external_import(external_dialog(h),external_current_category());}
static void external_context_menu(HWND h,POINT screen){
 if(!external_active())return;
 HTREEITEM item{};
 if(screen.x==-1&&screen.y==-1){
  item=TreeView_GetSelection(tree);RECT r{};if(item&&TreeView_GetItemRect(tree,item,&r,TRUE)){screen={r.left,r.bottom};ClientToScreen(tree,&screen);}else GetCursorPos(&screen);
 }else{POINT p=screen;ScreenToClient(tree,&p);TVHITTESTINFO hit{};hit.pt=p;TreeView_HitTest(tree,&hit);item=hit.hItem;}
 if(item)TreeView_SelectItem(tree,item);
 int c=external_category_for_item(item);if(c>=0)SendMessageA(externalCategoryCombo,CB_SETCURSEL,c,0);
 HMENU menu=CreatePopupMenu();if(!menu)throw std::runtime_error("Cannot create external category context menu");
 AppendMenuA(menu,MF_STRING,EXT_IMPORT,"Import files here...");
 AppendMenuA(menu,MF_STRING|(!externalAssets.files.empty()?0:MF_GRAYED),EXT_RELOAD,"Reload external files");
 AppendMenuA(menu,MF_STRING|(!selected_external_key().empty()?0:MF_GRAYED),EXT_REMOVE,"Remove selected asset");
 AppendMenuA(menu,MF_STRING|(!externalAssets.files.empty()?0:MF_GRAYED),EXT_CLEAR,"Clear external assets");
 AppendMenuA(menu,MF_SEPARATOR,0,nullptr);AppendMenuA(menu,MF_STRING,EXT_OPTIONS,"External asset options...");
 auto cmd=externalSmoke?externalSmokeContextCommand:unsigned(TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,screen.x,screen.y,0,h,nullptr));
 DestroyMenu(menu);
 if(cmd)SendMessageA(h,WM_COMMAND,MAKEWPARAM(cmd,0),0);
}
static LRESULT CALLBACK external_drop_subclass(HWND h,UINT msg,WPARAM w,LPARAM l,UINT_PTR id,DWORD_PTR){
 if(msg==WM_DROPFILES){try{external_import_drop(reinterpret_cast<HDROP>(w),h);}catch(const std::exception& e){error(e);}return 0;}
 if(msg==WM_NCDESTROY)RemoveWindowSubclass(h,external_drop_subclass,id);
 return DefSubclassProc(h,msg,w,l);
}
static void external_menu(HWND h){
 std::vector<std::string> commands={"Import files...","Show External Assets","Reload files (keep first-import baseline)","Toggle original / modified comparison","Associate model PTL...","Associate model PMC...","Associate model PMO...","Associate rigid prop model...","Set PMO prop family...","Set material override...","Clear material overrides","Set native CAW recipe...","Select preview CLUT / external palette...","Show external diagnostics","Clear external workspace"};
 int a=external_popup(h,commands);if(a<0)return;
 auto key=selected_external_key();bool model=!key.empty()&&external_extension(key)==".p3o";
 if(a==0){external_import_selected(h);return;}
 if(a==1){show_external();return;}
 if(a==2){external_reload();return;}
 if(a==3){externalAssets.baseline=!externalAssets.baseline;show_external(key);return;}
 if(a==14){external_clear(h);return;}
 if(a==12){
  if(!external_active()||!selected||is_model_name(selected->name)){info("Select an external TIM, SHPP record/container or palette first.");return;}
  auto value=external_input(h,"CLUT selection","Enter embedded CLUT index, external palette row (zero-based)","0 0");if(!value)return;
  std::istringstream in(*value);unsigned clut,row;if(!(in>>clut>>row)||clut>4095||row>4095)throw std::runtime_error("Invalid palette selection");
  auto pal=external_pick(h,{".pal"});if(!pal)return;externalPreview.clut=clut;externalPreview.paletteRow=row;externalPreview.palette=*pal;preview(selected);return;
 }
 if(a==13){
  std::ostringstream out;out<<"External workspace: "<<externalAssets.files.size()<<" files | "<<(externalAssets.baseline?"first import":"current")<<"\n";
  for(auto& [k,f]:externalAssets.files){
   out<<f.current.name<<" | "<<f.current.original.size()<<" bytes | "<<f.current.method<<" | "<<(f.current.original==f.original.original?"unchanged":"modified from first import")<<"\n";
   if(external_extension(k)==".p3o"){auto i=externalAssets.models.find(k);ExternalModelSettings empty;auto& m=i==externalAssets.models.end()?empty:i->second;
    out<<"  PTL: "<<externalAssets.association(k,m.ptl,".ptl")<<" | PMC: "<<externalAssets.association(k,m.pmc,".pmc")<<" | PMO: "<<externalAssets.association(k,m.pmo,".pmo")<<" | "<<m.overrides.size()<<" overrides\n";
   }
  }
  MessageBoxA(h,out.str().c_str(),"External asset diagnostics (Ctrl+C copies)",MB_OK|MB_ICONINFORMATION);return;
 }
 if(!model){info("Select a top-level external .p3o model first.");return;}
 auto s=externalAssets.models[key];
 if(a>=4&&a<=7){
  auto pick=a==4?external_pick(h,{".ptl"}):a==5?external_pick(h,{".pmc"}):a==6?external_pick(h,{".pmo"}):external_pick(h,{".p3o"});
  if(!pick)return;
  if(a==4)s.ptl=*pick;else if(a==5)s.pmc=*pick;else if(a==6)s.pmo=*pick;else s.prop=*pick;
 }else if(a==8){
  auto i=external_popup(h,{"Automatic (native filename)","Bat (B)","Chair (C)","Belt (T)"});if(i<0)return;s.propFamily="\0BCT"[i];
 }else if(a==9){
  auto pick=external_pick(h,{".tim",".shpp",".psh",".ptl"},false);if(!pick)return;
  auto v=external_input(h,"Material override","Slot, texture record, embedded CLUT, palette row, indexed CAW overlay (0/1)","0 0 0 0 0");if(!v)return;
  std::istringstream in(*v);unsigned slot,rec,clut,row,overlay;
  if(!(in>>slot>>rec>>clut>>row>>overlay)||slot>1023||rec>100000||clut>4095||row>4095||overlay>1)throw std::runtime_error("Invalid override parameters");
  auto pal=external_pick(h,{".pal"});if(!pal)return;
  ExternalTextureRef ref{*pick,rec,clut,*pal,row,overlay!=0};
  if(ref.indexedOverlay&&s.cawPreset.empty())throw std::runtime_error("Select a native CAW recipe before using an indexed overlay");
  if(!ref.indexedOverlay)external_texture(externalAssets.get(ref.key),ref.record,ref.clut,ref.palette.empty()?nullptr:&externalAssets.get(ref.palette),ref.paletteRow);
  s.overrides[slot]=std::move(ref);
 }else if(a==10)s.overrides.clear();
 else if(a==11){
  std::vector<std::string> labels={"None (ordinary PTL preview)"};for(auto* r:caw_all_recipes())labels.push_back(r->key);
  auto i=external_popup(h,labels);if(i<0)return;
  if(!i)s.cawPreset.clear();else{
   auto v=external_input(h,"Native CAW composition","Hair index (0-7), working CLUT (1-6; fixed presets require original palette)","0 1");if(!v)return;
   std::istringstream in(*v);if(!(in>>s.hair>>s.palette)||s.hair>7||s.palette<1||s.palette>6)throw std::runtime_error("Invalid CAW selectors");
   s.cawPreset="caw:"+labels[size_t(i)];
  }
 }
 auto old=externalAssets.models[key];externalAssets.models[key]=s;
 try{external_textures(key,mayhem::decodeObjP3O(externalAssets.get(key).original));}catch(...){externalAssets.models[key]=std::move(old);throw;}
 show_external(key);
}

static void palette_colour_info(unsigned index){
 int p=virtual_palette_index(selected);if(p<0||index>=256)return;
 auto c=caw_colour(selected->original,index);std::ostringstream out;
 out<<"Index "<<index<<" | word 0x"<<std::hex<<std::uppercase<<std::setw(4)<<std::setfill('0')<<c.word
    <<std::dec<<" | RGB555 "<<c.r<<", "<<c.g<<", "<<c.b<<" | STP "<<c.stp;
 if(!c.word)out<<" | zero / transparent";
 else if(c.word==0x8000)out<<" | STP black";
 SetWindowTextA(frameLabel,out.str().c_str());SendMessageA(paletteIndex,CB_SETCURSEL,index,0);redraw_preview();
}
static std::vector<mayhem::ObjTexture> external_textures(const std::string& key,const mayhem::ObjModel& model){
 const ResourceNode* archive=nullptr;std::optional<ResourceNode> ptl;
 auto it=externalAssets.models.find(key);
 if(it!=externalAssets.models.end()&&!it->second.cawPreset.empty()){
  archive=&scene_caw_archive();
  if(disc&&externalAssets.association(key,it->second.ptl,".ptl").empty()){
   auto bytes=disc->read("MOTEX.BIG");for(auto e:big_entries(bytes,true))if(lower_asset(e.name)=="at_psx.ptl"){
    TraversalBudget budget;ptl=resource_tree(e.name,std::span<const uint8_t>(bytes).subspan(e.offset,e.size),budget);break;
   }
  }
 }
 return external_model_textures(externalAssets,key,model,archive,ptl?&*ptl:nullptr);
}
static std::vector<wcw::Image> read_model_preview_textures(const ResourceNode& model){
 if(external_active()){
  std::vector<Image> images;for(auto& t:external_textures(external_key(model.name),mayhem::decodeObjP3O(model.original)))images.push_back(std::move(t.image));return images;
 }

 if(caw_composition_recipe(model.name))return scene_asset(model.name).textures;
 std::vector<wcw::Image> images;
 if(!root||lower_asset(root->name)!="motex.big")return images;
 std::vector<mayhem::ObjTexture> namedTextures;
 const std::string modelKey=lower_asset(model.name);
 auto link=model_textures.find(modelKey);
 std::string textureKey=link!=model_textures.end()?lower_asset(link->second):
   lower_asset(std::filesystem::path(model.name).stem().string()+".ptl");
 for(const auto& resource:root->children){
  if(lower_asset(resource.name)!=textureKey||resource.method!="PTL")continue;
  for(const auto& part:resource.children){
   try{
    if(part.original.size()<4||tex_le(part.original,0,4)!=16)continue;
    auto decoded=decode_tim(part.original);
    if(!decoded.width||!decoded.height)throw std::runtime_error("Empty TIM");
    namedTextures.push_back({part.name,std::move(decoded)});
   }catch(const std::exception&){namedTextures.push_back({part.name,{}});}
  }
  break;
 }
 auto bound=mayhem::objBindPtlTextures(mayhem::decodeObjP3O(model.original,false),std::move(namedTextures));
 for(auto& t:bound)images.push_back(std::move(t.image));
 return images;
}
static void load_model_preview_textures(const ResourceNode& model){modelTextureImages=read_model_preview_textures(model);modelMipChains.clear();motionBaseTextureCount=modelTextureImages.size();invalidate_scene();}
// List PMC banks on the mounted disc without modifying it. Model
// names are suggestions only; the user can inspect any bank/record explicitly.
static void load_motion_catalog(){
 if(motionCatalogLoaded)return;
 motionCatalogLoaded=true;
 if(!disc){motionProfileNote="No mounted disc: retail default PMC profile";}else{
 try{
  motionData=disc->read("DATA.BIG");
  for(auto e:big_entries(motionData,true)){
   if(lower_asset(e.name).ends_with(".pmc"))motionBanks.push_back(e);
   if(lower_asset(e.name)=="wpn1_pw.pmo")try{motionPropRows=mayhem::inspectPmo(std::span<const uint8_t>(motionData).subspan(e.offset,e.size));motionPropBank=e;}catch(const std::exception&){motionPropRows.clear();motionPropBank.reset();}
   if(lower_asset(e.name)=="wrestler.pch")try{auto bytes=std::span<const uint8_t>(motionData).subspan(e.offset,e.size);motionMetadata=mayhem::inspectPmcMetadata(bytes);motionRoles=mayhem::inspectPmcRosterRoles(bytes);if(disc->prototype&&(motionMetadata.size()!=564||motionRoles.size()!=56)){motionMetadata.clear();motionRoles.clear();}}catch(const std::exception&){motionMetadata.clear();motionRoles.clear();}
  }
  std::sort(motionBanks.begin(),motionBanks.end(),[](const auto& a,const auto& b){return lower_asset(a.name)<lower_asset(b.name);});
 }catch(const std::exception& e){motionProfileNote=e.what();motionData.clear();motionBanks.clear();}
 try{
  auto game=disc->read("GAME.OVR");
  if(!disc->prototype)try{motionPropSlots=mayhem::pmoRetailModelSlots(game);}catch(const std::exception&){}
  motionContextRules=mayhem::inspectPmcContextRules(game,disc->prototype);
  auto exe=disc->read(disc->prototype?"PSX.EXE":"SLUS_009.63");
  motionContextRules->controllerPadVerified=mayhem::pmcVerifyDefaultController(exe,disc->prototype);
  motionContextRules->reversalExeVerified=mayhem::pmcVerifyReversalExecutable(exe,disc->prototype);
  motionContextRules->abilityExeVerified=mayhem::pmcVerifyAbilityExecutable(exe,disc->prototype);
  try{for(auto e:big_entries(motionData,true))if(lower_asset(e.name)=="wrestler.pch"){
   motionContextRules->reversalTable=mayhem::inspectPmcReversalTable(std::span<const uint8_t>(motionData).subspan(e.offset,e.size));break;
  }}catch(const std::exception&){motionContextRules->reversalTable.reset();}
 }catch(const std::exception&){motionContextRules.reset();}
 try{
  auto fluff=disc->read("FLUFF.OVR");
  verifiedPrototypeIdleCycle=disc->prototype&&mayhem::pmcVerifiedPrototypeIdleCycle(fluff);
  motionTitles=mayhem::inspectPmcFinisherTitles(fluff);
 }catch(const std::exception&){motionTitles.clear();}
 try{
  auto front=disc->read("FE_MAIN.BIG");
  for(auto e:big_entries(front,true))if(lower_asset(e.name)=="stats.psx"){
   motionRosterTitles=mayhem::inspectPmcRosterTitles(std::span<const uint8_t>(front).subspan(e.offset,e.size),motionRoles);break;
  }
 }catch(const std::exception&){motionRosterTitles.clear();}

 try{
  if(disc->prototype){
   motionProfile=mayhem::pmcProfileFromPrototypeExe(disc->read("PSX.EXE"));
   motionProfileNote="July prototype native decoder / channel maps verified; Q12 pose preview (WIP)";
  }else{
   motionProfile=mayhem::pmcProfileFromExe(disc->read("SLUS_009.63"));
   motionProfileNote=motionProfile.scaleFromExecutable?"Retail executable channel map and scale":"Retail channel map; verified retail default scale";
  }
 }catch(const std::exception& e){
  if(disc->prototype){motionProfile=mayhem::pmcPrototypePreviewProfile();motionProfileNote=std::string("Prototype compatibility preview (WIP): identity map / scale 336; executable not confirmed: ")+e.what();}
  else{motionProfile={};motionProfileNote=std::string("Verified retail default map and scale; executable not confirmed: ")+e.what();}
 }

 }
 for(auto& [key,f]:externalAssets.files)if(external_extension(key)==".pmc"){
  const auto& b=externalAssets.get(key).original;auto offset=motionData.size();motionData.insert(motionData.end(),b.begin(),b.end());motionBanks.push_back({"external:"+key,offset,b.size()});
 }
}
static std::string external_bank_native(std::string s){return s.starts_with("external:")?s.substr(9):s;}
static std::span<const uint8_t> motion_bank_bytes(){
 auto index=SendMessageA(motionBank,CB_GETCURSEL,0,0);
 if(index<=0||size_t(index)>motionBanks.size())return {};
 const auto& e=motionBanks[size_t(index-1)];
 return std::span<const uint8_t>(motionData).subspan(e.offset,e.size);
}
static std::string motion_bank_name(){
 auto index=SendMessageA(motionBank,CB_GETCURSEL,0,0);
 return index>0&&size_t(index)<=motionBanks.size()?motionBanks[size_t(index-1)].name:"";
}
static void filter_motion_clips(bool preserveSelection=true){
 auto oldIndex=SendMessageA(motionClip,CB_GETCURSEL,0,0);
 std::optional<size_t> previous;
 if(preserveSelection&&oldIndex>0&&size_t(oldIndex)<=motionVisibleEntries.size())previous=motionVisibleEntries[size_t(oldIndex-1)];
 auto category=SendMessageA(motionCategory,CB_GETCURSEL,0,0);
 auto filter=category>=0&&size_t(category)<mayhem::pmcCategoryNames.size()?mayhem::PmcCategory(category):mayhem::PmcCategory::All;
 auto bank=motion_bank_name();
 static const mayhem::PmcMetadataTable noMetadata;
 const auto& metadata=bank.starts_with("external:")?noMetadata:mayhem::pmcMetadataForBank(bank,motionMetadata,motionProfile.prototype);
 auto typeIndex=SendMessageA(motionType,CB_GETCURSEL,0,0);
 auto type=typeIndex>=0&&size_t(typeIndex)<mayhem::pmcMoveTypeNames.size()?mayhem::PmcMoveType(typeIndex):mayhem::PmcMoveType::All;
 auto participantIndex=SendMessageA(motionParticipants,CB_GETCURSEL,0,0);
 auto participants=participantIndex>=0&&size_t(participantIndex)<mayhem::pmcParticipantNames.size()?mayhem::PmcParticipants(participantIndex):mayhem::PmcParticipants::All;
 motionVisibleEntries=mayhem::pmcFilteredEntries(bank,motionDirectory,filter,metadata,motionRoles,type,participants,motionProfile.fromExecutable&&motionContextRules?&*motionContextRules:nullptr);
 char search[256]{};if(motionSearch)GetWindowTextA(motionSearch,search,sizeof(search));
 if(*search)std::erase_if(motionVisibleEntries,[&](size_t j){const auto& e=motionDirectory.entries[j];return !mayhem::pmcVisualSearch(search,e.label,j<motionVisualNames.size()?motionVisualNames[j]:nullptr,mayhem::pmcRosterFinisherTitle(bank,e,motionRoles,motionRosterTitles),mayhem::pmcFinisherTitle(bank,e,motionRoles,motionTitles));});
 if(motionStandalone)std::erase_if(motionVisibleEntries,[&](size_t j){
  const auto* rows=&motionPropRows;std::vector<mayhem::PmoEntry> local;
  if(external_active()&&selected){auto k=external_key(selected->name);auto i=externalAssets.models.find(k);auto p=externalAssets.association(k,i==externalAssets.models.end()?"":i->second.pmo,".pmo");if(!p.empty()){local=mayhem::inspectPmo(externalAssets.get(p).original);rows=&local;}}
  auto p=rows==&motionPropRows?mayhem::matchingPmo(*rows,external_bank_native(lower_asset(bank)),motionDirectory.entries[j]):external_matching_pmo(*rows,motionDirectory.entries[j]);return !p||p->family()!=motionStandalone;
 });
 SendMessageA(motionClip,CB_RESETCONTENT,0,0);
 SendMessageA(motionClip,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Bind pose (static)"));
 for(auto j:motionVisibleEntries){
  const auto& e=motionDirectory.entries[j];std::string label;
  if(e.valid)label=e.hasId?((e.label.empty()?"Record":e.label)+std::string(" | ID ")+std::to_string(e.id)+" (#"+std::to_string(j+1)+")"):"Record "+std::to_string(j+1)+" (no ID)";
  else label="Unavailable record "+std::to_string(j+1);
  if(j<motionVisualNames.size()&&motionVisualNames[j]){const auto& v=*motionVisualNames[j];label=std::string(v.name)+" ["+std::string(v.confidence)+"] | "+label;}
  if(e.valid&&mayhem::pmcLegacyBank(bank))label+=" [legacy]";
  if(e.valid&&mayhem::pmcAlternateBank(bank))label+=" [alternate preview]";
  auto c=mayhem::classifyPmc(bank,e,metadata,motionRoles);
  label+=" | "+std::string(mayhem::pmcCategoryNames[size_t(c.category)]);
  if(std::string_view(c.evidence).find("candidate")!=std::string_view::npos)label+=" (?)";
  auto tags=mayhem::pmcMoveTypeMask(bank,e,metadata)|mayhem::pmcControlMask(bank,e,metadata,motionRoles,motionProfile.fromExecutable&&motionContextRules?&*motionContextRules:nullptr);
  label+=" | "+mayhem::pmcMoveTypeLabel(tags);
  label+=" | "+std::string(mayhem::pmcParticipantNames[size_t(mayhem::classifyPmcParticipants(bank,e,metadata))]);
  if(c.category==mayhem::PmcCategory::Finisher){
   auto roster=mayhem::pmcRosterFinisherTitle(bank,e,motionRoles,motionRosterTitles);
   auto caw=mayhem::pmcFinisherTitle(bank,e,motionRoles,motionTitles);
   label+=" | Roster: "+(roster.empty()?"Unavailable":roster)+" | CAW: "+(caw.empty()?"Unavailable":caw);
   if(!roster.empty()&&!caw.empty()&&roster!=caw)label+=" [titles differ]";
  }
  SendMessageA(motionClip,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
 }
 // Preserve the decoded clip, elapsed clock, paired pose and prop when still visible.
 auto keep=previous?std::find(motionVisibleEntries.begin(),motionVisibleEntries.end(),*previous):motionVisibleEntries.end();
 if(keep!=motionVisibleEntries.end()){
  SendMessageA(motionClip,CB_SETCURSEL,1+std::distance(motionVisibleEntries.begin(),keep),0);
 }else{
  stop_motion();activeMotion.reset();pairedMotion.reset();rosterIdleAlternate.reset();clear_motion_prop();motionTick=0;motionError.clear();
  if(motionPair)SendMessageA(motionPair,BM_SETCHECK,BST_UNCHECKED,0);
  SendMessageA(motionClip,CB_SETCURSEL,0,0);
 }
 EnableWindow(motionClip,!motionVisibleEntries.empty());SendMessageA(motionClip,CB_SETDROPPEDWIDTH,ui_px(900),0);
 motion_buttons();
}
static void select_motion_bank(){
 motionDirectory={};motionVisualNames.clear();SendMessageA(motionCategory,CB_SETCURSEL,0,0);SendMessageA(motionType,CB_SETCURSEL,0,0);SendMessageA(motionParticipants,CB_SETCURSEL,0,0);
 auto bytes=motion_bank_bytes();std::string error;
 if(!bytes.empty())try{motionDirectory=mayhem::inspectPmcBank(bytes,external_bank_native(motion_bank_name()),motionProfile);}catch(const std::exception& e){error=e.what();}
 if(!bytes.empty())try{const auto bank=motion_bank_name();motionVisualNames=mayhem::pmcVisualBankNames(bank,bytes,motionDirectory,mayhem::pmcMetadataForBank(bank,motionMetadata,motionProfile.prototype),motionProfile);}catch(const std::exception&){motionVisualNames.clear();}
 EnableWindow(motionCategory,!motionDirectory.entries.empty());EnableWindow(motionType,!motionDirectory.entries.empty());EnableWindow(motionParticipants,!motionDirectory.entries.empty());
 filter_motion_clips(false);motionError=std::move(error);
}
static void select_motion_clip();
static void setup_motion_model(const ResourceNode& n){
 if(!bindModel)return;
 auto key=external_active()?external_key(n.name):std::string{};
 auto settings=externalAssets.models.find(key);
 const ExternalModelSettings* ext=settings==externalAssets.models.end()?nullptr:&settings->second;
 if(!bindModel->skeletalPose){motionStandalone=ext&&ext->propFamily?ext->propFamily:mayhem::pmoModelFamily(lower_asset(n.name));if(!motionStandalone){if(lower_asset(n.name)=="bg_psx.p3o")motionError="Static Goldberg model; select GO_psx.p3o for the animated roster idle";return;}}
 load_motion_catalog();
 if(motionStandalone&&!motionPropBank&&!(ext&&!ext->pmo.empty())&&externalAssets.matching(key,".pmo").empty()){motionStandalone=0;return;}
 if(!motionStandalone){auto layout=mayhem::decodeP3OLayout(n.original);motionJointOffset=layout.sections[4];localModel=mayhem::decodeObjP3O(n.original,false);}
 SendMessageA(motionBank,CB_RESETCONTENT,0,0);
 SendMessageA(motionBank,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Choose PMC bank"));
 auto candidate=motionStandalone?(motionStandalone=='T'?"base_pw.pmc":"wpn_pw.pmc"):mayhem::pmcModelBank(n.name,native_model_banks);int suggested=0,rosterIdle=0,baseBank=0;
 if(external_active()){
  auto bank=externalAssets.association(key,ext?ext->pmc:"",".pmc");
  if(!bank.empty())candidate="external:"+bank;
 }
 for(size_t i=0;i<motionBanks.size();++i){
  const auto& e=motionBanks[i];bool match=lower_asset(e.name)==candidate;
  auto association=pmc_bank_label(e.name);
  auto display=e.name.starts_with("external:")?externalAssets.get(e.name.substr(9)).name+" [external]":e.name;
  auto label=display+(association.empty()?"":" ("+association+")")+(match?" [model match]":"");
  SendMessageA(motionBank,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
  if(match)suggested=int(i+1);
  if(!motionStandalone&&lower_asset(e.name)=="fluff.pmc")rosterIdle=int(i+1);
  if(lower_asset(e.name)=="base_pw.pmc")baseBank=int(i+1);
 }
 SendMessageA(motionBank,CB_SETCURSEL,external_active()&&suggested?suggested:rosterIdle?rosterIdle:(suggested?suggested:baseBank),0);EnableWindow(motionBank,!motionBanks.empty()&&(!motionStandalone||external_active()));
 select_motion_bank();
 if(external_active()&&suggested)return;
 if(!motionStandalone&&!rosterIdle){motionError="Roster idle bank fluff.pmc not available; select a manual PMC bank";return;}
 if(rosterIdle){
  if(auto row=mayhem::pmcRosterIdleRow(motionDirectory,motionProfile.prototype)){
   auto it=std::find(motionVisibleEntries.begin(),motionVisibleEntries.end(),*row);
   if(it!=motionVisibleEntries.end()){
    SendMessageA(motionClip,CB_SETCURSEL,1+std::distance(motionVisibleEntries.begin(),it),0);
    select_motion_clip();
    if(activeMotion&&verifiedPrototypeIdleCycle&&motionProfile.prototype&&!external_active()){
     if(auto other=mayhem::pmcRosterIdleIdRow(motionDirectory,0))try{
      rosterIdleAlternate=mayhem::decodePmcClip(motion_bank_bytes(),motionDirectory.entries[*other],motionProfile);
      motionDuration=primary_motion_span();
     }catch(const std::exception&){rosterIdleAlternate.reset();}
    }
    start_motion();return;
   }
  }
  // Do not silently fall back to a static pose or unrelated gameplay clip.
  if(motionError.empty())motionError=motionProfile.prototype?"Prototype FEIDLE2 missing/unavailable":"Retail FEIDLE1 missing/unavailable";
  return;
 }
}
static void select_motion_clip(){
 stop_motion();activeMotion.reset();pairedMotion.reset();rosterIdleAlternate.reset();clear_motion_prop();motionTick=0;motionError.clear();
 if(motionPair)SendMessageA(motionPair,BM_SETCHECK,BST_UNCHECKED,0);
 auto index=SendMessageA(motionClip,CB_GETCURSEL,0,0);
 if(index>0&&size_t(index)<=motionVisibleEntries.size())try{
  const auto& e=motionDirectory.entries[motionVisibleEntries[size_t(index-1)]];
  if(!e.valid)throw std::runtime_error(e.error);
  activeMotion=mayhem::decodePmcClip(motion_bank_bytes(),e,motionProfile);
  bool externalPmo=false;
  if(external_active()&&selected){
   auto k=external_key(selected->name);auto i=externalAssets.models.find(k);auto* settings=i==externalAssets.models.end()?nullptr:&i->second;
   auto p=externalAssets.association(k,settings?settings->pmo:"",".pmo");
   if(!p.empty()){
    externalPmo=true;auto& bytes=externalAssets.get(p).original;auto rows=mayhem::inspectPmo(bytes);
    if(auto prop=external_matching_pmo(rows,e)){
     activePropMotion=mayhem::decodePmo(bytes,*prop,*activeMotion);
     if(!motionStandalone&&settings&&!settings->prop.empty()){
      const auto& n=externalAssets.get(settings->prop);motionPropModel=mayhem::decodeObjP3O(n.original);
      if(motionPropModel->skeletalPose)throw std::runtime_error("PMO attachment must be rigid");
      auto textures=external_textures(settings->prop,*motionPropModel);motionPrimaryPropCount=textures.size();
      for(auto& t:textures)modelTextureImages.push_back(std::move(t.image));modelMipChains.clear();
      motionPropName=external_slot_key(n.name);SendMessageA(motionPair,BM_SETCHECK,BST_CHECKED,0);
     }
    }else motionError="External PMO has no matching native PMC label, ID and family";
   }
  }
  if(!externalPmo&&motionPropBank)if(auto prop=mayhem::matchingPmo(motionPropRows,external_bank_native(lower_asset(motion_bank_name())),e)){
   try{
    activePropMotion=mayhem::decodePmo(std::span<const uint8_t>(motionData).subspan(motionPropBank->offset,motionPropBank->size),*prop,*activeMotion);
    if(!motionStandalone&&root&&lower_asset(root->name)=="motex.big"){
     std::string name(mayhem::pmoPreviewModel(prop->family()));
     if(motionPropSlots){
      // Native types 0 chair, 1 black bat, 13 championship belt.
      unsigned type=prop->family()=='C'?0:prop->family()=='B'?1:13;
      auto linked=model_slot_names.find((*motionPropSlots)[type]);
      if(linked!=model_slot_names.end()&&mayhem::pmoModelFamily(linked->second)==prop->family()){
       name=linked->second;motionNativePropLink=true;
      }
     }
     for(const auto& resource:root->children)if(lower_asset(resource.name)==name){
      motionPropModel=mayhem::decodeObjP3O(resource.original);
      auto textures=read_model_preview_textures(resource);
      motionPrimaryPropCount=textures.size();modelTextureImages.insert(modelTextureImages.end(),std::make_move_iterator(textures.begin()),std::make_move_iterator(textures.end()));modelMipChains.clear();
      motionPropName=resource.name;SendMessageA(motionPair,BM_SETCHECK,BST_CHECKED,0);break;
     }
    }
   }catch(const std::exception& ex){clear_motion_prop();motionError=ex.what();}
  }
  if(!motionStandalone&&!activePropMotion&&!motion_bank_name().starts_with("external:")&&lower_asset(motion_bank_name())!="fluff.pmc")if(auto row=mayhem::pmcPairedRow(motionDirectory,motionVisibleEntries[size_t(index-1)],mayhem::pmcMetadataForBank(motion_bank_name(),motionMetadata,motionProfile.prototype))){
   try{auto pair=mayhem::decodePmcClip(motion_bank_bytes(),motionDirectory.entries[*row],motionProfile);
    pairedMotion=std::move(pair);
   }catch(const std::exception&){}
  }
 }catch(const std::exception& e){motionError=e.what();clear_motion_prop();}
 motionDuration=activeMotion?activeMotion->duration:1;motion_buttons();
}
static std::string motion_caption(){
 if(!activeMotion)return {};
 auto row=SendMessageA(motionClip,CB_GETCURSEL,0,0);
 if(row<=0||size_t(row)>motionVisibleEntries.size())return "PMC";
 auto index=motionVisibleEntries[size_t(row-1)];
 if(rosterIdleAlternate){unsigned sampleTick=motionTick;auto* sampled=primary_motion_sample(sampleTick);if(auto actual=mayhem::pmcRosterIdleIdRow(motionDirectory,sampled->id))index=*actual;}
 const auto& e=motionDirectory.entries[index];
 const auto& metadata=mayhem::pmcMetadataForBank(motion_bank_name(),motionMetadata,motionProfile.prototype);
 auto c=mayhem::classifyPmc(motion_bank_name(),e,metadata,motionRoles);
 std::string caption=e.hasId?(e.label.empty()?"PMC":e.label)+std::string(" ID ")+std::to_string(e.id):"PMC record "+std::to_string(index+1);
 if(mayhem::pmcLegacyBank(motion_bank_name()))caption+=" | Legacy bank; not a native gameplay assignment";
 if(mayhem::pmcAlternateBank(motion_bank_name()))caption+=" | Alternate bank preview (loader unverified)";
 caption+=" | "+std::string(mayhem::pmcCategoryNames[size_t(c.category)])+" ("+c.evidence+")";
 if(c.category==mayhem::PmcCategory::Finisher){
  auto roster=mayhem::pmcRosterFinisherTitle(motion_bank_name(),e,motionRoles,motionRosterTitles);
  auto caw=mayhem::pmcFinisherTitle(motion_bank_name(),e,motionRoles,motionTitles);
  caption+=" | Roster finisher: "+(roster.empty()?"Unavailable":roster)+" | CAW finisher: "+(caw.empty()?"Unavailable":caw)+" | "+mayhem::pmcTitleComparison(roster,caw);
 }
 caption+=" | Move types: "+mayhem::pmcMoveTypeLabel(mayhem::pmcMoveTypeMask(motion_bank_name(),e,metadata))+" (candidate)";
 caption+=" | Participants: "+std::string(mayhem::pmcParticipantNames[size_t(mayhem::classifyPmcParticipants(motion_bank_name(),e,metadata))]);
 if(e.hasId&&e.id<metadata.size()&&lower_asset(motion_bank_name())!="fluff.pmc"){
  const auto& m=metadata[e.id];
  caption+=" | Native class "+std::to_string(m.actionClass);
  std::string response;
  for(auto id:m.responses)if(id>=0){if(!response.empty())response+=", ";response+=std::to_string(id);}
  if(!response.empty())caption+=" | Native response ID candidates: "+response;
 }
 if(activePropMotion){caption+=" | PMO "+activePropMotion->entry.label+(motionStandalone?" (rigid rotation only)":motionPropName.empty()?" (prop model unavailable)":" ("+motionPropName+(motionNativePropLink?"; native model slot, preview attachment)":"; candidate family attachment)"));if(activePropMotion->spillKeys)caption+=" | native cross-record key";}
 if(pairedMotion)caption+=" | Compare pair: response ID "+std::to_string(pairedMotion->id)+" ("+std::to_string(activeMotion->duration)+"/"+std::to_string(pairedMotion->duration)+" ticks; "+std::string(scenePairAlignedLast?"authored-frame alignment":"independent inspection")+")";
 if(rosterIdleAlternate)caption+=" | Verified July automatic idle cycle (FEIDLE2 / FEIDLE1)";
 return caption;
}
static bool preview_root_motion(){return motionRoot&&SendMessageA(motionRoot,BM_GETCHECK,0,0)==BST_CHECKED;}
// Modeless, read-only diagnostic snapshot. Refresh is explicit so selection
// and clipboard contents are not disrupted by the 30 Hz preview clock.
static HWND animationDiagnosticsWindow=nullptr;
static std::string animation_diagnostic_text(bool search=false){
 if(!motion_model_available()||!selected)return "Select an animated model and PMC bank in the asset browser.";
 std::optional<size_t> row;
 auto index=SendMessageA(motionClip,CB_GETCURSEL,0,0);
 if(index>0&&size_t(index)<=motionVisibleEntries.size())row=motionVisibleEntries[size_t(index-1)];
 auto expected=external_active()?std::string{}:mayhem::pmcModelBank(selected->name,native_model_banks);
 unsigned sampleTick=motionTick;const auto* sampled=activeMotion?&*activeMotion:nullptr;
 if(rosterIdleAlternate){sampled=primary_motion_sample(sampleTick);row=mayhem::pmcRosterIdleIdRow(motionDirectory,sampled->id);}
 auto text=mayhem::pmcDiagnosticReport(motion_bank_name(),expected,motionDirectory,row,motionProfile,
  motionMetadata,motionRoles,motionTitles,motionRosterTitles,sampled,
  pairedMotion?&*pairedMotion:nullptr,sampleTick,rosterIdleAlternate?sampled->duration:motionDuration,preview_root_motion(),motionContextRules?&*motionContextRules:nullptr);
 if(row)text+=mayhem::pmcVisualReport(*row<motionVisualNames.size()?motionVisualNames[*row]:nullptr);
 // An explicit scene opponent is only an inspection source. Native taunt
 // theft uses the linked opponent PCH plus the game's loaded-ID table.
 if(!external_active()&&sceneSlots[0].visible&&!sceneSlots[0].model.empty()){
  const auto opponent=mayhem::pmcModelBank(sceneSlots[0].model,native_model_banks);
  if(auto it=motionRoles.find(mayhem::pmcBankStem(opponent));it!=motionRoles.end()){
   text+="\nOpponent 1 contextual taunt source ("+opponent+"; manual scene slot):\n";
   text+=mayhem::pmcTauntSourceReport(it->second,nullptr);
   text+="Native opponent-table use is conditional; no bank switch or stolen-taunt playback implied.\n";
  }
 }
 if(rosterIdleAlternate)text+="July automatic idle cycle | scene tick "+std::to_string(motionTick)+" / "+std::to_string(motionDuration)+" | displayed record is the actual sampled phase.\n";
 text+=std::string("Native rotation mirror: ")+(motionProfile.mirrorFromExecutable?(scenePrimaryMirror?"on":"off"):"unavailable (executable not verified)")+(scenePairAlignedLast?"; shared pair uses native X root mirror.":"; standalone/independent root unchanged.")+"\n";
 text+="Authored pair alignment: "+std::string(sceneAuthoredPair?"enabled":"disabled")+" | native absolute-root anchors: "+(motionProfile.rootPlacementFromExecutable?"matched":"unavailable")+" | last draw: "+(scenePairAlignedLast?"shared authored frame":"independent / no eligible pair")+"\n";
 text="Model: "+selected->name+"\nProfile: "+motionProfileNote+"\n"+text;
 text+="Actual scene track samples (last draw):\n"+(scenePlaybackReport.empty()?std::string("none\n"):scenePlaybackReport);
 if(!sceneNote.empty())text+="Scene notice: "+sceneNote+"\n";
 if(!motionError.empty())text+="Preview error: "+motionError+"\n";
 if(row&&*row<motionDirectory.entries.size()&&motionDirectory.entries[*row].valid)try{
  auto bank=motion_bank_bytes();const auto& entry=motionDirectory.entries[*row];
  auto clip=mayhem::decodePmcClip(bank,entry,motionProfile);
  text+=mayhem::pmcIdentityReport(bank,entry,clip);
  if(search){
   mayhem::PmcIdentityScan results;size_t rejectedBanks=0;
   const auto selectedIndex=SendMessageA(motionBank,CB_GETCURSEL,0,0);
   for(size_t i=0;i<motionBanks.size();++i)try{
    const auto& source=motionBanks[i];
    auto bytes=std::span<const uint8_t>(motionData).subspan(source.offset,source.size);
    auto directory=mayhem::inspectPmcBank(bytes,external_bank_native(source.name),motionProfile);
    mayhem::pmcScanIdentityBank(results,source.name,bytes,directory,motionProfile,
     mayhem::pmcRecordBytes(bank,entry),clip,selectedIndex==int(i+1)?row:std::nullopt);
   }catch(const std::exception&){++rejectedBanks;}
   text+=mayhem::pmcIdentityScanReport(results);
   text+="Rejected banks: "+std::to_string(rejectedBanks)+"\n";
  }
 }catch(const std::exception& e){text+="PMC identity unavailable: "+std::string(e.what())+"\n";}
 else if(search)text+="Select a valid decoded PMC record before searching.\n";
 std::string windows;for(char c:text){if(c=='\n')windows+='\r';windows+=c;}return windows;
}
static void refresh_animation_diagnostics(HWND h,bool search=false){
 auto text=animation_diagnostic_text(search);SetWindowTextA(GetDlgItem(h,1),text.c_str());
}
static LRESULT CALLBACK animation_diagnostics_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 switch(m){
 case WM_CREATE:{
  auto edit=CreateWindowExA(WS_EX_CLIENTEDGE,"EDIT","",WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|ES_AUTOHSCROLL,0,0,1,1,h,(HMENU)1,GetModuleHandleA(nullptr),nullptr);
  auto refresh=CreateWindowA("BUTTON","Refresh snapshot",WS_CHILD|WS_VISIBLE,0,0,1,1,h,(HMENU)2,GetModuleHandleA(nullptr),nullptr);
  auto compare=CreateWindowA("BUTTON","Find matching PMC records",WS_CHILD|WS_VISIBLE,0,0,1,1,h,(HMENU)3,GetModuleHandleA(nullptr),nullptr);
  if(!edit||!refresh||!compare)return -1;
  SendMessageA(compare,WM_SETFONT,WPARAM(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
  SendMessageA(edit,EM_SETLIMITTEXT,1024*1024,0);
  SendMessageA(edit,WM_SETFONT,WPARAM(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
  SendMessageA(refresh,WM_SETFONT,WPARAM(GetStockObject(DEFAULT_GUI_FONT)),TRUE);
  refresh_animation_diagnostics(h);return 0;}
 case WM_SIZE:{int width=LOWORD(l),height=HIWORD(l);MoveWindow(GetDlgItem(h,1),8,8,std::max(1,width-16),std::max(1,height-52),TRUE);
  MoveWindow(GetDlgItem(h,2),8,std::max(8,height-36),150,28,TRUE);
  MoveWindow(GetDlgItem(h,3),166,std::max(8,height-36),200,28,TRUE);return 0;}
 case WM_COMMAND:if(LOWORD(w)==2||LOWORD(w)==3){refresh_animation_diagnostics(h,LOWORD(w)==3);return 0;}break;
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_NCDESTROY:if(animationDiagnosticsWindow==h)animationDiagnosticsWindow=nullptr;break;
 }
 return DefWindowProcA(h,m,w,l);
}
static void open_animation_diagnostics(HWND owner){
 if(animationDiagnosticsWindow&&IsWindow(animationDiagnosticsWindow)){refresh_animation_diagnostics(animationDiagnosticsWindow);ShowWindow(animationDiagnosticsWindow,SW_SHOW);SetForegroundWindow(animationDiagnosticsWindow);return;}
 WNDCLASSA wc{};wc.lpfnWndProc=animation_diagnostics_proc;wc.hInstance=GetModuleHandleA(nullptr);
 wc.lpszClassName="MayhemAnimationDiagnostics";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
 if(!RegisterClassA(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return;
 animationDiagnosticsWindow=CreateWindowExA(WS_EX_TOOLWINDOW,wc.lpszClassName,"Animation Diagnostics - read-only snapshot",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
  CW_USEDEFAULT,CW_USEDEFAULT,780,620,owner,nullptr,wc.hInstance,nullptr);
 if(animationDiagnosticsWindow)ShowWindow(animationDiagnosticsWindow,SW_SHOW);
}

static const ResourceNode& scene_caw_archive(){
 if(!sceneCawChecked){
  sceneCawChecked=true;
  if(disc)try{
   auto bytes=disc->read("CAW_PSX.BIG");auto crc=caw_revision_crc(bytes);
   if(crc==(disc->prototype?0x4f4d5f28u:0xdbc10d70u)){
    TraversalBudget budget;
    auto next=std::make_unique<ResourceNode>(resource_tree("CAW_PSX.BIG",bytes,budget));
    if(next->error.empty())sceneCawArchive=std::move(next);
   }
  }catch(const std::exception&){}
 }
 if(!sceneCawArchive)throw std::runtime_error("Audited CAW_PSX.BIG unavailable");
 return *sceneCawArchive;
}
static SceneAsset& scene_asset(const std::string& name){
 auto key=lower_asset(name);auto i=sceneAssets.find(key);if(i!=sceneAssets.end())return i->second;
 if(external_model_key(key)||external_active()){
  auto k=external_model_key(key)?key.substr(9):key;
  if(externalAssets.files.count(k)&&external_extension(k)==".p3o"){
   const auto& n=externalAssets.get(k);SceneAsset asset;asset.bind=mayhem::decodeObjP3O(n.original);
   if(asset.bind.skeletalPose){asset.raw=mayhem::decodeObjP3O(n.original,false);asset.bytes=n.original;asset.joints=mayhem::decodeP3OLayout(asset.bytes).sections[4];}
   for(auto& t:external_textures(k,asset.bind))asset.textures.push_back(std::move(t.image));
   return sceneAssets.emplace(key,std::move(asset)).first->second;
  }
 }
 if(!root||lower_asset(root->name)!="motex.big")throw std::runtime_error("Open MOTEX.BIG or import an external opponent.");
 const auto* recipe=caw_composition_recipe(key);
 // The preset and native geometry selectors are independent.
 const auto variant=caw_variant(key);
 const std::string source=recipe?caw_model_name(variant->body,variant->hair):key;
 for(const auto& resource:root->children)if(lower_asset(resource.name)==source){
  SceneAsset asset;asset.bind=mayhem::decodeObjP3O(resource.original);
  if(asset.bind.skeletalPose){asset.raw=mayhem::decodeObjP3O(resource.original,false);asset.bytes=resource.original;asset.joints=mayhem::decodeP3OLayout(asset.bytes).sections[4];}
  if(recipe){
   auto* ptl=caw_unique_member(*root,"at_psx.ptl");
   if(!ptl)throw std::runtime_error("CAW shared AT_psx.ptl unavailable");
   auto composed=caw_compose_preset(scene_caw_archive(),*recipe,variant->hair,variant->palette);
   asset.textures=caw_bind_composition(asset.bind,*ptl,composed);
   // The motion path uses the raw model's unchanged native face indices.
   if(asset.raw.faces.size()!=asset.bind.faces.size())throw std::runtime_error("CAW motion material mismatch");
  }else asset.textures=read_model_preview_textures(resource);
  return sceneAssets.emplace(key,std::move(asset)).first->second;
 }
 throw std::runtime_error("Opponent/prop model not found: "+key);
}
// Separate virtual preview nodes: do not insert into the original ResourceNode
// tree, so archive extraction and file inventory never include synthetic files.
static void populate_caw_previews(){
 sceneCawPreviews.clear();
 if(!root||lower_asset(root->name)!="motex.big")return;
 for(const auto* recipePtr:caw_all_recipes())try{
  const auto& recipe=*recipePtr;const auto base="caw:"+std::string(recipe.key);
  if(!scene_asset(base).bind.skeletalPose)continue;
  const bool prototype=caw_revision_crc(scene_caw_archive().original)==0x4f4d5f28u;
  for(unsigned body=0;body<3;++body)for(unsigned hair=0;hair<8;++hair){
   if(!caw_hair_available(recipe,hair,prototype))continue;
   auto* source=caw_unique_member(*root,caw_model_name(body,hair));if(!source)continue;
   for(unsigned palette=1;palette<=(caw_is_reconstructed(base)?6u:1u);++palette){
    ResourceNode view;view.name=caw_variant_key(base,body,hair,palette);
    view.original=source->original;view.method=caw_is_reconstructed(base)?"Virtual reconstructed CAW (provisional)":"Virtual CAW preview (original geometry)";
    sceneCawPreviews.push_back(std::move(view));
   }
  }
 }catch(const std::exception&){}
}
static std::span<const uint8_t> scene_bank_bytes(const std::string& name){
 for(auto& e:motionBanks)if(lower_asset(e.name)==name)return std::span<const uint8_t>(motionData).subspan(e.offset,e.size);
 return {};
}
static const mayhem::PmcDirectory& scene_directory(const std::string& name){
 auto i=sceneDirectories.find(name);if(i!=sceneDirectories.end())return i->second;
 auto bytes=scene_bank_bytes(name);if(bytes.empty())throw std::runtime_error("PMC bank unavailable: "+name);
 return sceneDirectories.emplace(name,mayhem::inspectPmcBank(bytes,external_bank_native(name),motionProfile)).first->second;
}
struct SceneClipChoice {std::string bank;size_t row{};std::shared_ptr<const mayhem::PmcClip> clip;bool reaction=false;unsigned idleCycleSpan=0,idleCycleTick=0;};
static SceneClipChoice scene_clip(const std::string& bank,size_t row,bool reaction=false){
 auto key=std::make_pair(bank,row);auto i=sceneClips.find(key);
 if(i==sceneClips.end()){
  if(sceneClips.size()>=512)sceneClips.clear();
  const auto& d=scene_directory(bank);if(row>=d.entries.size()||!d.entries[row].valid)throw std::runtime_error("Opponent PMC record unavailable");
  i=sceneClips.emplace(key,std::make_shared<const mayhem::PmcClip>(mayhem::decodePmcClip(scene_bank_bytes(bank),d.entries[row],motionProfile))).first;
 }
 return {bank,row,i->second,reaction};
}
static SceneClipChoice scene_response(const std::string& model,unsigned variant){
 auto source=lower_asset(motion_bank_name());
 if(!activeMotion||!activeMotion->hasId||source=="fluff.pmc"||source.starts_with("external:"))return {};
 const auto& metadata=mayhem::pmcMetadataForBank(source,motionMetadata,motionProfile.prototype);
 auto id=mayhem::pmcSceneResponse(metadata,activeMotion->id,variant);if(!id)return {};
 // Native IDs can occur in multiple banks. Prefer source, target's own bank,
 // then shared banks; never randomly pick an unrelated wrestler's record.
 std::set<std::string> seen;
 for(auto bank:{source,mayhem::pmcModelBank(model,native_model_banks),std::string("base_pw.pmc"),std::string("wpn_pw.pmc"),std::string("rev1_pw.pmc"),std::string("rev2_pw.pmc"),std::string("rev3_pw.pmc")}){
  if(bank.empty()||!seen.insert(bank).second)continue;
  try{if(auto row=mayhem::pmcSceneUniqueRow(scene_directory(bank),*id))return scene_clip(bank,*row,true);}catch(const std::exception&){}
 }
 return {};
}
static SceneClipChoice scene_choose(const mayhem::PmcSceneSlot& slot){
 if(slot.mode==mayhem::PmcSceneMode::Bind)return {};
 if(slot.mode==mayhem::PmcSceneMode::Manual)return scene_clip(slot.bank,slot.row);
 if(slot.mode==mayhem::PmcSceneMode::AutoResponse){auto c=scene_response(slot.model,slot.responseVariant);if(c.clip)return c;}
 try{
  const auto& d=scene_directory("fluff.pmc");
  if(auto row=mayhem::pmcRosterIdleRow(d,motionProfile.prototype)){
   auto first=scene_clip("fluff.pmc",*row);
   if(motionProfile.prototype&&verifiedPrototypeIdleCycle)if(auto other=mayhem::pmcRosterIdleIdRow(d,0))try{
    auto alternate=scene_clip("fluff.pmc",*other);
    auto phase=mayhem::pmcPrototypeIdleSample(motionTick,first.clip->duration,alternate.clip->duration);
    unsigned span=first.clip->duration+alternate.clip->duration;
    if(phase.id==0)first=std::move(alternate);
    first.idleCycleSpan=span;first.idleCycleTick=phase.tick;
   }catch(const std::exception&){}
   return first;
  }
 }catch(const std::exception&){}
 return {};
}
static void scene_begin_textures(const ResourceNode& n){
 if(!sceneDirty)return;
 auto primaryCount=motionBaseTextureCount+motionPrimaryPropCount;
 if(modelTextureImages.size()>primaryCount)modelTextureImages.resize(primaryCount);
 sceneTextureSlots.clear();
 sceneTextureSlots.emplace(external_active()?external_slot_key(n.name):lower_asset(n.name),mayhem::PmcSceneMaterialRange{0,unsigned(motionBaseTextureCount)});
 if(motionPrimaryPropCount&&!motionPropName.empty())sceneTextureSlots.emplace(lower_asset(motionPropName),mayhem::PmcSceneMaterialRange{unsigned(motionBaseTextureCount),unsigned(motionPrimaryPropCount)});
 modelMipChains.clear();sceneDirty=false;
}
static mayhem::PmcSceneMaterialRange scene_material(const std::string& name,const SceneAsset& asset){
 auto key=lower_asset(name);auto it=sceneTextureSlots.find(key);if(it!=sceneTextureSlots.end())return it->second;
 mayhem::PmcSceneMaterialRange range{unsigned(modelTextureImages.size()),unsigned(asset.textures.size())};
 modelTextureImages.insert(modelTextureImages.end(),asset.textures.begin(),asset.textures.end());modelMipChains.clear();
 sceneTextureSlots.emplace(key,range);sceneMaterialCache.clear();return range;
}
static std::string scene_prop_model(char family){
 std::string name(mayhem::pmoPreviewModel(family));
 if(motionPropSlots){unsigned type=family=='C'?0:family=='B'?1:13;auto link=model_slot_names.find((*motionPropSlots)[type]);
  if(link!=model_slot_names.end()&&mayhem::pmoModelFamily(link->second)==family)name=link->second;}
 if(external_active()&&externalAssets.files.count(name))return external_slot_key(name);
 return name;
}
// The side-by-side comparator is separate from the configured opponent scene.
static bool simple_pair_selected(){
 return activeMotion&&pairedMotion&&!activePropMotion&&!motionStandalone&&!mayhem::pmcImplicitResponse(sceneSlots[0],sceneAutoFirst)&&
  !std::any_of(sceneSlots.begin(),sceneSlots.end(),[](const auto& s){return !s.model.empty()&&s.visible;})&&
  motionPair&&IsWindowEnabled(motionPair)&&SendMessageA(motionPair,BM_GETCHECK,0,0)==BST_CHECKED;
}
// Resolve exactly one linked preview, not 59 overlapping victims. An explicit
// Manual/Idle/Bind slot or non-default response remains independent.
static bool scene_authored_pair(const ResourceNode& n){
 if(!sceneAuthoredPair||!activeMotion||!pairedMotion||motionStandalone||external_active()||activePropMotion||rosterIdleAlternate)return false;
 const auto source=lower_asset(motion_bank_name());
 const auto& metadata=mayhem::pmcMetadataForBank(source,motionMetadata,motionProfile.prototype);
 if(!mayhem::pmcAuthoredPairEligible(source,motionDirectory,metadata,motionProfile,*activeMotion,*pairedMotion))return false;
 if(simple_pair_selected())return true;
 auto slot=sceneSlots[0];
 if(!slot.visible||slot.mode!=mayhem::PmcSceneMode::AutoResponse||slot.responseVariant!=0)return false;
 if(mayhem::pmcImplicitResponse(slot,sceneAutoFirst))slot.model=lower_asset(n.name);
 if(slot.model.empty()||external_model_key(slot.model))return false;
 try{
  auto choice=scene_response(slot.model,0);
  return choice.clip&&choice.bank==source&&choice.clip->id==pairedMotion->id&&scene_asset(slot.model).bind.skeletalPose;
 }catch(const std::exception&){return false;}
}
static mayhem::ObjModel append_scene(const ResourceNode& n,mayhem::ObjModel out,bool authored=false){
 sceneVisibleCount=sceneAutoCount=sceneStaticCount=sceneUniquePoses=0;sceneNote.clear();scenePlaybackReport.clear();scenePairAlignedLast=false;
 unsigned duration=primary_motion_span();
 if(simple_pair_selected())duration=mayhem::pmcPairDuration(duration,pairedMotion->duration);
 scene_begin_textures(n);
 if(motionStandalone||!bindModel||!bindModel->skeletalPose)return out;
 // Cache skinning once per distinct mesh/clip/clock/root setting per frame;
 // the instance position/yaw is applied afterward. No duplicate texture uploads
 // into the CPU texture table for repeated models.
 struct Pose {mayhem::ObjModel model;std::array<mayhem::PoseVec,20> joints{};bool failed=false;};
 using Key=std::tuple<std::string,std::string,size_t,unsigned,bool,bool,bool>;
 std::map<Key,Pose> poses;
 for(size_t i=0;i<sceneSlots.size();++i){
  auto slot=sceneSlots[i];SceneClipChoice choice;
  try{
   if(i==0&&mayhem::pmcImplicitResponse(slot,sceneAutoFirst)){slot=mayhem::pmcResolveImplicitResponse(slot,external_active()?external_slot_key(n.name):lower_asset(n.name),preview_root_motion());choice=scene_response(slot.model,slot.responseVariant);if(!choice.clip)continue;}
   else if(slot.model.empty()||!slot.visible)continue;
   else try{choice=scene_choose(slot);}catch(const std::exception& e){if(sceneNote.empty())sceneNote=mayhem::pmcSceneSlotLabel(i)+" clip unavailable; bind pose: "+e.what();}
   auto& asset=scene_asset(slot.model);
   bool hold=mayhem::pmcSceneHoldTrack(slot,choice.reaction);
   unsigned tick=choice.idleCycleSpan?choice.idleCycleTick:choice.clip?mayhem::pmcSceneTick(motionTick,choice.clip->duration,hold,slot.responseDelay):0;
   const bool linked=authored&&i==0&&choice.reaction&&choice.clip&&choice.clip->id==pairedMotion->id;
   if(linked){slot.position={};slot.yawDegrees=0;slot.rootTravel=true;slot.mirrorPose=scenePrimaryMirror;}
   Key key{slot.model,choice.bank,choice.row,tick,slot.rootTravel,slot.mirrorPose,linked};
   auto [p,inserted]=poses.try_emplace(key);
   if(inserted){
    try{
     if(asset.bind.skeletalPose&&choice.clip){
      p->second.model=mayhem::posePmcModel(asset.raw,asset.bytes,asset.joints,mayhem::samplePmcPose(*choice.clip,tick,motionProfile,slot.mirrorPose&&motionProfile.mirrorFromExecutable),linked?mayhem::pmcAuthoredPairRoot(*activeMotion,*choice.clip,tick,slot.mirrorPose):slot.rootTravel?mayhem::samplePmcRootDefault(*choice.clip,tick):mayhem::PoseVec{},&p->second.joints);
      p->second.model.previewReference=asset.bind.vertices;
     }else p->second.model=asset.bind;
    }catch(const std::exception& e){p->second.model=asset.bind;p->second.joints={};p->second.failed=true;if(sceneNote.empty())sceneNote=mayhem::pmcSceneSlotLabel(i)+" pose unavailable; bind pose: "+e.what();choice={};}
   }
   if(p->second.failed)choice={};
   auto range=scene_material(slot.model,asset);
   // Validate both actor and any attached prop separately. A bad prop must
   // not suppress a valid wrestler.
   mayhem::appendPmcSceneInstance(out,p->second.model,slot.position,slot.yawDegrees,range);
   if(choice.clip&&asset.bind.skeletalPose){
    if(linked)scenePairAlignedLast=true;
    std::ostringstream report;
    report<<mayhem::pmcSceneSlotLabel(i)<<" | "<<slot.model<<" | "<<choice.bank<<" #"<<choice.row+1
      <<" | ID "<<(choice.clip->hasId?std::to_string(choice.clip->id):"none")
      <<" | scene "<<motionTick<<" / local "<<tick<<" of "<<choice.clip->duration
      <<" | "<<(choice.reaction?"flagged response":choice.idleCycleSpan?"July idle cycle":hold?"manual one-shot":"loop")
      <<" | delay "<<(hold?slot.responseDelay:0)<<" | root "<<(slot.rootTravel?"on":"off")
      <<" | mirror rotations "<<(slot.mirrorPose&&motionProfile.mirrorFromExecutable?"on":"off")<<" | XYZ "<<slot.position[0]<<","<<slot.position[1]<<","<<slot.position[2]<<" | yaw "<<slot.yawDegrees;
    if(linked){auto root=mayhem::pmcAuthoredPairRoot(*activeMotion,*choice.clip,tick,slot.mirrorPose);report<<" | shared authored root "<<root[0]<<","<<root[1]<<","<<root[2]<<" (slot transform bypassed)";}
    report<<"\n";
    scenePlaybackReport+=report.str();
   }
   ++sceneVisibleCount;if(choice.reaction)++sceneAutoCount;if(!asset.bind.skeletalPose||!choice.clip)++sceneStaticCount;
   if(choice.clip&&asset.bind.skeletalPose&&(choice.reaction||slot.mode==mayhem::PmcSceneMode::Manual||!activeMotion))duration=std::max(duration,choice.idleCycleSpan?choice.idleCycleSpan:mayhem::pmcSceneSpan(choice.clip->duration,hold,slot.responseDelay));
   if(slot.weapon&&choice.clip&&asset.bind.skeletalPose){
    try{
     const auto& entry=scene_directory(choice.bank).entries[choice.row];
     if(external_model_key(slot.model)){
      auto key=slot.model.substr(9);auto settings=externalAssets.models.find(key);
      if(settings!=externalAssets.models.end()&&!settings->second.prop.empty()){
       auto pmoKey=externalAssets.association(key,settings->second.pmo,".pmo");
       if(!pmoKey.empty()){
        auto& bytes=externalAssets.get(pmoKey).original;auto rows=mayhem::inspectPmo(bytes);
        if(auto row=external_matching_pmo(rows,entry)){
         auto pmo=mayhem::decodePmo(bytes,*row,*choice.clip);auto name=external_slot_key(settings->second.prop);auto& prop=scene_asset(name);
         auto model=mayhem::posePmoModel(prop.bind,pmo,tick,mayhem::pmoAttachment(p->second.joints,row->family()=='T'));
         mayhem::appendPmcSceneInstance(out,model,slot.position,slot.yawDegrees,scene_material(name,prop),false);
        }
        continue;
       }
      }
     }
     if(motionPropBank)if(auto row=mayhem::matchingPmo(motionPropRows,external_bank_native(choice.bank),entry)){
      auto pmo=mayhem::decodePmo(std::span<const uint8_t>(motionData).subspan(motionPropBank->offset,motionPropBank->size),*row,*choice.clip);
      auto name=scene_prop_model(row->family());auto& prop=scene_asset(name);
      auto model=mayhem::posePmoModel(prop.bind,pmo,tick,mayhem::pmoAttachment(p->second.joints,row->family()=='T'));
      mayhem::appendPmcSceneInstance(out,model,slot.position,slot.yawDegrees,scene_material(name,prop),false);
     }
    }catch(const std::exception& e){if(sceneNote.empty())sceneNote=mayhem::pmcSceneSlotLabel(i)+" prop: "+e.what();}
   }
  }catch(const std::exception& e){if(sceneNote.empty())sceneNote=mayhem::pmcSceneSlotLabel(i)+": "+e.what();}
 }
 sceneUniquePoses=poses.size();
 if(duration!=motionDuration){motionDuration=duration;motionTick=std::min(motionTick,motionDuration-1);if(motionPlaying){motionStartTick=motionTick;motionStarted=GetTickCount64();if(duration<=1)stop_motion();}motion_buttons();}
 return out;
}
static mayhem::ObjModel current_motion_model(const ResourceNode& n){
 if(!bindModel)throw std::runtime_error("Missing model preview cache");
 if(!activeMotion)return append_scene(n,*bindModel);
 try{
  if(motionStandalone)return activePropMotion?mayhem::posePmoModel(*bindModel,*activePropMotion,motionTick):*bindModel;
  if(!localModel)return *bindModel;
  std::array<mayhem::PoseVec,20> joints{};
  unsigned localTick=motionTick;const auto* sampled=primary_motion_sample(localTick);
  const bool authored=scene_authored_pair(n),mirror=scenePrimaryMirror&&motionProfile.mirrorFromExecutable;
  auto root=authored?mayhem::pmcAuthoredPairRoot(*sampled,*sampled,localTick,mirror):preview_root_motion()?mayhem::samplePmcRootDefault(*sampled,localTick):mayhem::PoseVec{};
  auto posed=mayhem::posePmcModel(*localModel,n.original,motionJointOffset,mayhem::samplePmcPose(*sampled,localTick,motionProfile,mirror),root,&joints);
  posed.previewReference=bindModel->vertices;
  if(activePropMotion&&motionPropModel&&SendMessageA(motionPair,BM_GETCHECK,0,0)==BST_CHECKED){
   auto attached=mayhem::posePmoModel(*motionPropModel,*activePropMotion,motionTick,mayhem::pmoAttachment(joints,activePropMotion->entry.family()=='T'));
   posed=mayhem::appendPmoModel(std::move(posed),attached,unsigned(motionBaseTextureCount),unsigned(motionPrimaryPropCount));
  }
  auto combined=append_scene(n,std::move(posed),authored);
  if(authored&&scenePairAlignedLast){
   std::ostringstream report;report<<"Primary | ID "<<sampled->id<<" | local "<<localTick<<" | shared authored root "<<root[0]<<","<<root[1]<<","<<root[2]<<" | common yaw 0\n";
   scenePlaybackReport=report.str()+scenePlaybackReport;
  }
  if(!sceneVisibleCount&&simple_pair_selected()){
   if(authored){
    auto tick=mayhem::pmcHoldTick(motionTick,pairedMotion->duration);
    auto rr=mayhem::pmcAuthoredPairRoot(*sampled,*pairedMotion,tick,mirror);
    auto response=mayhem::posePmcModel(*localModel,n.original,motionJointOffset,mayhem::samplePmcPose(*pairedMotion,tick,motionProfile,mirror),rr);
    response.previewReference=bindModel->vertices;
    mayhem::appendPmcSceneInstance(combined,response,{},0,{0,unsigned(motionBaseTextureCount)});
    scenePairAlignedLast=true;std::ostringstream report;
    report<<"Primary | ID "<<sampled->id<<" | local "<<localTick<<" | shared authored root "<<root[0]<<","<<root[1]<<","<<root[2]<<"\n";
    report<<"Compare response | ID "<<pairedMotion->id<<" | local "<<tick<<" | shared authored root "<<rr[0]<<","<<rr[1]<<","<<rr[2]<<" | common yaw 0\n";
    scenePlaybackReport=report.str();return combined;
   }
   auto response=mayhem::posePmcModel(*localModel,n.original,motionJointOffset,mayhem::samplePmc(*pairedMotion,mayhem::pmcHoldTick(motionTick,pairedMotion->duration)),preview_root_motion()?mayhem::samplePmcRootDefault(*pairedMotion,mayhem::pmcHoldTick(motionTick,pairedMotion->duration)):mayhem::PoseVec{});
   return mayhem::pmcComparePoses(std::move(combined),std::move(response),*bindModel);
  }
  return combined;
 }catch(const std::exception& e){
  motionError=e.what();stop_motion();activeMotion.reset();pairedMotion.reset();rosterIdleAlternate.reset();clear_motion_prop();motion_buttons();SendMessageA(motionClip,CB_SETCURSEL,0,0);
  return *bindModel;
 }
}
static mayhem::RenderPlan requested_render(){
 mayhem::RenderSize panel{unsigned(std::max(1,preview_width(win))),unsigned(std::max(1,preview_height(win)))},aspect=panel;
 MONITORINFO mi{sizeof(mi)};if(renderAspect==1||(renderAspect==0&&renderPreset>0)){
  if(GetMonitorInfoA(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi))aspect={unsigned(mi.rcMonitor.right-mi.rcMonitor.left),unsigned(mi.rcMonitor.bottom-mi.rcMonitor.top)};
 }
 if(renderAspect==2)aspect={4,3};if(renderAspect==3)aspect={16,9};if(renderAspect==4)aspect={256,135};
 return mayhem::planRender(panel,aspect,renderPreset,renderCustom,ssHalf,aaSamples,fxaa);
}
static int render_left(mayhem::RenderSize s){return preview_x(win)+(preview_width(win)-int(s.w))/2;}
static int render_top(mayhem::RenderSize s){return preview_y(win)+(preview_height(win)-int(s.h))/2;}
static bool draw_gpu_model(const mayhem::ObjModel& model,mayhem::ObjView mode,mayhem::TextureFilter sampler,bool wash,double phase,mayhem::ModelSampling sampling,const std::vector<mayhem::ModelMipChain>* mips){
 const int backend=int(SendMessageA(modelBackend,CB_GETCURSEL,0,0));
 if(backend<0||backend>=softwareBackend||!gpuFault.empty()){hide_gpu();return false;}
 RECT r{};GetClientRect(win,&r);int size=preview_size(win),width=int(requestedPlan.output.w),height=int(requestedPlan.output.h);
 if(size<=0||IsIconic(win)){hide_gpu();return false;}
 try{
  // Every API receives a fresh child window after a backend switch. WGL
  // pixel formats are immutable for the lifetime of the window.
  if(!gpuChild)gpuChild=CreateWindowA("MayhemGpuPreview","",WS_CHILD|WS_CLIPSIBLINGS,render_left(requestedPlan.output),render_top(requestedPlan.output),width,height,win,nullptr,GetModuleHandleA(nullptr),nullptr);
  if(!gpuChild)throw std::runtime_error("GPU preview child window unavailable");
  RECT childRect{};GetClientRect(gpuChild,&childRect);
  RECT oldRect{};GetWindowRect(gpuChild,&oldRect);MapWindowPoints(nullptr,win,reinterpret_cast<POINT*>(&oldRect),2);
  if(oldRect.left!=render_left(requestedPlan.output)||oldRect.top!=render_top(requestedPlan.output)||oldRect.right-oldRect.left!=width||oldRect.bottom-oldRect.top!=height){MoveWindow(gpuChild,render_left(requestedPlan.output),render_top(requestedPlan.output),width,height,FALSE);InvalidateRect(win,&oldRect,FALSE);}
  if(!IsWindowVisible(gpuChild))ShowWindow(gpuChild,SW_SHOWNA);
  auto scene=mayhem::makeGpuP3OScene(model,modelCamera,mode,modelTextureImages,sampler,wash,phase,sampling,mips,sceneVisibleCount?&sceneMaterialCache:nullptr);
  for(auto& v:scene.vertices){v.x*=float(std::min(width,height))/width;v.y*=float(std::min(width,height))/height;}
  unsigned display=unsigned(std::clamp(int(SendMessageA(filter,CB_GETCURSEL,0,0)),0,2));
  switch(backend){
   case 0:
#ifdef MAYHEM_DIRECT_VULKAN
    if(!gpu)gpu=std::make_unique<mayhem::VulkanP3OPreview>(gpuChild);
    actualPlan=gpu->draw(scene,display,requestedPlan,vsync);actualSync=gpu->vsyncEnabled();break;
#else
    throw std::runtime_error("This build has no Vulkan backend");
#endif
   case 1:if(!glGpu)glGpu=std::make_unique<mayhem::OpenGLP3OPreview>(gpuChild);actualPlan=glGpu->draw(scene,display,requestedPlan,vsync);actualSync=glGpu->vsyncEnabled();break;
   case 2:if(!dx11Gpu)dx11Gpu=std::make_unique<mayhem::D3D11P3OPreview>(gpuChild);actualPlan=dx11Gpu->draw(scene,display,requestedPlan,vsync);actualSync=vsync;break;
   case 3:if(!dx12Gpu)dx12Gpu=std::make_unique<mayhem::D3D12P3OPreview>(gpuChild);actualPlan=dx12Gpu->draw(scene,display,requestedPlan,vsync);actualSync=vsync;break;
   default:throw std::runtime_error("Unknown GPU backend");
  }
  gpuActive=true;return true;
 }catch(const std::exception& e){gpuFault=e.what();reset_gpu();return false;}
}
static std::string model_backend_name(){
 if(gpuActive){
#ifdef MAYHEM_DIRECT_VULKAN
  if(gpu)return "Vulkan Direct ("+gpu->deviceName()+")";
#endif
  if(glGpu)return "OpenGL Direct ("+glGpu->deviceName()+")";
  if(dx11Gpu)return "DirectX 11 Direct ("+dx11Gpu->deviceName()+")";
  if(dx12Gpu)return "DirectX 12 Direct ("+dx12Gpu->deviceName()+")";
 }
 if(!gpuFault.empty()&&SendMessageA(modelBackend,CB_GETCURSEL,0,0)!=softwareBackend)return "Software fallback: "+gpuFault;
 return "Software renderer";
}
static LRESULT CALLBACK diagnostic_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==WM_NCHITTEST)return HTTRANSPARENT;
 if(m==WM_ERASEBKGND)return 1;
 if(m==WM_PAINT){PAINTSTRUCT p{};auto dc=BeginPaint(h,&p);RECT r{};GetClientRect(h,&r);FillRect(dc,&r,reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
  SetTextColor(dc,RGB(159,235,181));SetBkMode(dc,TRANSPARENT);auto old=SelectObject(dc,uiFont);r.left+=ui_px(6);r.top+=ui_px(4);
  DrawTextA(dc,diagnosticText.c_str(),-1,&r,DT_LEFT|DT_NOPREFIX|DT_WORDBREAK);SelectObject(dc,old);EndPaint(h,&p);return 0;}
 return DefWindowProcA(h,m,w,l);
}
static void refresh_diagnostics(){
 if(!diagnostics||!haveRender||!diagnosticMode||IsIconic(win)){if(diagnostics)ShowWindow(diagnostics,SW_HIDE);return;}
 std::ostringstream out;out<<model_backend_name()<<"\n"<<actualPlan.internal.label()<<" render -> "<<actualPlan.output.label()<<" output";
 if(actualPlan.limited||actualPlan.samples!=aaSamples)out<<" (limited)";
 out<<"\n"<<std::fixed<<std::setprecision(1);
 if(lastPresentation==PreviewClock::time_point{}||PreviewClock::now()-lastPresentation>std::chrono::milliseconds(750)||frameIntervals.empty())out<<"Idle | ";
 else {double sum=0;for(auto t:frameIntervals)sum+=t;out<<1000.*frameIntervals.size()/sum<<" FPS | ";}
 out<<lastFrameMs<<" ms CPU frame";
 if(sceneVisibleCount)out<<" | "<<1+sceneVisibleCount<<" characters";
 if(diagnosticMode==2){
  out<<"\nBase "<<requestedPlan.base.label()<<" | requested "<<requestedPlan.requested.label()
     <<"\nSSAA "<<ssHalf/2.0<<"x per axis | MSAA "<<actualPlan.samples<<"x / "<<aaSamples<<"x requested | FXAA "<<(fxaa?"On":"Off")
     <<"\nVSync "<<(gpuActive?(actualSync?"On / synchronized":"Off / interval 0 or non-FIFO"):"N/A (software)")<<" | DPI "<<uiDpi*100/96<<"% | PMC 30 ticks/s"
     <<"\nTarget estimate "<<(gpuActive?mayhem::targetBytes(actualPlan.internal,actualPlan.samples):actualPlan.internal.pixels()*12ull)/1048576<<" MiB";
  if(sceneVisibleCount)out<<"\nScene "<<sceneVisibleCount<<" additional characters | "<<sceneUniquePoses<<" distinct poses | "<<sceneTextureSlots.size()<<" material sets";
  uint64_t usage=0,budget=0;
  if(gpuActive&&((dx11Gpu&&dx11Gpu->videoMemory(usage,budget))||(dx12Gpu&&dx12Gpu->videoMemory(usage,budget))))out<<"\nDXGI local VRAM "<<usage/1048576<<" / "<<budget/1048576<<" MiB (process / budget)";
  else if(gpuActive&&gpuCounters.memoryValid)out<<"\nPDH process dedicated VRAM "<<gpuCounters.dedicatedBytes/1048576<<" MiB";
  else out<<"\nVRAM usage: unavailable";
  if(gpuActive&&gpuCounters.engineValid)out<<"\nBusiest process GPU engine "<<std::clamp(gpuCounters.utilization,0.,100.)<<"% | GPU time: unavailable";
  else out<<"\nGPU engine utilization / GPU time: unavailable";
 }
 diagnosticText=out.str();int w=std::min(int(actualPlan.output.w)-ui_px(10),ui_px(diagnosticMode==2?510:390)),h=std::min(int(actualPlan.output.h)-ui_px(10),ui_px(diagnosticMode==2?(sceneVisibleCount?230:210):88));
 if(w<=0||h<=0){ShowWindow(diagnostics,SW_HIDE);return;}
 SetWindowPos(diagnostics,HWND_TOP,render_left(actualPlan.output)+ui_px(5),render_top(actualPlan.output)+ui_px(5),w,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
 InvalidateRect(diagnostics,nullptr,FALSE);
}
static void record_render(PreviewClock::time_point started){
 auto now=PreviewClock::now();lastFrameMs=std::chrono::duration<double,std::milli>(now-started).count();
 if(lastPresentation!=PreviewClock::time_point{}){double dt=std::chrono::duration<double,std::milli>(now-lastPresentation).count();if(dt>0&&dt<750){frameIntervals.push_back(dt);if(frameIntervals.size()>60)frameIntervals.pop_front();}else frameIntervals.clear();}
 lastPresentation=now;haveRender=true;refresh_diagnostics();
}
static void preview(ResourceNode* n){
 if(!n||!is_model_name(n->name)){hide_gpu();hide_diagnostics();}
 bool changed=n!=selected;
 if(changed){clear_ring_preview();asfPlayer.close();KillTimer(win,8);externalPreview={};KillTimer(win,7);if(arenaEditorWindow)DestroyWindow(arenaEditorWindow);arenaLighting={};arenaRig={};arenaLightNote.clear();arenaLast=0;arenaClock=0;}
 if(changed){hide_diagnostics();reset_motion_selection();KillTimer(win,2);SendMessageA(modelEffect,CB_SETCURSEL,0,0);KillTimer(win,1);playing=false;frame=0;modelCamera={};SetWindowTextA(playSprite,"Play sprites");}frameCount=0;
 image={};bgra.clear();SetWindowTextA(frameLabel,"");selected=n;modelReport.clear();{RECT rc{};GetClientRect(win,&rc);const bool model=n&&is_model_name(n->name);uiMove(frameLabel,564,model?184:104,std::max(0,ui_logical(rc.right)-572),24,TRUE);}show_model_controls(n&&is_model_name(n->name));show_motion_controls(n&&is_model_name(n->name)&&motion_model_available());int pal=virtual_palette_index(n);palette_controls(pal>=0);show_asf_controls(selected_asf(n));if(music_active()&&n==root.get())ShowWindow(asfExportButton,SW_SHOW);show_music_research(music_active()&&n&&(n==root.get()||selected_asf(n)));if(!n){redraw_preview();return;}
 if(!playing){
 auto d=caw_descriptions.find(n);
 info((d==caw_descriptions.end()?(external_active()?n->name:asset_label(n->name)):n->name+" | "+d->second)+" | "+std::to_string(n->original.size())+" bytes | "+n->method+" "+n->error);
 }
 try{
 if(changed&&is_model_name(n->name)){modelTextureImages.clear();load_model_preview_textures(*n);}
 if(pal>=0){
 image=caw_swatch(n->original);
 bool alt=SendMessageA(cawCompare,CB_GETCURSEL,0,0)==1;
 std::ostringstream desc;desc<<"Virtual palette "<<pal<<" | all.pal +0x"<<std::hex<<std::uppercase<<std::setw(4)<<std::setfill('0')<<(pal*512)<<std::dec<<" | 512 bytes | Opaque RGB swatch | "<<caw_audited_palette_comparison(current_caw_crc,unsigned(pal),alt);
 info(desc.str());
 if(changed||SendMessageA(paletteIndex,CB_GETCOUNT,0,0)!=256){
   SendMessageA(paletteIndex,CB_RESETCONTENT,0,0);
   for(unsigned i=0;i<256;++i){auto c=caw_colour(n->original,i);std::ostringstream v;v<<"Colour "<<i<<" / 0x"<<std::hex<<std::uppercase<<std::setw(4)<<std::setfill('0')<<c.word;auto label=v.str();SendMessageA(paletteIndex,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));}
   SendMessageA(paletteIndex,CB_SETCURSEL,0,0);
 }
 }else if(selected_asf(n)){
  if(!mayhem::ea_schl_header(n->original))throw std::runtime_error("Invalid EA SCHl .asf header");
  auto metadata=mayhem::music_label(music_index(n),musicAnalysisRevision);if(!metadata.empty())metadata+=mayhem::music_context_note(musicQuery);
  info(n->name+" | "+(metadata.empty()?"":metadata+" | ")+"EA SCHl ASF / PlayStation ADPCM | "+std::to_string(n->original.size())+" bytes | vgmstream decoding");
  if(!asfPlayer.loaded())SetWindowTextA(frameLabel,"Select Play ASF to decode and hear this track; original archive data is unchanged.");
  else update_asf_status();
  redraw_preview();return;
 }else if(movie_name(n->name)){
 auto v=probe_str(n->original);std::ostringstream report;
 report<<n->name<<" | "<<v.width<<" x "<<v.height<<" | "<<v.complete<<" complete frames | "<<v.incomplete<<" incomplete | "<<v.audio<<" audio sectors | "<<v.invalid<<" invalid | "<<std::fixed<<std::setprecision(2)<<v.fps_at_2x<<" estimated FPS (2x CD)";
 info(report.str());return;
 }
 else if(is_model_name(n->name)){
 if(preview_width(win)<=0||preview_height(win)<=0||IsIconic(win)){hide_gpu();hide_diagnostics();return;}
 auto started=PreviewClock::now();lastRenderStart=started;
 auto mode=int(SendMessageA(modelMode,CB_GETCURSEL,0,0));
  if(!bindModel){
   bindModel=mayhem::decodeObjP3O(n->original);
   try{setup_motion_model(*n);}catch(const std::exception& e){motionError=e.what();}
  }
  show_motion_controls(motion_model_available());
  if(motion_model_available()&&!previewFullscreen){RECT rc{};GetClientRect(win,&rc);uiMove(frameLabel,974,184,std::max(0,ui_logical(rc.right)-982),24,TRUE);}
  auto model=ringPreviewModel?*ringPreviewModel:current_motion_model(*n);
  if(ringSize!=mayhem::RingSize{})model=mayhem::scaleRingPreview(std::move(model),ringSize);
  if(changed&&external_active()&&!model.skeletalPose){
   auto key=selected_external_key();auto it=externalAssets.files.find(key);
   if(it!=externalAssets.files.end()){auto path=it->second.path;path.replace_extension(".lights");std::ifstream rig(path);
    if(rig){try{arenaRig=mayhem::readArenaLightRig(rig,model,mayhem::lightHash(n->original));}catch(const std::exception& e){arenaLightNote=e.what();}}
   }
  }
  if(!arenaRig.fixtures.empty()){
   auto now=GetTickCount64();if(arenaLighting.animate&&arenaLast)arenaClock+=std::min<ULONGLONG>(now-arenaLast,200)/1000.;arenaLast=now;
   model=mayhem::animateArenaLights(model,arenaRig,arenaLighting,arenaClock,mode==0);
   if(arenaLighting.animate&&arenaLighting.enabled&&!arenaLighting.blackout)SetTimer(win,7,34,nullptr);else KillTimer(win,7);
  }else {KillTimer(win,7);arenaLast=0;}
  displayModel=model;
  EnableWindow(modelEffect,mode==2);
  const bool wash=mode==2&&SendMessageA(modelEffect,CB_GETCURSEL,0,0)==1;
  if(!wash)KillTimer(win,2);
  auto sampler=texture_sampler();
  double phase=std::fmod(double(GetTickCount64())*.001,4.0)*1.5707963267948966;
  modelPhase=phase;
  auto view=mode==0?mayhem::ObjView::Wire:mode==1?mayhem::ObjView::Solid:mayhem::ObjView::Textured;
  auto sampling=model_sampling();
  const auto* mips=view==mayhem::ObjView::Textured?model_mips(sampling):nullptr;
  requestedPlan=requested_render();
  if(!draw_gpu_model(model,view,sampler,wash,phase,sampling,mips)){
   actualSync=false;actualPlan=mayhem::constrainRender(requestedPlan,{8192,8192},mayhem::softwareTargetBudget,1);
   image=mayhem::renderObjP3O(model,modelCamera,view,modelTextureImages,sampler,wash,phase,sampling,mips,int(actualPlan.internal.w),int(actualPlan.internal.h));
   if(image.width>actualPlan.output.w||image.height>actualPlan.output.h||fxaa)image=mayhem::resolvePreviewImage(image,actualPlan.output);
   if(fxaa)mayhem::previewFxaa(image);
   if(model.previewBloom>0)mayhem::previewBloom(image,model.previewBloom);
  }

  const auto coverage=mayhem::objTextureCoverage(model,modelTextureImages);
  modelReport=std::string(activeMotion?(motionStandalone?"PMO standalone rigid rotation":preview_root_motion()?"PMC experimental root travel":"PMC experimental in-place pose"):model.skeletalPose?"V6 wrestler identity pose (candidate)":"Static/local coordinates")+" | "+std::to_string(model.vertices.size())+" vertices | "+std::to_string(model.faces.size())+" faces | "+std::to_string(coverage.mapped)+" linked PTL faces | "+std::to_string(coverage.missing)+" unresolved textured | "+std::to_string(coverage.untextured)+" native untextured.\nBind-pose OBJ export remains unchanged. Exact PS1 UV, CLUT and PMC transform behavior remain WIP.";
  if(coverage.missing)modelReport+="\nTexture warning: textured polygons lack a resolved texture image. Missing/mismatched PTL or TIM data; not equivalent to native untextured polygons.";
  if(motion_model_available()){
   modelReport+="\nPMC profile: "+motionProfileNote;
   if(activeMotion){unsigned localTick=motionTick;const auto* sampled=primary_motion_sample(localTick);modelReport+="\n"+motion_caption()+" | frame "+std::to_string(localTick+1)+"/"+std::to_string(sampled->duration)+" | "+std::to_string(sampled->keys.size())+" keyframes | 30 ticks/s Q12 pose preview | "+(scenePairAlignedLast?"shared authored root coordinates":preview_root_motion()?"relative default-state Q12 root travel":"root displacement omitted");}
   if(!motionError.empty())modelReport+="\nPMC unavailable: "+motionError;
   if(!motionStandalone)modelReport+="\nScene: "+std::to_string(1+sceneVisibleCount)+" / "+std::to_string(mayhem::pmcSceneCapacity)+" characters | "+std::to_string(sceneAutoCount)+" response tracks | "+std::to_string(sceneStaticCount)+" static/bind | "+std::to_string(sceneUniquePoses)+" distinct character poses | "+std::to_string(sceneTextureSlots.size())+" shared texture sets | "+std::to_string(motionDuration)+" scene ticks"+(sceneNote.empty()?"":" | "+sceneNote);
  }
  if(!arenaRig.fixtures.empty())modelReport+="\nArena lighting: "+std::to_string(arenaRig.fixtures.size())+" fixtures | "+(arenaLighting.enabled?"on":"off")+" | 30 fps timer target | per-fixture aim, ambient, stippled beams / face-centroid illumination.";
  if(ringSize!=mayhem::RingSize{})modelReport+="\nRing Size Scaler: width "+std::to_string(ringSize.width)+"% | length "+std::to_string(ringSize.length)+"% | Y unchanged; preview only.";
  if(ringPreviewModel)modelReport+="\nRing Colour Editor: 12 rope segments / 12 individual pads; preview composition only. Raw and OBJ exports unchanged.";
  if(!arenaLightNote.empty())modelReport+="\nLight rig rejected: "+arenaLightNote;
  if(external_active())modelReport+="\nExternal read-only preview | "+std::string(externalAssets.baseline?"first import baseline":"current snapshot")+" | "+std::to_string(motionBaseTextureCount)+" material slots. No original disc write.";
  if(caw_composition_recipe(n->name))modelReport+="\nCAW composed textures verified against retail indexed replay. "+asset_identity(n->name)+(caw_is_reconstructed(n->name)?". Provisional native-selector combination; generic missing parts. Raw export disabled, local OBJ preview export available.":". Raw/OBJ export disabled for this virtual node.");
  modelReport+="\nRenderer: "+model_backend_name()+"\n"+model_sampling_label(sampling)+"\nRequested "+requestedPlan.requested.label()+"; allocated "+actualPlan.internal.label()+"; output "+actualPlan.output.label();
  info(activeMotion?motion_caption()+" | "+std::to_string(1+sceneVisibleCount)+" character(s)":(external_active()?n->name:asset_label(n->name))+" | "+model_backend_name()+" | "+(motionError.empty()?modelReport.substr(0,modelReport.find('\n')):motionError));
 }
 else if(external_active()&&(n->shpp_offset||n->method=="SHPP"||n->method=="TIM"||n->method=="Raw RGB555 CLUT"||external_extension(n->name)==".tim")){
 if(n->method=="SHPP"){frameCount=unsigned(n->children.size());frame%=frameCount;}
 auto* palette=externalPreview.palette.empty()?nullptr:&externalAssets.get(externalPreview.palette);
 image=external_texture(*n,n->method=="SHPP"?frame:0,externalPreview.clut,palette,externalPreview.paletteRow);
 }
 else if(n->shpp_offset)image=shpp_texture(n->original).preview(n->original);
 else if(n->method=="SHPP"){frameCount=unsigned(shpp_offsets(n->original).size()-1);frame%=frameCount;image=decode_shpp(n->original,frame);}
 else if(caw_active()&&caw_key(n->name)=="all.pal"&&n->original.size()==3584)image=raw_texture(n->original,256,7,512,0,16);
 else if(n->original.size()>=4&&tex_le(n->original,0,4)==16)image=decode_tim(n->original);
 else if(n->original.size()>=32&&tex_le(n->original,0,4)==0x50544e46){
 auto b=std::span<const std::uint8_t>(n->original);
 auto p=tex_le(b,28,4);
 if(tex_le(b,4,4)!=b.size()||p>b.size()||b.size()-p<16||tex_le(b,p,4)!=0x40)throw std::runtime_error("Invalid PFN header");
 auto w=tex_le(b,p+4,2),h=tex_le(b,p+6,2);
 if(!w||!h||w>2048||h>2048||w%2||std::size_t(w/2)*h>b.size()-p-16)throw std::runtime_error("Invalid PFN bitmap");
 image={w,h,{}};image.pixels.reserve(std::size_t(w)*h);
 for(std::size_t i=0;i<std::size_t(w)*h;++i){
 auto v=static_cast<std::uint8_t>(((b[p+16+i/2]>>((i&1)*4))&15)*17);
 image.pixels.push_back({v,v,v,255});
 }
 }
 else {redraw_preview();return;}
 if(caw_active()&&(n->shpp_offset||n->method=="SHPP")){
 auto choice=SendMessageA(cawPalette,CB_GETCURSEL,0,0);
 if(choice>0){
 auto b=std::span<const std::uint8_t>(n->original);
 if(!n->shpp_offset){auto offsets=shpp_offsets(b);b=b.subspan(offsets[frame],offsets[frame+1]-offsets[frame]);}
 auto palette=choice>=8?caw_working_palette(*root,unsigned(choice-8)):caw_external_palette(*root,unsigned(choice-1));
 image=caw_palette_preview(shpp_texture(b),palette);
 }
 }
 if(caw_active() && SendMessageA(keyToggle,BM_GETCHECK,0,0)==BST_CHECKED){
 // Restrict the provisional key to indexed SHPP palette entry 1.
 try{
 auto bytes=std::span<const std::uint8_t>(n->original);
 if(!n->shpp_offset && n->method=="SHPP"){auto offsets=shpp_offsets(bytes);bytes=bytes.subspan(offsets[frame],offsets[frame+1]-offsets[frame]);}
 if(n->shpp_offset || n->method=="SHPP"){
 auto t=shpp_texture(bytes);
 if(t.colors && tex_le(bytes,t.extent+18,2)==0x03e0)
 for(unsigned y=0;y<t.height;++y)for(unsigned x=0;x<t.width;++x){
 auto q=t.pixels[y*t.stride+(t.bpp==4?x/2:x)];
 if((t.bpp==4?((q>>((x&1)*4))&15):q)==1)image.pixels[y*t.width+x][3]=0;
 }
 }
 }catch(const std::exception&){}
 }
 if(SendMessageA(keyToggle,BM_GETCHECK,0,0)!=BST_CHECKED)for(auto& p:image.pixels)p[3]=255;
 std::ostringstream label;if(is_model_name(n->name))label<<actualPlan.internal.label()<<" render";else label<<image.width<<" x "<<image.height<<" px";if(caw_active()&&(n->shpp_offset||n->method=="SHPP")){auto choice=SendMessageA(cawPalette,CB_GETCURSEL,0,0);label<<(choice>=8?" | Native working CLUT "+std::to_string(choice-8):choice>0?" | External CLUT candidate "+std::to_string(choice-1):" | Embedded CLUT");}if(activeMotion||motionDuration>1){label.str("");label.clear();label<<motionTick+1<<"/"<<motionDuration<<" ticks";}else if(is_model_name(n->name)){label<<" | Yaw "<<int(modelCamera.yaw)<<" / Pitch "<<int(modelCamera.pitch)<<" / Roll "<<int(modelCamera.roll)<<" | Zoom "<<std::fixed<<std::setprecision(2)<<modelCamera.zoom<<"x";}if(frameCount>1){const double rates[]={1.,1.5,2.};label<<" | Frame "<<frame+1<<"/"<<frameCount<<" | "<<frameCount*rates[std::clamp(int(SendMessageA(fpsBox,CB_GETCURSEL,0,0)),0,2)]<<" FPS";}SetWindowTextA(frameLabel,label.str().c_str());
 if(pal>=0){auto index=SendMessageA(paletteIndex,CB_GETCURSEL,0,0);palette_colour_info(index==CB_ERR?0:unsigned(index));}
 bgra.reserve(image.pixels.size()*4);
 for(std::size_t i=0;i<image.pixels.size();++i){
 auto p=image.pixels[i];unsigned x=unsigned(i%image.width),y=unsigned(i/image.width);
 unsigned base=((x/8+y/8)&1)?192:240;
 auto blend=[&](unsigned c){return static_cast<unsigned char>((c*p[3]+base*(255-p[3])+127)/255);};
 bgra.push_back(blend(p[2]));bgra.push_back(blend(p[1]));bgra.push_back(blend(p[0]));bgra.push_back(255);
 }
 if(is_model_name(n->name))record_render(lastRenderStart);
 if(!gpuActive||changed)redraw_preview();
 }catch(const std::exception& e){hide_gpu();hide_diagnostics();KillTimer(win,2);KillTimer(win,7);stop_motion();if(is_model_name(n->name))modelReport=e.what();image={};bgra.clear();redraw_preview();info(n->name+" | Preview unavailable: "+e.what());}
}
static void export_name(wchar_t (&path)[32768],const wchar_t* ext=nullptr){
 auto name=caw_composition_recipe(selected->name)?std::filesystem::path("CAW_"+selected->name.substr(4)):std::filesystem::path(selected->name).filename();
 if(ext)name.replace_extension(ext);
 auto value=name.wstring();
 if(value.size()>=32768)throw std::runtime_error("Export filename too long");
 std::copy(value.begin(),value.end(),path);
}
static void save(bool png){
 if(!selected||(png&&bgra.empty()&&!gpuActive))return;
 if(!png&&caw_composition_recipe(selected->name)){info("Virtual CAW preview: select original P3O for raw export.");return;}
 wchar_t path[32768]{};export_name(path,png?L".png":nullptr);
 auto ext=std::filesystem::path(path).extension().wstring();
 std::wstring types=virtual_palette_index(selected)>=0?L"Virtual raw CLUT":L"Original asset";types.push_back(0);types+=ext.empty()?L"*.*":L"*"+ext;types.push_back(0);types.push_back(0);
 OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrFilter=png?L"PNG image\0*.png\0":types.c_str();f.lpstrDefExt=ext.empty()?nullptr:ext.c_str()+1;f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetSaveFileNameW(&f)){
  if(externalAssets.protects(path))throw std::runtime_error("Refusing to overwrite imported source");
  if(png&&is_model_name(selected->name)){
   // Explicit export only: render a CPU-reference image at the same settings;
   // direct presentation never reads back or rasterizes a CPU frame.
   auto model=displayModel?*displayModel:mayhem::decodeObjP3O(selected->original);
   int mode=int(SendMessageA(modelMode,CB_GETCURSEL,0,0));
   auto view=mode==0?mayhem::ObjView::Wire:mode==1?mayhem::ObjView::Solid:mayhem::ObjView::Textured;
   auto sampler=texture_sampler();
   bool wash=mode==2&&SendMessageA(modelEffect,CB_GETCURSEL,0,0)==1;
   auto sampling=model_sampling();
   auto extent=actualPlan.internal;MEMORYSTATUSEX mem{sizeof(mem)};
   if(!GlobalMemoryStatusEx(&mem)||extent.pixels()*32ull>mem.ullAvailPhys)throw std::runtime_error("Not enough available RAM for a full-resolution reference PNG");
   auto shot=mayhem::renderObjP3O(model,modelCamera,view,modelTextureImages,sampler,wash,modelPhase,sampling,view==mayhem::ObjView::Textured?model_mips(sampling):nullptr,int(extent.w),int(extent.h),true);
   if(fxaa)mayhem::previewFxaa(shot);
   if(model.previewBloom>0)mayhem::previewBloom(shot,model.previewBloom);
   write_payload(path,encode_png(shot));
   info("Export complete | "+extent.label()+" software reference PNG (displayed pose; no GPU MSAA)");return;
  }
  write_payload(path,png?encode_png(image):selected->original);info("Export complete");
 }
}
static void export_obj(){
 if(!selected||!is_model_name(selected->name)){info("Select a .p3o model first.");return;}
 if(caw_composition_recipe(selected->name)&&!caw_is_reconstructed(selected->name)){info("Virtual native preset: OBJ export remains available for original P3O files only.");return;}
 auto model=mayhem::decodeObjP3O(selected->original);
 std::vector<mayhem::ObjTexture> textures;
 const bool reconstructed=caw_is_reconstructed(selected->name);
 if(external_active())textures=external_textures(external_key(selected->name),model);
 else if(reconstructed){
  auto* ptl=caw_unique_member(*root,"at_psx.ptl");if(!ptl)throw std::runtime_error("CAW shared PTL unavailable");
  textures=caw_obj_textures(*ptl,scene_asset(selected->name).textures);
 }else if(root&&lower_asset(root->name)=="motex.big"){
  auto link=model_textures.find(lower_asset(selected->name));
  auto key=link!=model_textures.end()?lower_asset(link->second):
    lower_asset(std::filesystem::path(selected->name).stem().string()+".ptl");
  for(const auto& resource:root->children)if(lower_asset(resource.name)==key){
   if(!resource.error.empty())throw std::runtime_error("Linked PTL: "+resource.error);
   textures=mayhem::objBindPtlTextures(model,mayhem::objTextures(resource));break;
  }
 }
 wchar_t path[32768]{};export_name(path,L".obj");
 OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;
 f.lpstrFilter=L"Wavefront OBJ\0*.obj\0";f.lpstrDefExt=L"obj";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&f))return;
 auto target=std::filesystem::path(path);
 if(externalAssets.protects(target))throw std::runtime_error("Refusing to overwrite imported source");
 if(lower_asset(target.extension().string())!=".obj")throw std::runtime_error("Choose an .obj filename");
 const auto prefix=wcw::safe_component(target.stem().string());
 auto bundle=mayhem::makeObjBundle(model,prefix,textures,target.parent_path());
 if(reconstructed){bundle.obj="# Provisional editor CAW; original mounted sources, not an original roster model.\n"+bundle.obj;bundle.mtl="# Provisional editor CAW; generic missing components.\n"+bundle.mtl;}
 mayhem::writeObjBundle(target,prefix,bundle);
 std::ostringstream msg;msg<<"OBJ saved: "<<model.vertices.size()<<" vertices, "<<model.faces.size()<<" faces, "
  <<bundle.pngs.size()<<" linked TIM PNGs. "<<bundle.mapped<<" faces with candidate PTL slots; "<<bundle.unmapped<<" without. "+std::string(model.skeletalPose?"V6 candidate identity pose. ":"Static/local coordinates. ")+"Material/UV mapping remains WIP.";
 info(msg.str());MessageBoxA(win,msg.str().c_str(),"Wavefront OBJ export",MB_OK|MB_ICONINFORMATION);
}
static void export_palette_tim(){
 if(virtual_palette_index(selected)<0)return;
 wchar_t path[32768]{};auto name=std::filesystem::path(selected->name).stem().wstring()+L"_reconstructed.tim";std::copy(name.begin(),name.end(),path);
 OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;
 f.lpstrFilter=L"Reconstructed 8bpp TIM\0*.tim\0";f.lpstrDefExt=L"tim";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetSaveFileNameW(&f)){write_payload(path,caw_reconstructed_tim(selected->original));info("Reconstructed TIM saved: original CLUT, synthetic index ramp and headers");}
}
static void compare_palette_tim(){
 if(virtual_palette_index(selected)<0)return;
 wchar_t path[32768]{};OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;
 f.lpstrFilter=L"Prototype TIM palette\0*.tim\0";f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetOpenFileNameW(&f))return;
 if(std::filesystem::file_size(path)>1024*1024)throw std::runtime_error("TIM comparison input exceeds 1 MiB");
 std::ifstream in(std::filesystem::path(path),std::ios::binary);if(!in)throw std::runtime_error("Cannot open TIM");
 Bytes bytes((std::istreambuf_iterator<char>(in)),{});auto clut=caw_tim_clut(bytes);auto d=caw_palette_diff(selected->original,clut);
 std::ostringstream result;result<<"Selected TIM CLUT: "<<(d.bytes?"different":"byte-identical")<<" | "<<d.bytes<<" / 512 bytes differ | "<<d.words<<" / 256 colour words differ";
 info(result.str());MessageBoxA(win,result.str().c_str(),"Read-only CLUT comparison",MB_OK|MB_ICONINFORMATION);
}
static void audit_p3o(){
 if(!disc){info("Open a disc first.");return;}
 wchar_t path[32768]=L"Mayhem-P3O-Audit.tsv";
 OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;
 f.lpstrFilter=L"Tab-separated diagnostics\0*.tsv\0";f.lpstrDefExt=L"tsv";f.lpstrTitle=L"Choose a new P3O diagnostic TSV filename";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&f))return;
 info("Auditing MOTEX.BIG model headers and packet candidates...");UpdateWindow(status);
 std::ostringstream report;
 const auto counts=mayhem::p3o_audit_big(report,disc->read("MOTEX.BIG"));
 const auto body=report.str();write_payload(path,Bytes(body.begin(),body.end()));
 info(mayhem::p3o_audit_summary(counts)+" | TSV saved");
}
static void export_animation(){
 if(external_active()){info("Use Export PNG for an external texture frame.");return;}
 if(caw_active()&&SendMessageA(cawPalette,CB_GETCURSEL,0,0)>0){info("Animation export uses embedded CLUT; select embedded CLUT first.");return;}
 if(!selected||frameCount<2||selected->method!="SHPP"){info("Select a multi-frame PSH resource.");return;}
 KillTimer(win,1);playing=false;SetWindowTextA(playSprite,"Play sprites");
 wchar_t path[32768]{};export_name(path,L"");OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrFilter=L"Animated PNG\0*.png;*.apng\0Animated GIF\0*.gif\0";f.nFilterIndex=1;f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&f))return;
 bool gif=f.nFilterIndex==2;std::filesystem::path output(path);if(gif)output.replace_extension(L".gif");else if(output.extension()!=L".apng")output.replace_extension(L".png");
 if(std::filesystem::exists(output))throw std::runtime_error("Destination exists");
 auto offsets=shpp_offsets(selected->original);std::vector<Image> frames;unsigned width=0,height=0;
 for(unsigned i=0;i<frameCount;++i){
 auto b=std::span<const std::uint8_t>(selected->original).subspan(offsets[i],offsets[i+1]-offsets[i]);auto t=shpp_texture(b);auto im=t.preview(b);
 if(root&&root->name=="CAW_PSX.BIG"&&SendMessageA(keyToggle,BM_GETCHECK,0,0)==BST_CHECKED&&t.colors&&tex_le(b,t.extent+18,2)==0x03e0)
 for(unsigned y=0;y<t.height;++y)for(unsigned x=0;x<t.width;++x){auto q=t.pixels[y*t.stride+(t.bpp==4?x/2:x)];if((t.bpp==4?((q>>((x&1)*4))&15):q)==1)im.pixels[y*t.width+x][3]=0;}
 if(SendMessageA(keyToggle,BM_GETCHECK,0,0)!=BST_CHECKED)for(auto& p:im.pixels)p[3]=255;
 width=std::max(width,im.width);height=std::max(height,im.height);frames.push_back(std::move(im));
 }
 unsigned speed=2+std::clamp(int(SendMessageA(fpsBox,CB_GETCURSEL,0,0)),0,2);
 wchar_t temp[32768]{},unique[32768]{};if(!GetTempPathW(32768,temp)||!GetTempFileNameW(temp,L"wca",0,unique))throw std::runtime_error("Cannot allocate temporary directory");
 std::filesystem::path dir(unique);std::filesystem::remove(dir);if(!std::filesystem::create_directory(dir))throw std::runtime_error("Cannot create temporary directory");
 try{
 for(unsigned i=0;i<frames.size();++i){auto& im=frames[i];Image canvas{width,height,std::vector<Pixel>(std::size_t(width)*height,Pixel{0,0,0,0})};for(unsigned y=0;y<im.height;++y)std::copy_n(im.pixels.begin()+std::size_t(y)*im.width,im.width,canvas.pixels.begin()+std::size_t(y+(height-im.height)/2)*width+(width-im.width)/2);auto name=std::to_wstring(i);name=std::wstring(8-name.size(),L'0')+name+L".png";write_payload(dir/name,encode_png(canvas));}
 auto exe=media_tool_path(L"ffmpeg.exe");auto rate=std::to_wstring(frameCount*speed)+L"/2";
 std::wstring cmd=L"\""+exe.wstring()+L"\" -nostdin -n -framerate "+rate+L" -i \""+(dir/L"%08d.png").wstring()+L"\" ";
 cmd+=gif?L"-filter_complex \"split[a][b];[a]palettegen=reserve_transparent=1[p];[b][p]paletteuse=alpha_threshold=128\" -loop 0 -f gif ":L"-c:v apng -plays 0 -f apng ";
 cmd+=L"\""+output.wstring()+L"\"";STARTUPINFOW si{};si.cb=sizeof(si);PROCESS_INFORMATION pi{};
 if(!CreateProcessW(exe.c_str(),cmd.data(),nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))throw std::runtime_error("Cannot launch FFmpeg");
 CloseHandle(pi.hThread);WaitForSingleObject(pi.hProcess,INFINITE);DWORD result=1;GetExitCodeProcess(pi.hProcess,&result);CloseHandle(pi.hProcess);if(result||!std::filesystem::is_regular_file(output))throw std::runtime_error("Animation export failed");
 std::filesystem::remove_all(dir);info("Animation export complete");
 }catch(...){std::error_code ec;std::filesystem::remove_all(dir,ec);throw;}
}
static void movie(bool play){
 if(!selected||!movie_name(selected->name)) {info("Select one of the four Mayhem XA movies.");return;}
 wchar_t temp[32768]{};
 if(!GetTempPathW(32768,temp))throw std::runtime_error("Cannot locate temporary folder");
 wchar_t unique[32768]{};
 if(!GetTempFileNameW(temp,L"wcm",0,unique))throw std::runtime_error("Cannot allocate temporary file");
 std::filesystem::path input(unique),output;
 try{
 std::filesystem::remove(input);
 if(play){write_payload(input,selected->original);play_raw_movie(input);info("Playing original PS1 stream (FFplay)");return;}
 else{
 wchar_t path[32768]{};export_name(path,L".mp4");OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrFilter=L"MP4 video\0*.mp4\0";f.lpstrDefExt=L"mp4";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&f))return;output=path;
 }
 write_payload(input,selected->original);
 info("Converting PS1 movie...");UpdateWindow(status);
 convert_movie(input,output);std::filesystem::remove(input);
 
 info("MP4 conversion complete");
 }catch(...){std::error_code ec;std::filesystem::remove(input,ec);throw;}
}
static void extract_detailed(){
 if(!selected)return;
 if(external_active()){info("External files are already local; use Export PNG or OBJ to a new filename.");return;}
 if(caw_composition_recipe(selected->name)){info("Virtual CAW preview is not an original archive member.");return;}
 if(virtual_palette_index(selected)>=0){info("Virtual palette: use Export raw, Export PNG or Export TIM.");return;}
 wchar_t path[32768]{};OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrTitle=L"Enter a NEW extraction folder name";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetSaveFileNameW(&f)){export_resource_tree(*selected,path);info("Recursive extraction complete");}
}
// Export original files directly or decode the same PCM used during playback.
static bool audio_export_selection(){return selected_asf(selected)||(music_active()&&selected==root.get());}
static void export_audio(unsigned choice,const std::filesystem::path* smokeDestination=nullptr){
 using mayhem::AsfExportFormat;
 if(!audio_export_selection()||choice<1||choice>4)return;
 const bool archive=music_active()&&selected==root.get();
 std::vector<const ResourceNode*> tracks;
 if(archive){for(const auto& child:root->children)if(selected_asf(&child))tracks.push_back(&child);}
 else tracks.push_back(selected);
 if(tracks.empty())throw std::runtime_error("No ASF files in the selected archive");
 std::vector<AsfExportFormat> formats;
 if(choice==1||choice==4)formats.push_back(AsfExportFormat::Original);
 if(choice==2||choice==4)formats.push_back(AsfExportFormat::Wav);
 if(choice==3||choice==4)formats.push_back(AsfExportFormat::Mp3);
 const bool makeFolder=archive||formats.size()>1;
 wchar_t path[32768]{};
 OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;
 f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 std::wstring ext;
 if(makeFolder){
  f.lpstrTitle=L"Enter a NEW folder name for flat audio exports";
  auto defaultName=archive?std::wstring(disc&&disc->prototype?L"p-ZZMUSIC_audio":L"ZZMUSIC_audio"):
     std::filesystem::path(mayhem::asf_export_filename(tracks.front()->name,AsfExportFormat::Original)).stem().wstring()+L"_audio";
  std::copy(defaultName.begin(),defaultName.end(),path);
 }else{
  auto name=std::filesystem::path(mayhem::asf_export_filename(tracks.front()->name,formats.front()));
  auto value=name.wstring();std::copy(value.begin(),value.end(),path);
  ext=name.extension().wstring();
  f.lpstrDefExt=ext.c_str()+1;
  switch(formats.front()){
  case AsfExportFormat::Original:f.lpstrFilter=L"Original ASF audio\0*.asf\0";break;
  case AsfExportFormat::Wav:f.lpstrFilter=L"PCM WAV audio\0*.wav\0";break;
  case AsfExportFormat::Mp3:f.lpstrFilter=L"MP3 audio\0*.mp3\0";break;
  }
  f.lpstrTitle=L"Export audio (new file)";
 }
 if(smokeDestination&&!externalSmoke)throw std::runtime_error("Invalid audio export test destination");
 if(!smokeDestination&&!GetSaveFileNameW(&f))return;
 const std::filesystem::path destination=smokeDestination?*smokeDestination:std::filesystem::path(path);
 if(externalAssets.protects(destination))throw std::runtime_error("Refusing to overwrite imported source");
 if(!makeFolder&&mayhem::asf_ascii_lower(destination.extension().string())!=mayhem::asf_ascii_lower(ext.empty()?std::string{}:std::filesystem::path(ext).string()))
  throw std::runtime_error("Choose a filename with the selected audio format extension");
 if(mayhem::asf_export_destination_exists(destination))throw std::runtime_error("Choose a new audio export destination");
 std::vector<std::vector<mayhem::AsfExportTarget>> plans;
 std::vector<mayhem::AsfExportTarget> all;
 for(auto* track:tracks){
  // For one file the user can choose a filename. Batch exports always retain native names.
  auto targets=makeFolder?mayhem::asf_export_targets(destination,track->name,formats):
    std::vector<mayhem::AsfExportTarget>{{formats.front(),destination}};
  all.insert(all.end(),targets.begin(),targets.end());plans.push_back(std::move(targets));
 }
 mayhem::asf_check_export_targets(all);
 // Resolve dependencies up front (raw-only exports never require a decoder or encoder).
 std::filesystem::path decoder,encoder;
 if(choice!=1)decoder=mayhem::asf_decoder_path();
 if(choice==3||choice==4)encoder=mayhem::asf_mp3_encoder_path();
 if(choice!=1)for(auto* track:tracks)if(!mayhem::ea_schl_header(track->original))
  throw std::runtime_error("Invalid EA SCHl header in "+track->name);
 bool created=false;
 std::vector<std::filesystem::path> completed;
 auto prior=SetCursor(LoadCursor(nullptr,IDC_WAIT));
 try{
  if(makeFolder){if(!std::filesystem::create_directory(destination))throw std::runtime_error("Choose a new audio export folder");created=true;}
  for(std::size_t i=0;i<tracks.size();++i){
   info("Exporting "+std::to_string(i+1)+" / "+std::to_string(tracks.size())+" | "+tracks[i]->name+" ...");UpdateWindow(status);
   mayhem::asf_export_track(tracks[i]->original,plans[i],decoder,encoder);
   for(const auto& target:plans[i])completed.push_back(target.path);
  }
  info("Audio export complete | "+std::to_string(completed.size())+" file(s) from "+std::to_string(tracks.size())+" ASF track(s)");
 }catch(...){
  for(const auto& p:completed){std::error_code ec;std::filesystem::remove(p,ec);}
  if(created){std::error_code ec;std::filesystem::remove(destination,ec);}
  SetCursor(prior);throw;
 }
 SetCursor(prior);
}
static void audio_export_menu(bool detailed=false){
 if(!audio_export_selection())return;
 auto menu=CreatePopupMenu();if(!menu)return;
 const bool archive=music_active()&&selected==root.get();
 AppendMenuA(menu,MF_STRING,1,archive?"Export all original ASF files":"Export original ASF");
 AppendMenuA(menu,MF_STRING,2,archive?"Export all as WAV (vgmstream PCM)":"Export WAV (vgmstream PCM)");
 AppendMenuA(menu,MF_STRING,3,archive?"Export all as MP3 (vgmstream + FFmpeg)":"Export MP3 (vgmstream + FFmpeg)");
 AppendMenuA(menu,MF_STRING,4,"Export ASF + WAV + MP3");
 if(detailed){AppendMenuA(menu,MF_SEPARATOR,0,nullptr);AppendMenuA(menu,MF_STRING,5,"Detailed archive tree (metadata + original.bin)");}
 RECT r{};GetWindowRect(detailed?GetDlgItem(win,4):asfExportButton,&r);
 auto choice=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_LEFTALIGN|TPM_TOPALIGN,r.left,r.bottom,0,win,nullptr);
 DestroyMenu(menu);
 if(choice==5)extract_detailed();else if(choice)export_audio(choice);
}
static void extract(){
 if(audio_export_selection())audio_export_menu(true);
 else extract_detailed();
}
static std::vector<unsigned char> scaled_preview(int w,int h,int mode){
 std::vector<unsigned char> out(std::size_t(w)*h*4);
 auto kernel=[](double x){x=std::abs(x);return x<=1?(1.5*x-2.5)*x*x+1:x<2?((-0.5*x+2.5)*x-4)*x+2:0.;};
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
 double sx=(x+.5)*image.width/w-.5,sy=(y+.5)*image.height/h-.5;
 int ix=int(std::floor(sx)),iy=int(std::floor(sy));double sum[4]{};
 int lo=mode==2?-1:0,hi=mode==2?2:1;
 for(int j=lo;j<=hi;++j)for(int i=lo;i<=hi;++i){
 double wx=mode==2?kernel(sx-ix-i):std::max(0.,1-std::abs(sx-ix-i));
 double wy=mode==2?kernel(sy-iy-j):std::max(0.,1-std::abs(sy-iy-j));
 auto p=image.pixels[std::size_t(std::clamp(iy+j,0,int(image.height)-1))*image.width+std::clamp(ix+i,0,int(image.width)-1)];
 double a=p[3]/255.;for(int c=0;c<3;++c)sum[c]+=p[c]*a*wx*wy;sum[3]+=a*wx*wy;
 }
 double a=std::clamp(sum[3],0.,1.);unsigned base=((x/8+y/8)&1)?192:240;
 auto pos=(std::size_t(y)*w+x)*4;for(int c=0;c<3;++c)out[pos+2-c]=static_cast<unsigned char>(std::clamp(sum[c]+base*(1-a),0.,255.)+.5);out[pos+3]=255;
 }return out;
}
static bool camera_active(){return selected&&is_model_name(selected->name);}
static bool camera_hit(HWND h,int x,int y){int size=preview_size(h),px=preview_x(h),py=preview_y(h);return camera_active()&&x>=px&&x<px+preview_width(h)&&y>=py&&y<py+preview_height(h);}
static void toggle_fullscreen(HWND h){
 if(!camera_active())return;
 cameraDrag=0;if(GetCapture()==h)ReleaseCapture();
 if(!previewFullscreen){
  savedPlacement.length=sizeof(savedPlacement);GetWindowPlacement(h,&savedPlacement);savedStyle=GetWindowLongPtrA(h,GWL_STYLE);
  MONITORINFO mi{sizeof(mi)};if(!GetMonitorInfoA(MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST),&mi))return;
  fullscreenHidden.clear();for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))if(c!=gpuChild&&c!=diagnostics&&IsWindowVisible(c)){fullscreenHidden.push_back(c);ShowWindow(c,SW_HIDE);}
  previewFullscreen=true;SetWindowLongPtrA(h,GWL_STYLE,(savedStyle&~WS_OVERLAPPEDWINDOW)|WS_POPUP);SetWindowPos(h,HWND_TOP,mi.rcMonitor.left,mi.rcMonitor.top,mi.rcMonitor.right-mi.rcMonitor.left,mi.rcMonitor.bottom-mi.rcMonitor.top,SWP_FRAMECHANGED|SWP_NOOWNERZORDER);
 }else{
  previewFullscreen=false;SetWindowLongPtrA(h,GWL_STYLE,savedStyle);SetWindowPlacement(h,&savedPlacement);SetWindowPos(h,nullptr,0,0,0,0,SWP_NOMOVE|SWP_NOSIZE|SWP_NOZORDER|SWP_FRAMECHANGED);for(auto c:fullscreenHidden)if(IsWindow(c))ShowWindow(c,SW_SHOWNA);fullscreenHidden.clear();
 }
 SetFocus(h);cameraFocus=true;preview(selected);
}
static INT_PTR CALLBACK custom_resolution_proc(HWND h,UINT message,WPARAM w,LPARAM){
 if(message==WM_INITDIALOG){
  SetWindowTextA(h,"Custom render resolution");SetWindowPos(h,nullptr,0,0,ui_px(320),ui_px(170),SWP_NOMOVE|SWP_NOZORDER);
  uiCreate("STATIC","Width (pixels)",WS_CHILD|WS_VISIBLE,12,12,136,24,h,nullptr,nullptr,nullptr);
  uiCreate("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP|ES_NUMBER,154,12,125,24,h,(HMENU)101,nullptr,nullptr);
  uiCreate("STATIC","Height (pixels)",WS_CHILD|WS_VISIBLE,12,42,136,24,h,nullptr,nullptr,nullptr);
  uiCreate("EDIT","",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP|ES_NUMBER,154,42,125,24,h,(HMENU)102,nullptr,nullptr);
  uiCreate("BUTTON","OK",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,82,80,90,26,h,(HMENU)IDOK,nullptr,nullptr);
  uiCreate("BUTTON","Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP,182,80,90,26,h,(HMENU)IDCANCEL,nullptr,nullptr);
  auto size=renderCustom.w?renderCustom:requestedPlan.base;SetDlgItemInt(h,101,size.w,FALSE);SetDlgItemInt(h,102,size.h,FALSE);
  SetFocus(GetDlgItem(h,101));return FALSE;
 }
 if(message==WM_COMMAND&&LOWORD(w)==IDOK){
  BOOL wOk=FALSE,hOk=FALSE;auto width=GetDlgItemInt(h,101,&wOk,FALSE),height=GetDlgItemInt(h,102,&hOk,FALSE);
  if(!wOk||!hOk||!width||!height||width>mayhem::maxRenderDimension||height>mayhem::maxRenderDimension){MessageBoxA(h,"Enter dimensions between 1 and 16384 pixels.","Invalid resolution",MB_OK|MB_ICONWARNING);return TRUE;}
  renderCustom={width,height};renderPreset=0;EndDialog(h,IDOK);return TRUE;
 }
 if(message==WM_CLOSE||(message==WM_COMMAND&&LOWORD(w)==IDCANCEL)){EndDialog(h,IDCANCEL);return TRUE;}
 return FALSE;
}
struct SceneEditor {
 std::array<mayhem::PmcSceneSlot,mayhem::pmcAdditionalSlots> slots=sceneSlots;
 std::vector<mayhem::PmcSceneRosterEntry> roster;
 size_t current=0;bool autoFirst=sceneAutoFirst;bool primaryMirror=scenePrimaryMirror;bool authoredPair=sceneAuthoredPair;
 std::string primary=selected?selected->name:"";
};
enum { SE_LIST=210,SE_MODEL,SE_MODE,SE_VARIANT,SE_BANK,SE_CLIP,SE_X,SE_Y,SE_Z,SE_YAW,SE_VISIBLE,SE_WEAPON,SE_ROOT,SE_AUTO,SE_FILL,SE_ROSTER,SE_ARRANGE,SE_CLEAR,SE_APPLY,SE_INCLUDE_CAW,SE_DUPLICATES,SE_JOBBERS,SE_DEVELOPERS,SE_BODY,SE_HAIR,SE_PRIMARY_BODY,SE_PRIMARY_HAIR,SE_PALETTE,SE_PRIMARY_PALETTE ,SE_DELAY,SE_ONESHOT,SE_MIRROR,SE_PRIMARY_MIRROR,SE_AUTHORED_PAIR};
static int scene_combo(HWND h,int id){return int(SendDlgItemMessageA(h,id,CB_GETCURSEL,0,0));}
static void scene_add(HWND h,int id,const std::string& label){SendDlgItemMessageA(h,id,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));}
static void scene_select(HWND h,int id,int row){SendDlgItemMessageA(h,id,CB_SETCURSEL,row,0);}
static bool scene_variant_exists(std::string_view key){
 return std::any_of(sceneCawPreviews.begin(),sceneCawPreviews.end(),[&](const auto& n){return n.name==key;});
}
static void scene_variant_controls(HWND h,int bodyId,int hairId,int paletteId,std::string_view model){
 auto* recipe=caw_composition_recipe(model);if(recipe&&!scene_variant_exists(caw_preset_id(model)))recipe=nullptr;
 EnableWindow(GetDlgItem(h,bodyId),recipe!=nullptr);EnableWindow(GetDlgItem(h,hairId),recipe!=nullptr);
 SendDlgItemMessageA(h,hairId,CB_RESETCONTENT,0,0);
 for(unsigned i=0;i<caw_hair_names.size();++i){
  auto label=std::string(caw_hair_names[i]);
  if(recipe&&!scene_variant_exists(caw_variant_key(model,1,i)))label+=" (unavailable)";
  scene_add(h,hairId,label);
 }
 auto v=caw_variant(model).value_or(CawAppearance{});
 EnableWindow(GetDlgItem(h,paletteId),recipe&&caw_is_reconstructed(model));
 scene_select(h,bodyId,int(v.body));scene_select(h,hairId,int(v.hair));scene_select(h,paletteId,int(v.palette-1));
}
static bool scene_variant_read(HWND h,int bodyId,int hairId,int paletteId,std::string& model){
 if(!caw_composition_recipe(model))return true;
 auto b=scene_combo(h,bodyId),hair=scene_combo(h,hairId);
 if(b<0||b>=3||hair<0||hair>=8)return false;
 auto palette=caw_is_reconstructed(model)?scene_combo(h,paletteId)+1:1;
 if(palette<1||palette>6)return false;
 auto key=caw_variant_key(model,unsigned(b),unsigned(hair),unsigned(palette));
 if(!scene_variant_exists(key)){
  MessageBoxA(h,"This body/hair combination is not verified for the mounted assets.","CAW variant unavailable",MB_OK|MB_ICONINFORMATION);return false;
 }
 model=std::move(key);return true;
}
static void scene_editor_records(HWND h,size_t selectedRow=SIZE_MAX){
 SendDlgItemMessageA(h,SE_CLIP,CB_RESETCONTENT,0,0);
 auto bank=scene_combo(h,SE_BANK);if(bank<0||size_t(bank)>=motionBanks.size())return;
 try{
  auto& d=scene_directory(lower_asset(motionBanks[size_t(bank)].name));
  for(size_t i=0;i<d.entries.size();++i){auto& e=d.entries[i];if(!e.valid)continue;
   auto label=e.label.empty()?"Record "+std::to_string(i+1):e.label;if(e.hasId)label+=" | ID "+std::to_string(e.id);
   auto row=SendDlgItemMessageA(h,SE_CLIP,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
   if(row>=0){SendDlgItemMessageA(h,SE_CLIP,CB_SETITEMDATA,row,i);if(selectedRow==i)scene_select(h,SE_CLIP,int(row));}
  }
  if(scene_combo(h,SE_CLIP)<0)scene_select(h,SE_CLIP,0);
 }catch(const std::exception&){}
}
static void scene_editor_mode(HWND h){
 auto mode=scene_combo(h,SE_MODE);EnableWindow(GetDlgItem(h,SE_VARIANT),mode==0);EnableWindow(GetDlgItem(h,SE_ONESHOT),mode==2);EnableWindow(GetDlgItem(h,SE_DELAY),mode==0||(mode==2&&IsDlgButtonChecked(h,SE_ONESHOT)==BST_CHECKED));EnableWindow(GetDlgItem(h,SE_BANK),mode==2);EnableWindow(GetDlgItem(h,SE_CLIP),mode==2);
}
static void scene_editor_list(HWND h,SceneEditor& ed){
 auto list=GetDlgItem(h,SE_LIST);SendMessageA(list,WM_SETREDRAW,FALSE,0);SendMessageA(list,LB_RESETCONTENT,0,0);
 for(size_t i=0;i<ed.slots.size();++i){
  auto& s=ed.slots[i];std::string name=s.model.empty()?(i==0&&mayhem::pmcImplicitResponse(s,ed.autoFirst)?"Auto (when flagged response exists)":"Unused"):asset_label(s.model);
  if(mayhem::pmcUnresolvedTemplate(s.model)&&!caw_composition_recipe(s.model)){name="CAW "+s.model.substr(4)+" (assembly unverified)";if(auto r=std::find_if(ed.roster.begin(),ed.roster.end(),[&](const auto& entry){return entry.first==s.model;});r!=ed.roster.end())name=r->second;}
  auto label=mayhem::pmcSceneSlotLabel(i)+": "+name+(s.model.empty()||s.visible?"":" (hidden)");
  if((s.mode==mayhem::PmcSceneMode::AutoResponse||mayhem::pmcSceneHoldTrack(s,false))&&s.responseDelay)label+=" [+"+std::to_string(s.responseDelay)+" ticks]";
  SendMessageA(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(label.c_str()));
 }
 SendMessageA(list,LB_SETCURSEL,ed.current,0);SendMessageA(list,WM_SETREDRAW,TRUE,0);InvalidateRect(list,nullptr,TRUE);
}
static void scene_editor_load(HWND h,SceneEditor& ed){
 auto& s=ed.slots[ed.current];int model=0;
 for(size_t i=0;i<ed.roster.size();++i)if(ed.roster[i].first==caw_preset_id(s.model)){model=int(i+1);break;}
 scene_select(h,SE_MODEL,model);scene_variant_controls(h,SE_BODY,SE_HAIR,SE_PALETTE,s.model);scene_select(h,SE_MODE,int(s.mode));scene_select(h,SE_VARIANT,int(s.responseVariant));SetDlgItemInt(h,SE_DELAY,s.responseDelay,FALSE);
 auto bankName=s.bank.empty()?mayhem::pmcModelBank(s.model,native_model_banks):s.bank;
 if(s.bank.empty()&&external_model_key(s.model)){auto k=s.model.substr(9);auto b=externalAssets.association(k,externalAssets.models[k].pmc,".pmc");if(!b.empty())bankName="external:"+b;}
 int bank=0;for(size_t i=0;i<motionBanks.size();++i)if(lower_asset(motionBanks[i].name)==bankName){bank=int(i);break;}
 scene_select(h,SE_BANK,bank);scene_editor_records(h,s.row);
 SetDlgItemInt(h,SE_X,UINT(int(s.position[0])),TRUE);SetDlgItemInt(h,SE_Y,UINT(int(s.position[1])),TRUE);SetDlgItemInt(h,SE_Z,UINT(int(s.position[2])),TRUE);SetDlgItemInt(h,SE_YAW,UINT(s.yawDegrees),TRUE);
 CheckDlgButton(h,SE_VISIBLE,s.visible?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(h,SE_WEAPON,s.weapon?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(h,SE_ROOT,s.rootTravel?BST_CHECKED:BST_UNCHECKED);
 CheckDlgButton(h,SE_MIRROR,s.mirrorPose?BST_CHECKED:BST_UNCHECKED);
 CheckDlgButton(h,SE_AUTO,ed.autoFirst?BST_CHECKED:BST_UNCHECKED);CheckDlgButton(h,SE_ONESHOT,s.manualOneShot?BST_CHECKED:BST_UNCHECKED);scene_editor_mode(h);
}
static bool scene_editor_read(HWND h,SceneEditor& ed){
 auto s=ed.slots[ed.current];int model=scene_combo(h,SE_MODEL),mode=scene_combo(h,SE_MODE),variant=scene_combo(h,SE_VARIANT);
 if(model<0||size_t(model)>ed.roster.size()||mode<0||mode>3||variant<0||variant>4)return false;
 s.model=model?ed.roster[size_t(model-1)].first:"";if(model>0&&ed.roster[size_t(model-1)].available&&!scene_variant_read(h,SE_BODY,SE_HAIR,SE_PALETTE,s.model))return false;s.mode=mayhem::PmcSceneMode(mode);s.responseVariant=unsigned(variant);
 s.mirrorPose=motionProfile.mirrorFromExecutable&&IsDlgButtonChecked(h,SE_MIRROR)==BST_CHECKED;
 s.manualOneShot=IsDlgButtonChecked(h,SE_ONESHOT)==BST_CHECKED;
 if(s.mode==mayhem::PmcSceneMode::AutoResponse||mayhem::pmcSceneHoldTrack(s,false)){BOOL ok=FALSE;auto delay=GetDlgItemInt(h,SE_DELAY,&ok,FALSE);if(!ok||delay>mayhem::pmcMaxResponseDelay){MessageBoxA(h,"Track inspection delay must be 0 to 255 ticks.","Invalid response delay",MB_OK|MB_ICONWARNING);return false;}s.responseDelay=delay;}
 for(int i=0;i<4;++i){BOOL ok=FALSE;int value=int(GetDlgItemInt(h,SE_X+i,&ok,TRUE));int limit=i==3?360:24000;
  if(!ok||value< -limit||value>limit){MessageBoxA(h,"Position must be -24000 to 24000; yaw -360 to 360 degrees.","Invalid scene transform",MB_OK|MB_ICONWARNING);return false;}
  if(i==3)s.yawDegrees=value;else s.position[size_t(i)]=value;
 }
 auto bank=scene_combo(h,SE_BANK),clip=scene_combo(h,SE_CLIP);
 if(bank>=0&&size_t(bank)<motionBanks.size()&&clip>=0){s.bank=lower_asset(motionBanks[size_t(bank)].name);s.row=size_t(SendDlgItemMessageA(h,SE_CLIP,CB_GETITEMDATA,clip,0));}
 else if(s.mode==mayhem::PmcSceneMode::Manual&&!s.model.empty()){MessageBoxA(h,"Select a valid manual animation record.","Opponent animation",MB_OK|MB_ICONWARNING);return false;}
 s.visible=IsDlgButtonChecked(h,SE_VISIBLE)==BST_CHECKED;s.weapon=IsDlgButtonChecked(h,SE_WEAPON)==BST_CHECKED;s.rootTravel=IsDlgButtonChecked(h,SE_ROOT)==BST_CHECKED;
 if(model>0&&!ed.roster[size_t(model-1)].available&&s.visible){
  MessageBoxA(h,"This template is unavailable for the mounted assets. Choose an available model or leave it hidden.","CAW template unavailable",MB_OK|MB_ICONINFORMATION);return false;
 }
 ed.autoFirst=IsDlgButtonChecked(h,SE_AUTO)==BST_CHECKED;ed.slots[ed.current]=std::move(s);return true;
}
static INT_PTR CALLBACK scene_editor_proc(HWND h,UINT msg,WPARAM w,LPARAM l){
 auto* ed=reinterpret_cast<SceneEditor*>(GetWindowLongPtrA(h,DWLP_USER));
 if(msg==WM_INITDIALOG){
  ed=reinterpret_cast<SceneEditor*>(l);SetWindowLongPtrA(h,DWLP_USER,reinterpret_cast<LONG_PTR>(ed));
  SetWindowTextA(h,"Character scene - 67 total slots");SetWindowPos(h,nullptr,0,0,ui_px(735),ui_px(660),SWP_NOMOVE|SWP_NOZORDER);
  auto make=[&](const char* cls,const char* title,DWORD style,int x,int y,int width,int height,int id=0){return uiCreate(cls,title,WS_CHILD|WS_VISIBLE|style,x,y,width,height,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);};
  auto label=[&](const char* t,int x,int y,int width){make("STATIC",t,0,x,y,width,22);};
  auto combo=[&](int id,int y){make("COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,395,y,310,240,id);};
  label("59 opponents / 4 commentary / 3 referees",12,10,280);
  make("LISTBOX","",WS_BORDER|WS_VSCROLL|LBS_NOTIFY|WS_TABSTOP,12,35,305,361,SE_LIST);
  label("Character / costume / CAW",327,12,240);make("COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,327,34,378,300,SE_MODEL);
  scene_add(h,SE_MODEL,"Unused");for(auto& r:ed->roster)scene_add(h,SE_MODEL,r.second);
  label("Animation",327,67,68);combo(SE_MODE,64);for(auto s:{"Automatic: native response","Roster idle","Manual PMC record","Bind pose"})scene_add(h,SE_MODE,s);
  label("Response",327,96,68);combo(SE_VARIANT,93);for(auto s:{"Default response","Conditional response 1","Conditional response 2","Conditional response 3","Conditional response 4"})scene_add(h,SE_VARIANT,s);
  label("PMC bank",327,125,68);combo(SE_BANK,122);for(auto& e:motionBanks)scene_add(h,SE_BANK,e.name);
  label("Record",327,154,68);combo(SE_CLIP,151);
  for(int i=0;i<4;++i){const char* labels[]={"X","Y","Z","Yaw (degrees)"};int y=190+(i/2)*30,x=327+(i%2)*190;label(labels[i],x,y,90);make("EDIT","",WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,x+92,y-2,85,24,SE_X+i);}
  make("BUTTON","Visible",BS_AUTOCHECKBOX|WS_TABSTOP,327,256,100,24,SE_VISIBLE);
  make("BUTTON","Attach prop",BS_AUTOCHECKBOX|WS_TABSTOP,435,256,115,24,SE_WEAPON);
  make("BUTTON","Root travel",BS_AUTOCHECKBOX|WS_TABSTOP,555,256,150,24,SE_ROOT);
  label("Track delay (30 Hz ticks; inspection)",327,289,264);
  make("EDIT","0",WS_BORDER|WS_TABSTOP|ES_NUMBER,600,286,105,24,SE_DELAY);
  make("BUTTON","Manual one-shot (hold first/final poses)",BS_AUTOCHECKBOX|WS_TABSTOP,327,312,378,24,SE_ONESHOT);
  make("BUTTON","Apply slot",WS_TABSTOP,327,345,112,28,SE_APPLY);
  make("BUTTON","Fill opponents",WS_TABSTOP,445,345,130,28,SE_FILL);
  make("BUTTON","Fill roster",WS_TABSTOP,581,345,124,28,SE_ROSTER);
  label("CAW body",327,380,73);make("COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP,400,377,112,160,SE_BODY);
  label("Hair",518,380,38);make("COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,558,377,147,240,SE_HAIR);
  for(auto n:caw_body_names)scene_add(h,SE_BODY,std::string(n));
  label("Working CLUT",327,405,100);make("COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP,430,402,275,180,SE_PALETTE);
  for(unsigned i=1;i<=6;++i)scene_add(h,SE_PALETTE,"Working palette "+std::to_string(i));
  make("BUTTON","Auto-arrange",WS_TABSTOP,12,402,145,28,SE_ARRANGE);
  make("BUTTON","Clear all",WS_TABSTOP,165,402,145,28,SE_CLEAR);
  make("BUTTON","Auto first opponent if slot 1 unused",BS_AUTOCHECKBOX|WS_TABSTOP,327,432,378,24,SE_AUTO);
  make("BUTTON","Mirror slot rotations",BS_AUTOCHECKBOX|WS_TABSTOP,12,432,305,24,SE_MIRROR);
  EnableWindow(GetDlgItem(h,SE_MIRROR),motionProfile.mirrorFromExecutable);
  make("BUTTON","Jobbers (test-case)",BS_AUTOCHECKBOX|WS_TABSTOP,12,463,152,24,SE_JOBBERS);
  make("BUTTON","Developers",BS_AUTOCHECKBOX|WS_TABSTOP,165,463,145,24,SE_DEVELOPERS);
  make("BUTTON","Include available CAWs",BS_AUTOCHECKBOX|WS_TABSTOP,327,463,205,24,SE_INCLUDE_CAW);
  make("BUTTON","Allow duplicates",BS_AUTOCHECKBOX|WS_TABSTOP,535,463,170,24,SE_DUPLICATES);
  label("Primary CAW body",12,500,125);make("COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP,140,497,150,160,SE_PRIMARY_BODY);
  label("Hair",310,500,55);make("COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,365,497,340,240,SE_PRIMARY_HAIR);
  for(auto n:caw_body_names)scene_add(h,SE_PRIMARY_BODY,std::string(n));
  label("Primary working CLUT",12,535,145);make("COMBOBOX","",CBS_DROPDOWNLIST|WS_TABSTOP,160,532,195,180,SE_PRIMARY_PALETTE);
  for(unsigned i=1;i<=6;++i)scene_add(h,SE_PRIMARY_PALETTE,"Working palette "+std::to_string(i));
  scene_variant_controls(h,SE_PRIMARY_BODY,SE_PRIMARY_HAIR,SE_PRIMARY_PALETTE,ed->primary);
  make("BUTTON","Mirror primary rotations",BS_AUTOCHECKBOX|WS_TABSTOP,370,532,335,24,SE_PRIMARY_MIRROR);
  CheckDlgButton(h,SE_PRIMARY_MIRROR,ed->primaryMirror?BST_CHECKED:BST_UNCHECKED);
  EnableWindow(GetDlgItem(h,SE_PRIMARY_MIRROR),motionProfile.mirrorFromExecutable);
  make("BUTTON","Align first paired response (authored XYZ)",BS_AUTOCHECKBOX|WS_TABSTOP,12,565,425,26,SE_AUTHORED_PAIR);
  CheckDlgButton(h,SE_AUTHORED_PAIR,ed->authoredPair?BST_CHECKED:BST_UNCHECKED);
  EnableWindow(GetDlgItem(h,SE_AUTHORED_PAIR),motionProfile.rootPlacementFromExecutable);
  make("BUTTON","Save scene",BS_DEFPUSHBUTTON|WS_TABSTOP,445,565,124,30,IDOK);
  make("BUTTON","Cancel",WS_TABSTOP,581,565,124,30,IDCANCEL);
  scene_editor_list(h,*ed);scene_editor_load(h,*ed);SetFocus(GetDlgItem(h,SE_LIST));return FALSE;
 }
 if(!ed)return FALSE;
 if(msg==WM_CLOSE||(msg==WM_COMMAND&&LOWORD(w)==IDCANCEL)){EndDialog(h,IDCANCEL);return TRUE;}
 if(msg!=WM_COMMAND)return FALSE;
 switch(LOWORD(w)){
 case SE_LIST:if(HIWORD(w)==LBN_SELCHANGE){
  auto row=SendDlgItemMessageA(h,SE_LIST,LB_GETCURSEL,0,0);if(row>=0&&size_t(row)<ed->slots.size()){
   if(scene_editor_read(h,*ed)){ed->current=size_t(row);scene_editor_list(h,*ed);scene_editor_load(h,*ed);}else SendDlgItemMessageA(h,SE_LIST,LB_SETCURSEL,ed->current,0);
  }
 }return TRUE;
 case SE_MODE:if(HIWORD(w)==CBN_SELCHANGE)scene_editor_mode(h);return TRUE;
 case SE_ONESHOT:if(HIWORD(w)==BN_CLICKED)scene_editor_mode(h);return TRUE;
 case SE_MODEL:if(HIWORD(w)==CBN_SELCHANGE){
  auto model=scene_combo(h,SE_MODEL);scene_variant_controls(h,SE_BODY,SE_HAIR,SE_PALETTE,model>0?ed->roster[size_t(model-1)].first:"");if(model>0){auto key=ed->roster[size_t(model-1)].first;auto b=mayhem::pmcModelBank(key,native_model_banks);if(external_model_key(key)){auto k=key.substr(9);auto bank=externalAssets.association(k,externalAssets.models[k].pmc,".pmc");if(!bank.empty())b="external:"+bank;}for(size_t i=0;i<motionBanks.size();++i)if(lower_asset(motionBanks[i].name)==b){scene_select(h,SE_BANK,int(i));scene_editor_records(h);break;}}
 }return TRUE;
 case SE_BANK:if(HIWORD(w)==CBN_SELCHANGE)scene_editor_records(h);return TRUE;
 case SE_APPLY:if(scene_editor_read(h,*ed))scene_editor_list(h,*ed);return TRUE;
 case SE_FILL:if(scene_editor_read(h,*ed)){
  auto chosen=ed->slots[ed->current];if(chosen.model.empty()||std::none_of(ed->roster.begin(),ed->roster.end(),[&](const auto& r){return r.first==caw_preset_id(chosen.model)&&r.available;})){MessageBoxA(h,"Select an available character first.","Fill slots",MB_OK|MB_ICONINFORMATION);return TRUE;}
  for(size_t i=0;i<mayhem::pmcOpponentSlots;++i){auto& s=ed->slots[i];auto pos=s.position;auto yaw=s.yawDegrees;s=chosen;s.position=pos;s.yawDegrees=yaw;}scene_editor_list(h,*ed);scene_editor_load(h,*ed);
 }return TRUE;
 case SE_ROSTER:if(!ed->roster.empty()&&scene_editor_read(h,*ed)){
  auto filled=mayhem::pmcFillRoster(ed->slots,ed->roster,selected?std::string(caw_preset_id(lower_asset(selected->name))):std::string{},{IsDlgButtonChecked(h,SE_INCLUDE_CAW)==BST_CHECKED,IsDlgButtonChecked(h,SE_DUPLICATES)==BST_CHECKED,IsDlgButtonChecked(h,SE_JOBBERS)==BST_CHECKED,IsDlgButtonChecked(h,SE_DEVELOPERS)==BST_CHECKED});
  ed->autoFirst=false;
  if(filled<mayhem::pmcOpponentSlots){auto message=std::to_string(filled)+" eligible characters assigned; remaining opponent slots left unused. Enable duplicates to fill all 59.";MessageBoxA(h,message.c_str(),"Fill roster",MB_OK|MB_ICONINFORMATION);}
  scene_editor_list(h,*ed);scene_editor_load(h,*ed);
 }return TRUE;
 case SE_ARRANGE:if(scene_editor_read(h,*ed)){for(size_t i=0;i<ed->slots.size();++i){ed->slots[i].position=mayhem::pmcSceneGrid(i);ed->slots[i].yawDegrees=mayhem::pmcSlotRole(i)==mayhem::PmcSceneRole::Opponent?180:0;}scene_editor_load(h,*ed);}return TRUE;
 case SE_CLEAR:ed->slots=mayhem::pmcSceneDefaults();ed->autoFirst=false;scene_editor_list(h,*ed);scene_editor_load(h,*ed);return TRUE;
 case IDOK:if(scene_editor_read(h,*ed)&&scene_variant_read(h,SE_PRIMARY_BODY,SE_PRIMARY_HAIR,SE_PRIMARY_PALETTE,ed->primary)){ed->primaryMirror=motionProfile.mirrorFromExecutable&&IsDlgButtonChecked(h,SE_PRIMARY_MIRROR)==BST_CHECKED;ed->authoredPair=IsDlgButtonChecked(h,SE_AUTHORED_PAIR)==BST_CHECKED;EndDialog(h,IDOK);}return TRUE;
 }
 return FALSE;
}
static void open_scene_editor(HWND h){
 if(!selected||!bindModel||!bindModel->skeletalPose||!root||(!external_active()&&lower_asset(root->name)!="motex.big"))return;
 SceneEditor editor;
 for(const auto& resource:root->children){
  if(external_active())break;
  auto name=lower_asset(resource.name);if(!name.ends_with(".p3o"))continue;
  // All full P3O skeletal layouts, plus known wrestler assets with static
  // geometry; no need to impose a synthetic 60-name roster restriction.
  try{auto model=mayhem::decodeObjP3O(resource.original);
   if(!model.skeletalPose&&motex_group(name).category!="Wrestlers")continue;
   auto identity=asset_identity(name);
   // The existing full wireframe CAW can be opted into automatic fill;
   // anonymous geometry variants remain manual choices, not named templates.
   bool caw=name=="wf_psx.p3o"&&model.skeletalPose;
   editor.roster.push_back({name,(identity.empty()?name:identity+" ["+name+"]")+(model.skeletalPose?"":" (static model)"),mayhem::pmcWrestlerIdentity(name),caw,true,model.skeletalPose});
  }catch(const std::exception&){}
 }
 for(auto& [key,f]:externalAssets.files)if(external_extension(key)==".p3o"){
  try{auto model=mayhem::decodeObjP3O(externalAssets.get(key).original);auto id=external_slot_key(key);
   editor.roster.push_back({id,f.current.name+" [external]",id,true,true,model.skeletalPose});
  }catch(const std::exception&){}
 }
 if(!external_active())for(const auto* name:{"NONE","WASP","BIONIC","INVISIBLE","GRID","MAYHEM","SAMURAI","DEATH","DIABLO","HILLBILLY","NUKE","CICLOPE","REF"}){
  auto key="caw:"+lower_asset(name);bool available=false;
  if(caw_composition_recipe(key))try{available=scene_asset(key).bind.skeletalPose;}catch(const std::exception&){}
  auto label=std::string("CAW ")+name;
  label+=available?(disc&&disc->prototype?" (retail-reference)":" (composed)"):" (assembly unavailable)";
  editor.roster.push_back({key,label,key,true,available,available});
 }
 if(!external_active())for(auto& r:caw_reconstructed_recipes){
  auto key="caw:"+std::string(r.key);bool available=false;try{available=scene_asset(key).bind.skeletalPose;}catch(const std::exception&){}
  auto label=std::string(r.key==std::string_view("damian")?"Damian":"Super Calo")+" (reconstructed CAW, provisional)"+(available?"":" (unavailable)");
  editor.roster.push_back({key,label,key,true,available,available});
 }
 // Keep defaults even if a supplied archive is incomplete.
 for(auto& s:editor.slots)if(!s.model.empty()&&std::none_of(editor.roster.begin(),editor.roster.end(),[&](const auto& r){return r.first==caw_preset_id(s.model);}))editor.roster.push_back({s.model,s.model+" (unavailable)",{},false,false});
 std::sort(editor.roster.begin(),editor.roster.end(),[](const auto& a,const auto& b){return a.second<b.second;});
 bool resume=motionPlaying;stop_motion();
 struct alignas(DWORD) Template{DLGTEMPLATE dlg;WORD menu,cls,title;};
 Template t{};t.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;t.dlg.cx=400;t.dlg.cy=280;
 if(DialogBoxIndirectParamW(GetModuleHandleA(nullptr),&t.dlg,h,scene_editor_proc,reinterpret_cast<LPARAM>(&editor))==IDOK){
  sceneSlots=std::move(editor.slots);sceneAutoFirst=editor.autoFirst;scenePrimaryMirror=editor.primaryMirror;sceneAuthoredPair=editor.authoredPair;invalidate_scene();motion_buttons();
  auto target=sceneCawItems.find(editor.primary);
  if(selected&&editor.primary!=selected->name&&target!=sceneCawItems.end())TreeView_SelectItem(tree,target->second);
  else preview(selected);
 }
 if(resume)start_motion();
}
#include "arena_lighting_editor.hpp"
#include "ring_colours_editor.hpp"
#include "ring_size_editor.hpp"
static void graphics_menu(HWND h){
 if(!camera_active())return;
 HMENU menu=CreatePopupMenu(),res=CreatePopupMenu(),aspect=CreatePopupMenu(),ss=CreatePopupMenu(),ms=CreatePopupMenu(),osd=CreatePopupMenu(),backend=CreatePopupMenu();
 auto item=[](HMENU m,unsigned id,const char* label,bool checked=false){AppendMenuA(m,MF_STRING|(checked?MF_CHECKED:0),id,label);};
 auto submenu=[&](HMENU m,const char* label){AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(m),label);};
 item(res,1000,"Auto (physical viewport)",!renderPreset&&!renderCustom.w);
 for(size_t i=0;i<mayhem::resolutionHeights.size();i++)item(res,1001+unsigned(i),mayhem::resolutionLabels[i],renderPreset==mayhem::resolutionHeights[i]&&!renderCustom.w);
 item(res,1020,"Custom width x height...",renderCustom.w!=0);submenu(res,"Render resolution");
 const char* aspects[]={"Auto (viewport / monitor for presets)","Monitor native aspect","4:3","16:9","DCI 256:135 (4096 x 2160)"};
 for(unsigned i=0;i<5;i++)item(aspect,1030+i,aspects[i],renderAspect==i);submenu(aspect,"Aspect ratio");
 for(auto n:mayhem::supersampleHalves){std::string name=n==2?"Off (1x)":std::to_string(n/2)+(n%2?".5x":".0x");item(ss,1040+n,name.c_str(),ssHalf==n);}submenu(ss,"Supersampling (per axis)");
 for(unsigned n:{1u,2u,4u,8u}){std::string label=n==1?"Off":std::to_string(n)+"x";item(ms,1050+n,label.c_str(),aaSamples==n);}submenu(ms,"Native MSAA (GPU)");
 item(menu,1060,"FXAA (post-process)",fxaa);item(menu,1061,"VSync",vsync);
 const char* backends[]={"Vulkan Direct","OpenGL Direct","DirectX 11 Direct","DirectX 12 Direct","Software"};
 for(unsigned i=0;i<5;i++)item(backend,1080+i,backends[i],SendMessageA(modelBackend,CB_GETCURSEL,0,0)==i);
 submenu(backend,"Renderer");
 item(osd,1070,"Off",diagnosticMode==0);item(osd,1071,"Compact",diagnosticMode==1);item(osd,1072,"Detailed",diagnosticMode==2);submenu(osd,"Diagnostics (F10)");
 item(menu,1090,"Export full render PNG (F12)");
 if(motion_model_available())item(menu,1101,"Animation Diagnostics (F8)...");
 if(!arenaRig.fixtures.empty())item(menu,1100,"Arena Lighting Editor...");
 if(ring_selection_kind()>=0)item(menu,1102,"Ring Colour Editor...");
 if(ring_size_available())item(menu,1103,"Ring Size Scaler...",ringSize!=mayhem::RingSize{});
 POINT pt{};GetCursorPos(&pt);auto cmd=TrackPopupMenu(menu,TPM_RETURNCMD|TPM_NONOTIFY|TPM_RIGHTBUTTON,pt.x,pt.y,0,h,nullptr);DestroyMenu(menu);
 if(!cmd)return;
 if(cmd==1090){save(true);return;}
 if(cmd==1100){openLightingEditor(h);return;}
 if(cmd==1101){open_animation_diagnostics(h);return;}
 if(cmd==1102){openRingEditor(h);return;}
 if(cmd==1103){openRingSizeEditor(h);return;}
 if(cmd>=1070&&cmd<=1072){diagnosticMode=cmd-1070;refresh_diagnostics();return;}
 if(cmd==1000){renderPreset=0;renderCustom={0,0};}
 else if(cmd>=1001&&cmd<1001+mayhem::resolutionHeights.size()){renderPreset=mayhem::resolutionHeights[cmd-1001];renderCustom={0,0};}
 else if(cmd==1020){
  struct alignas(DWORD) Template{DLGTEMPLATE dlg;WORD menu,cls,title;};
  Template t{};t.dlg.style=WS_POPUP|WS_CAPTION|WS_SYSMENU|DS_MODALFRAME|DS_CENTER;t.dlg.cx=180;t.dlg.cy=95;
  if(DialogBoxIndirectParamW(GetModuleHandleA(nullptr),&t.dlg,h,custom_resolution_proc,0)!=IDOK)return;
 }
 else if(cmd>=1030&&cmd<=1034){renderAspect=cmd-1030;renderCustom={0,0};}
 else if(cmd>=1042&&cmd<=1048)ssHalf=cmd-1040;
 else if(cmd>=1051&&cmd<=1058)aaSamples=cmd-1050;
 else if(cmd==1060)fxaa=!fxaa;else if(cmd==1061)vsync=!vsync;
 else if(cmd>=1080&&cmd<=1084){SendMessageA(modelBackend,CB_SETCURSEL,cmd-1080,0);reset_gpu();}
 gpuFault.clear();frameIntervals.clear();lastPresentation={};preview(selected);redraw_preview();
}

static void camera_limit(){modelCamera.pitch=std::clamp(modelCamera.pitch,-90.,90.);modelCamera.zoom=std::clamp(modelCamera.zoom,.25,8.);modelCamera.panX=std::clamp(modelCamera.panX,-2048.,2048.);modelCamera.panY=std::clamp(modelCamera.panY,-2048.,2048.);modelCamera.panZ=std::clamp(modelCamera.panZ,-4.,4.);modelCamera.yaw=std::fmod(modelCamera.yaw+360.,360.);modelCamera.roll=std::fmod(modelCamera.roll+360.,360.);}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 try{switch(m){
 case WM_CREATE:{
 win=h;uiDpi=GetDpiForWindow(h);if(!uiDpi)uiDpi=96;make_ui_font();auto button=[&](const char* s,int id,int x){uiCreate("BUTTON",s,WS_CHILD|WS_VISIBLE,x,8,130,28,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);};
 DragAcceptFiles(h,TRUE);
 button("Open disc",1,8);button("Export raw",2,146);button("Export PNG",3,284);button("Extract tree",4,422);button("Play video",7,560);button("Export MP4",8,698);button("Export animation",15,836);
 uiCreate("BUTTON","Audit P3O",WS_CHILD|WS_VISIBLE,974,8,100,28,h,(HMENU)24,nullptr,nullptr);
 externalImportButton=uiCreate("BUTTON","Import external files...",WS_CHILD|WS_VISIBLE|WS_TABSTOP,8,44,220,26,h,(HMENU)EXT_IMPORT,nullptr,nullptr);
 externalReloadButton=uiCreate("BUTTON","Reload external files",WS_CHILD|WS_VISIBLE|WS_TABSTOP,236,44,155,26,h,(HMENU)EXT_RELOAD,nullptr,nullptr);
 externalOptionsButton=uiCreate("BUTTON","External options...",WS_CHILD|WS_VISIBLE|WS_TABSTOP,398,44,158,26,h,(HMENU)EXT_OPTIONS,nullptr,nullptr);
 externalCategoryCombo=uiCreate("COMBOBOX","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,8,74,220,180,h,(HMENU)EXT_CATEGORY,nullptr,nullptr);
 for(auto label:external_categories)SendMessageA(externalCategoryCombo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(label));SendMessageA(externalCategoryCombo,CB_SETCURSEL,0,0);
 externalRemoveButton=uiCreate("BUTTON","Remove selected asset",WS_CHILD|WS_VISIBLE|WS_TABSTOP,236,74,155,26,h,(HMENU)EXT_REMOVE,nullptr,nullptr);
 externalClearButton=uiCreate("BUTTON","Clear external assets",WS_CHILD|WS_VISIBLE|WS_TABSTOP,398,74,158,26,h,(HMENU)EXT_CLEAR,nullptr,nullptr);
 files=uiCreate("LISTBOX","",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL|LBS_NOTIFY,8,externalBaseTop,220,400,h,(HMENU)5,nullptr,nullptr);
 visible_files.push_back("External Assets");SendMessageA(files,LB_ADDSTRING,0,reinterpret_cast<LPARAM>("External Assets"));
 tree=uiCreate(WC_TREEVIEWA,"",WS_CHILD|WS_VISIBLE|WS_BORDER|TVS_HASLINES|TVS_LINESATROOT|TVS_HASBUTTONS,236,externalBaseTop,320,400,h,(HMENU)6,nullptr,nullptr);
 for(auto c:{files,tree}){SetWindowSubclass(c,external_drop_subclass,1,0);DragAcceptFiles(c,TRUE);}
 musicSearch=uiCreate("EDIT","",WS_CHILD|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,236,externalBaseTop,320,24,h,(HMENU)73,nullptr,nullptr);
 SendMessageW(musicSearch,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L"Name/title | bpm: 110 | history: Hall | switch: Hall"));
 SendMessageA(musicSearch,EM_SETLIMITTEXT,255,0);
 cawFilter=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,236,externalBaseTop,320,190,h,(HMENU)25,nullptr,nullptr);
 for(auto v:{"CAW: All records","CAW: Identical","CAW: Modified","CAW: Build-exclusive scoped keys","CAW: Unidentified menu identity","CAW: Not compared"})SendMessageA(cawFilter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(v));
 for(auto preset:caw_named_presets){auto title="Preset sources (retail): "+std::string(preset);SendMessageA(cawFilter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(title.c_str()));}
 SendMessageA(cawFilter,CB_SETCURSEL,0,0);
 cawCompare=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,236,externalBaseTop+26,320,100,h,(HMENU)26,nullptr,nullptr);
 cawPalette=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,236,externalBaseTop+52,320,230,h,(HMENU)27,nullptr,nullptr);
 SendMessageA(cawPalette,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Preview: embedded CLUT"));
 for(unsigned i=0;i<7;++i){auto v="Preview: external CLUT candidate "+std::to_string(i);SendMessageA(cawPalette,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(v.c_str()));}
 SendMessageA(cawPalette,CB_SETCURSEL,0,0);
 expandPalettes=uiCreate("BUTTON","Expand all.pal palettes",WS_CHILD|BS_AUTOCHECKBOX,236,externalBaseTop+79,320,24,h,(HMENU)28,nullptr,nullptr);
 paletteIndex=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,564,76,280,240,h,(HMENU)29,nullptr,nullptr);
 paletteTim=uiCreate("BUTTON","Export TIM",WS_CHILD,850,76,105,24,h,(HMENU)30,nullptr,nullptr);
 paletteCompare=uiCreate("BUTTON","Compare TIM...",WS_CHILD,960,76,120,24,h,(HMENU)31,nullptr,nullptr);
 uiCreate("STATIC","Display filtering",WS_CHILD|WS_VISIBLE,564,44,100,30,h,nullptr,nullptr,nullptr);
 filter=uiCreate("COMBOBOX","",WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST,666,44,145,160,h,(HMENU)9,nullptr,nullptr);
 for(auto s:{"Nearest neighbour","Bilinear","Bicubic"})SendMessageA(filter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));SendMessageA(filter,CB_SETCURSEL,0,0);
 keyToggle=uiCreate("BUTTON","Alpha Transparencies On/Off",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,815,44,250,24,h,(HMENU)10,nullptr,nullptr);SendMessageA(keyToggle,BM_SETCHECK,BST_CHECKED,0);
 playSprite=uiCreate("BUTTON","Play sprites",WS_CHILD|WS_VISIBLE,564,76,100,24,h,(HMENU)11,nullptr,nullptr);spriteControls.push_back(playSprite);
 spriteControls.push_back(uiCreate("BUTTON","<",WS_CHILD|WS_VISIBLE,668,76,30,24,h,(HMENU)12,nullptr,nullptr));spriteControls.push_back(uiCreate("BUTTON",">",WS_CHILD|WS_VISIBLE,702,76,30,24,h,(HMENU)13,nullptr,nullptr));
 spriteControls.push_back(uiCreate("STATIC","Playback Speed.",WS_CHILD|WS_VISIBLE,736,80,120,22,h,nullptr,nullptr,nullptr));
 asfPlayButton=uiCreate("BUTTON","Play ASF",WS_CHILD,564,76,110,24,h,(HMENU)71,nullptr,nullptr);
 asfStopButton=uiCreate("BUTTON","Stop ASF",WS_CHILD,682,76,110,24,h,(HMENU)72,nullptr,nullptr);
 asfExportButton=uiCreate("BUTTON","Export audio...",WS_CHILD|WS_TABSTOP,800,76,170,24,h,(HMENU)75,nullptr,nullptr);
 musicResearchSearch=uiCreate("EDIT","",WS_CHILD|WS_BORDER|WS_TABSTOP|ES_AUTOHSCROLL,564,132,440,24,h,(HMENU)74,nullptr,nullptr);
 SendMessageW(musicResearchSearch,EM_SETCUEBANNER,FALSE,reinterpret_cast<LPARAM>(L"CD reference search | bpm: 110 | title, artist, wrestler"));
 SendMessageA(musicResearchSearch,EM_SETLIMITTEXT,255,0);
 musicResearchText=uiCreate("EDIT","",WS_CHILD|WS_BORDER|WS_TABSTOP|ES_MULTILINE|ES_READONLY|ES_AUTOVSCROLL|WS_VSCROLL,564,160,440,400,h,nullptr,nullptr,nullptr);
 SendMessageA(musicResearchText,EM_SETLIMITTEXT,65535,0);
 fpsBox=uiCreate("COMBOBOX","",WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST,860,76,80,140,h,(HMENU)14,nullptr,nullptr);for(auto s:{"1x","1.5x","2x"})SendMessageA(fpsBox,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));SendMessageA(fpsBox,CB_SETCURSEL,0,0);
 spriteControls.push_back(fpsBox);
 modelMode=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,564,76,173,160,h,(HMENU)16,nullptr,nullptr);
 modelControls.push_back(modelMode);
 modelControls.push_back(uiCreate("STATIC","Texture filtering",WS_CHILD,815,44,100,30,h,nullptr,nullptr,nullptr));
 textureFilter=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,920,44,160,160,h,(HMENU)36,nullptr,nullptr);
 modelControls.push_back(textureFilter);
 for(auto s:{"Nearest neighbour","Bilinear","Bicubic","Trilinear"})SendMessageA(textureFilter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));
 SendMessageA(textureFilter,CB_SETCURSEL,0,0);
 for(auto s:{"Model wireframe","Untextured model","Textured model"})SendMessageA(modelMode,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));
 SendMessageA(modelMode,CB_SETCURSEL,2,0);
 auto modelButton=[&](const char* name,int id,int x,int width){modelControls.push_back(uiCreate("BUTTON",name,WS_CHILD,x,76,width,24,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr));};
 modelButton("Yaw-",17,741,42);modelButton("Yaw+",18,785,42);
 modelButton("Pitch-",19,829,45);modelButton("Pitch+",20,876,45);
 modelButton("Zoom-",21,923,48);modelButton("Zoom+",22,973,48);
 modelButton("Report",23,1023,58);
 modelControls.push_back(uiCreate("BUTTON","Fullscreen (F11)",WS_CHILD,564,0,175,24,h,(HMENU)40,nullptr,nullptr));
 modelObj=uiCreate("BUTTON","Export OBJ...",WS_CHILD,564,104,110,24,h,(HMENU)33,nullptr,nullptr);
 modelControls.push_back(modelObj);EnableWindow(modelObj,FALSE);
 modelControls.push_back(uiCreate("BUTTON","Reset camera",WS_CHILD,680,104,110,24,h,(HMENU)34,nullptr,nullptr));
 modelEffect=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,796,104,285,100,h,(HMENU)35,nullptr,nullptr);
 modelControls.push_back(modelEffect);
 for(auto v:{"Effect: None","Effect: Colour wash (experimental)"})SendMessageA(modelEffect,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(v));
 SendMessageA(modelEffect,CB_SETCURSEL,0,0);
 mipFilter=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,564,130,245,130,h,(HMENU)38,nullptr,nullptr);
 modelControls.push_back(mipFilter);
 for(auto v:{"Mipmaps: Off","Mipmaps: Nearest level","Mipmaps: Blend levels"})SendMessageA(mipFilter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(v));
 SendMessageA(mipFilter,CB_SETCURSEL,0,0);
 anisoFilter=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,815,130,265,160,h,(HMENU)39,nullptr,nullptr);
 modelControls.push_back(anisoFilter);
 for(auto v:{"Anisotropic: Off","Anisotropic: 2x","Anisotropic: 4x","Anisotropic: 8x","Anisotropic: 16x"})SendMessageA(anisoFilter,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(v));
 SendMessageA(anisoFilter,CB_SETCURSEL,0,0);
 modelBackend=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST,564,640,175,160,h,(HMENU)37,nullptr,nullptr);
 modelControls.push_back(modelBackend);
 for(auto v:{"Vulkan Direct (auto)","OpenGL Direct (4.5)","DirectX 11 Direct","DirectX 12 Direct","Software renderer"})SendMessageA(modelBackend,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(v));
#ifdef MAYHEM_DIRECT_VULKAN
 SendMessageA(modelBackend,CB_SETCURSEL,0,0);
#else
 SendMessageA(modelBackend,CB_SETCURSEL,1,0);
#endif
 motionBank=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,564,158,172,260,h,(HMENU)41,nullptr,nullptr);
 motionClip=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,740,158,170,260,h,(HMENU)42,nullptr,nullptr);
 motionPlay=uiCreate("BUTTON","Play PMC",WS_CHILD,914,158,80,24,h,(HMENU)43,nullptr,nullptr);
 motionPrev=uiCreate("BUTTON","<",WS_CHILD,998,158,38,24,h,(HMENU)44,nullptr,nullptr);
 motionNext=uiCreate("BUTTON",">",WS_CHILD,1040,158,38,24,h,(HMENU)45,nullptr,nullptr);
 motionRoot=uiCreate("BUTTON","Root travel (WIP)",WS_CHILD|BS_AUTOCHECKBOX,564,184,130,24,h,(HMENU)46,nullptr,nullptr);
 motionPair=uiCreate("BUTTON","Compare pair",WS_CHILD|BS_AUTOCHECKBOX,850,184,120,24,h,(HMENU)48,nullptr,nullptr);
 motionType=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,564,210,220,220,h,(HMENU)49,nullptr,nullptr);
 for(auto name:mayhem::pmcMoveTypeNames)SendMessageA(motionType,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
 SendMessageA(motionType,CB_SETCURSEL,0,0);
 SendMessageA(motionType,CB_SETDROPPEDWIDTH,ui_px(250),0);
 motionParticipants=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,790,210,180,220,h,(HMENU)50,nullptr,nullptr);
 motionSearchLabel=uiCreate("STATIC","Find move / label / title:",WS_CHILD,564,238,148,20,h,nullptr,nullptr,nullptr);
 motionSearch=uiCreate("EDIT","",WS_CHILD|WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,716,236,362,22,h,(HMENU)54,nullptr,nullptr);
 SendMessageA(motionSearch,EM_SETLIMITTEXT,255,0);
 motionOpponents=uiCreate("BUTTON","Scene (67)",WS_CHILD,974,210,104,24,h,(HMENU)52,nullptr,nullptr);
 for(auto name:mayhem::pmcParticipantNames)SendMessageA(motionParticipants,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
 SendMessageA(motionParticipants,CB_SETCURSEL,0,0);
 motionCategory=uiCreate("COMBOBOX","",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,696,184,150,260,h,(HMENU)47,nullptr,nullptr);
 for(auto name:mayhem::pmcCategoryNames)SendMessageA(motionCategory,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(name));
 SendMessageA(motionCategory,CB_SETCURSEL,0,0);
 SendMessageA(motionBank,CB_SETDROPPEDWIDTH,ui_px(380),0);SendMessageA(motionClip,CB_SETDROPPEDWIDTH,ui_px(480),0);
 motion_buttons();
 graphicsButton=uiCreate("BUTTON","Graphics (F9) / OSD (F10)",WS_CHILD,744,640,225,24,h,(HMENU)51,nullptr,nullptr);modelControls.push_back(graphicsButton);
 cameraGuide=uiCreate("STATIC","Mouse rotate/pan/roll | wheel zoom | F9 graphics | F10 diagnostics",WS_CHILD,744,665,330,38,h,nullptr,nullptr,nullptr);modelControls.push_back(cameraGuide);
 frameLabel=uiCreate("STATIC","",WS_CHILD|WS_VISIBLE,680,104,396,22,h,nullptr,nullptr,nullptr);
 diagnostics=CreateWindowA("MayhemDiagnostics","",WS_CHILD|WS_CLIPSIBLINGS,0,0,1,1,h,nullptr,GetModuleHandleA(nullptr),nullptr);SetTimer(h,5,500,nullptr);
 status=uiCreate("STATIC","Import external files or open a Mayhem disc image.",WS_CHILD|WS_VISIBLE,8,450,900,24,h,nullptr,nullptr,nullptr);external_update_controls();return 0;}
 case WM_DPICHANGED:{
  unsigned old=uiDpi;uiDpi=HIWORD(w);if(!uiDpi)uiDpi=old;auto oldFont=uiFont;make_ui_font();
  for(HWND c=GetWindow(h,GW_CHILD);c;c=GetWindow(c,GW_HWNDNEXT))if(c!=gpuChild&&c!=diagnostics){RECT r{};GetWindowRect(c,&r);MapWindowPoints(nullptr,h,reinterpret_cast<POINT*>(&r),2);char cls[32]{};GetClassNameA(c,cls,32);int height=r.bottom-r.top;if(!lstrcmpiA(cls,"ComboBox"))height=MulDiv(260,int(old),96);MoveWindow(c,MulDiv(r.left,int(uiDpi),int(old)),MulDiv(r.top,int(uiDpi),int(old)),MulDiv(r.right-r.left,int(uiDpi),int(old)),MulDiv(height,int(uiDpi),int(old)),TRUE);SendMessageA(c,WM_SETFONT,WPARAM(uiFont),TRUE);}
  if(oldFont)DeleteObject(oldFont);auto r=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;
 }
 case WM_SIZE:{int width=ui_logical(LOWORD(l)),height=ui_logical(HIWORD(l));if(previewFullscreen){if(w!=SIZE_MINIMIZED&&camera_active())preview(selected);return 0;}uiMove(GetDlgItem(h,40),564,std::max(210,height-46),175,24,TRUE);int body=std::max(0,height-externalBaseTop-36);uiMove(files,8,externalBaseTop,220,body,TRUE);{int top=caw_tree_top();uiMove(tree,236,top,320,std::max(0,height-top-36),TRUE);}{int lx=camera_active()&&motion_model_available()?974:564;uiMove(frameLabel,lx,camera_active()?184:104,std::max(0,width-lx-8),24,TRUE);}uiMove(modelBackend,564,std::max(182,height-72),175,160,TRUE);uiMove(graphicsButton,744,std::max(182,height-72),225,24,TRUE);uiMove(cameraGuide,974,std::max(182,height-72),std::max(0,width-982),38,TRUE);uiMove(status,8,height-30,std::max(0,width-16),24,TRUE);
 uiMove(musicResearchSearch,564,132,std::max(0,width-572),24,TRUE);uiMove(musicResearchText,564,160,std::max(0,width-572),std::max(0,height-196),TRUE);
 if(camera_active()){if(w==SIZE_MINIMIZED||width<=572||height<=(motion_controls_visible()?332:282)){hide_gpu();hide_diagnostics();}else preview(selected);}return 0;}
 case WM_TIMER:if(w==8){update_asf_status();return 0;}if(w==7){if(camera_active()&&!IsIconic(h)&&arenaLighting.enabled&&arenaLighting.animate&&!arenaLighting.blackout&&!arenaRig.fixtures.empty()&&!motionPlaying)preview(selected);return 0;}if(w==5){if(gpuActive&&diagnosticMode==2)gpuCounters.collect();refresh_diagnostics();return 0;}if(w==6){KillTimer(h,6);if(camera_active()&&!IsIconic(h))preview(selected);return 0;}if(w==1&&playing&&selected&&frameCount>1){frame=(frame+1)%frameCount;preview(selected);}else if(w==2&&camera_active()&&!IsIconic(h)&&!motionPlaying){preview(selected);}else if(w==3&&motionPlaying&&motionDuration>1&&camera_active()&&!IsIconic(h)){
  auto elapsed=GetTickCount64()-motionStarted;
  unsigned tick=mayhem::pmcPlaybackTick(motionStartTick,elapsed,motionDuration);
  if(tick!=motionTick){motionTick=tick;preview(selected);}
 }return 0;
 case WM_DROPFILES:external_import_drop(reinterpret_cast<HDROP>(w),h);return 0;
 case WM_CONTEXTMENU:if(reinterpret_cast<HWND>(w)==tree&&external_active()){external_context_menu(h,{short(LOWORD(l)),short(HIWORD(l))});return 0;}break;
 case WM_COMMAND: switch(LOWORD(w)){
  case 75:audio_export_menu();break;
  case 71:if(selected_asf(selected)){
   if(!asfPlayer.loaded())asfPlayer.load(selected->original);
   asfPlayer.toggle();SetTimer(h,8,250,nullptr);update_asf_status();
  }break;
  case 72:if(selected_asf(selected)){asfPlayer.stop();update_asf_status();}break;
  case 74:if(HIWORD(w)==EN_CHANGE&&music_active()){
   char query[256]{};GetWindowTextA(musicResearchSearch,query,int(sizeof(query)));musicResearchQuery=query;
   update_music_research(); // Independent CD filtering must not reset the tree or stop ASF playback.
  }break;
  case 73:if(HIWORD(w)==EN_CHANGE&&music_active()){
   char query[256]{};GetWindowTextA(musicSearch,query,int(sizeof(query)));musicQuery=query;
   TreeView_DeleteAllItems(tree);clear_preview();insert(*root,TVI_ROOT);preview(root.get());
  }break;
 case EXT_OPTIONS:if(previewFullscreen)toggle_fullscreen(h);external_menu(h);break;case EXT_SHOW:if(previewFullscreen)toggle_fullscreen(h);show_external();break;
 case EXT_IMPORT:if(previewFullscreen)toggle_fullscreen(h);external_import_selected(h);break;
 case EXT_RELOAD:if(previewFullscreen)toggle_fullscreen(h);external_reload();break;
 case EXT_REMOVE:if(previewFullscreen)toggle_fullscreen(h);external_remove_selected();break;
 case EXT_CLEAR:if(previewFullscreen)toggle_fullscreen(h);external_clear(h);break;
 case EXT_CATEGORY:if(HIWORD(w)==CBN_SELCHANGE&&external_active()){auto cat=external_current_category();if(externalCategoryItems[cat])TreeView_SelectItem(tree,externalCategoryItems[cat]);}break;
 case 52:open_scene_editor(h);break;
 case 53:open_animation_diagnostics(h);break;
 case 41:if(HIWORD(w)==CBN_SELCHANGE&&camera_active()&&motion_model_available()){select_motion_bank();preview(selected);}break;
 case 54:if(HIWORD(w)==EN_CHANGE&&camera_active()&&motion_model_available()){filter_motion_clips();preview(selected);}break;
 case 50:case 49:case 47:if(HIWORD(w)==CBN_SELCHANGE&&camera_active()&&motion_model_available()){filter_motion_clips();preview(selected);}break;
 case 42:if(HIWORD(w)==CBN_SELCHANGE&&camera_active()&&motion_model_available()){select_motion_clip();preview(selected);}break;
 case 43:if(camera_active()&&motionDuration>1){
  if(motionPlaying)stop_motion();else start_motion();
 }break;
 case 44:case 45:if(camera_active()&&motionDuration>1){
  stop_motion();unsigned count=motionDuration;motionTick=(motionTick+count+(LOWORD(w)==44?count-1:1))%count;preview(selected);
 }break;
 case 48:case 46:if(activeMotion&&camera_active())preview(selected);break;
 case 40:toggle_fullscreen(h);break;
 case 51:graphics_menu(h);break;
 case 37:if(HIWORD(w)==CBN_SELCHANGE&&camera_active()){
 gpuFault.clear();reset_gpu();
 preview(selected);
 }break;
 case 38:case 39:case 36:if(HIWORD(w)==CBN_SELCHANGE&&camera_active())preview(selected);break;
 case 35:if(HIWORD(w)==CBN_SELCHANGE&&camera_active()){
  if(SendMessageA(modelEffect,CB_GETCURSEL,0,0)==1)SetTimer(h,2,34,nullptr);else KillTimer(h,2);
  preview(selected);
 }break;
 case 16:if(HIWORD(w)==CBN_SELCHANGE&&camera_active()){
  KillTimer(h,2);SendMessageA(modelEffect,CB_SETCURSEL,0,0);preview(selected);
 }break;
 case 17:case 18:case 19:case 20:case 21:case 22:
 if(selected&&is_model_name(selected->name)){
  switch(LOWORD(w)){
   case 17:modelCamera.yaw=std::fmod(modelCamera.yaw-15+360,360);break;
   case 18:modelCamera.yaw=std::fmod(modelCamera.yaw+15,360);break;
   case 19:modelCamera.pitch=std::clamp(modelCamera.pitch-15.,-90.,90.);break;
   case 20:modelCamera.pitch=std::clamp(modelCamera.pitch+15.,-90.,90.);break;
   case 21:modelCamera.zoom=std::max(.25,modelCamera.zoom/1.25);break;
   case 22:modelCamera.zoom=std::min(8.,modelCamera.zoom*1.25);break;
  }
  preview(selected);
 }break;
 case 25:case 26:if(HIWORD(w)==CBN_SELCHANGE)refresh_caw_tree();break;
 case 28:if(HIWORD(w)==BN_CLICKED)refresh_caw_tree();break;
 case 29:if(HIWORD(w)==CBN_SELCHANGE&&virtual_palette_index(selected)>=0)palette_colour_info(unsigned(SendMessageA(paletteIndex,CB_GETCURSEL,0,0)));break;
 case 30:export_palette_tim();break;
 case 31:compare_palette_tim();break;
 case 33:export_obj();break;
 case 34:if(camera_active()){modelCamera={};preview(selected);}break;
 case 27:if(HIWORD(w)==CBN_SELCHANGE&&selected)preview(selected);break;
 case 24:audit_p3o();break;
 case 23:if(!modelReport.empty())MessageBoxA(h,modelReport.c_str(),"P3O layout probe (Ctrl+C copies report)",MB_OK|MB_ICONINFORMATION);break;
 case 1:open_disc();break;case 2:save(false);break;case 3:save(true);break;case 4:extract();break;case 7:movie(true);break;case 8:movie(false);break;case 15:export_animation();break;case 11:if(frameCount>1){playing=!playing;SetWindowTextA(playSprite,playing?"Pause sprites":"Play sprites");if(playing){const double rates[]={1.0,1.5,2.0};double fps=frameCount*rates[std::clamp(int(SendMessageA(fpsBox,CB_GETCURSEL,0,0)),0,2)];SetTimer(h,1,std::max(1u,unsigned(std::lround(1000.0/fps))),nullptr);}else KillTimer(h,1);}break;case 12:case 13:if(selected&&frameCount>1){frame=(frame+frameCount+(LOWORD(w)==12?-1:1))%frameCount;preview(selected);}break;case 14:if(HIWORD(w)==CBN_SELCHANGE&&selected&&frameCount>1){preview(selected);}if(playing&&HIWORD(w)==CBN_SELCHANGE){const double rates[]={1.0,1.5,2.0};double fps=frameCount*rates[std::clamp(int(SendMessageA(fpsBox,CB_GETCURSEL,0,0)),0,2)];SetTimer(h,1,std::max(1u,unsigned(std::lround(1000.0/fps))),nullptr);}break;case 9:if(HIWORD(w)==CBN_SELCHANGE){if(camera_active())preview(selected);else redraw_preview();}break;case 10:if(selected)preview(selected);break;case 5:if(HIWORD(w)==LBN_SELCHANGE)load_file();break;}return 0;
 case WM_NOTIFY:{auto* n=reinterpret_cast<NMHDR*>(l);
 if(n->hwndFrom==tree&&n->code==TVN_SELCHANGEDA){
  auto* change=reinterpret_cast<NMTREEVIEWA*>(l);
  auto cat=external_category_for_item(change->itemNew.hItem);
  if(cat>=0)SendMessageA(externalCategoryCombo,CB_SETCURSEL,cat,0);
  preview(reinterpret_cast<ResourceNode*>(change->itemNew.lParam));external_update_controls();
  if(cat>=0&&!change->itemNew.lParam)info(std::string(external_categories[cat])+" - click Import external files or drop files onto this category.");
 }else if(n->hwndFrom==tree&&n->code==NM_RCLICK&&external_active()){
  POINT pt{};GetCursorPos(&pt);external_context_menu(h,pt);return TRUE;
 }return 0;}
 case WM_KILLFOCUS:cameraFocus=false;break;
 case WM_CAPTURECHANGED:cameraDrag=0;break;
 case WM_KEYDOWN:if(w==VK_F8&&camera_active()){if(!(l&(1L<<30)))open_animation_diagnostics(h);return 0;}if(w==VK_F12&&camera_active()){if(!(l&(1L<<30)))save(true);return 0;}if(w==VK_F9&&camera_active()){if(!(l&(1L<<30)))graphics_menu(h);return 0;}if(w==VK_F10&&camera_active()){if(!(l&(1L<<30))){diagnosticMode=(diagnosticMode+1)%3;refresh_diagnostics();}return 0;}if(w==VK_F11&&camera_active()){if(!(l&(1L<<30)))toggle_fullscreen(h);return 0;}if(w==VK_ESCAPE&&previewFullscreen){toggle_fullscreen(h);return 0;}if(cameraFocus&&camera_active()){
 bool shift=(GetKeyState(VK_SHIFT)&0x8000)!=0;
 switch(w){
 case VK_LEFT:if(shift)modelCamera.panX-=16;else modelCamera.yaw-=5;break;
 case VK_RIGHT:if(shift)modelCamera.panX+=16;else modelCamera.yaw+=5;break;
 case VK_UP:if(shift)modelCamera.panZ+=.1;else modelCamera.pitch-=5;break;
 case VK_DOWN:if(shift)modelCamera.panZ-=.1;else modelCamera.pitch+=5;break;
 case 'A':modelCamera.roll-=5;break;case 'D':modelCamera.roll+=5;break;
 case 'W':modelCamera.panY-=16;break;case 'S':modelCamera.panY+=16;break;
 case VK_ADD:case VK_OEM_PLUS:modelCamera.zoom*=1.15;break;
 case VK_SUBTRACT:case VK_OEM_MINUS:modelCamera.zoom/=1.15;break;
 case VK_HOME:modelCamera={};break;default:return DefWindowProcA(h,m,w,l);
 }camera_limit();preview(selected);return 0;}break;
 case WM_MOUSEWHEEL:{POINT pt{short(LOWORD(l)),short(HIWORD(l))};ScreenToClient(h,&pt);if(camera_hit(h,pt.x,pt.y)){SetFocus(h);cameraFocus=true;modelCamera.zoom*=std::pow(1.15,double(short(HIWORD(w)))/WHEEL_DELTA);camera_limit();preview(selected);return 0;}break;}
 case WM_MOUSEMOVE:if(cameraDrag&&camera_active()){POINT pt{short(LOWORD(l)),short(HIWORD(l))};double dx=double(pt.x-cameraLast.x)*96/uiDpi,dy=double(pt.y-cameraLast.y)*96/uiDpi;cameraLast=pt;if(dx||dy){if(cameraDrag==WM_LBUTTONDOWN){modelCamera.yaw+=dx*.5;modelCamera.pitch+=dy*.5;}else if(cameraDrag==WM_RBUTTONDOWN){modelCamera.panX+=dx;modelCamera.panY+=dy;}else modelCamera.roll+=dx*.5;camera_limit();if(PreviewClock::now()-lastRenderStart>=std::chrono::milliseconds(33))preview(selected);else SetTimer(h,6,34,nullptr);}return 0;}break;
 case WM_LBUTTONUP:case WM_RBUTTONUP:case WM_MBUTTONUP:if(cameraDrag){cameraDrag=0;ReleaseCapture();return 0;}break;
 case WM_LBUTTONDBLCLK:if(camera_hit(h,short(LOWORD(l)),short(HIWORD(l)))){toggle_fullscreen(h);return 0;}break;
 case WM_MBUTTONDBLCLK:if(camera_hit(h,short(LOWORD(l)),short(HIWORD(l)))){modelCamera={};preview(selected);return 0;}break;
 case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:case WM_LBUTTONDOWN:{
 if(camera_hit(h,short(LOWORD(l)),short(HIWORD(l)))){SetFocus(h);cameraFocus=true;cameraDrag=m;cameraLast={short(LOWORD(l)),short(HIWORD(l))};SetCapture(h);return 0;}
 if(m!=WM_LBUTTONDOWN)break;
 if(virtual_palette_index(selected)<0||bgra.empty())break;
 RECT r{};GetClientRect(h,&r);int size=std::min(int(r.right)-ui_px(572),int(r.bottom)-ui_px(178));
 // Swatches use the same square, nearest-neighbour rendering bounds as WM_PAINT.
 int x=int(short(LOWORD(l)))-ui_px(564),y=int(short(HIWORD(l)))-ui_px(132);
 if(size>0&&x>=0&&y>=0&&x<size&&y<size)palette_colour_info(unsigned(y*16/size*16+x*16/size));
 return 0;
 }
 case WM_PAINT:{PAINTSTRUCT p;auto target=BeginPaint(h,&p);RECT r;GetClientRect(h,&r);int pw=std::max(1,int(r.right)),ph=std::max(1,int(r.bottom));auto dc=CreateCompatibleDC(target);auto bitmap=CreateCompatibleBitmap(target,pw,ph);if(!dc||!bitmap){if(dc)DeleteDC(dc);if(bitmap)DeleteObject(bitmap);EndPaint(h,&p);return 0;}auto old=SelectObject(dc,bitmap);if(previewFullscreen){auto brush=CreateSolidBrush(RGB(24,24,24));FillRect(dc,&r,brush);DeleteObject(brush);}else FillRect(dc,&r,GetSysColorBrush(COLOR_WINDOW));
 int previewTop=camera_active()?preview_y(h):ui_px(132);int reserve=ui_px(camera_active()?(motion_controls_visible()?332:282):178);int left=previewFullscreen?preview_x(h):ui_px(564);int availW=previewFullscreen?preview_width(h):int(r.right)-ui_px(572);int availH=previewFullscreen?preview_height(h):int(r.bottom)-reserve;
 if(!bgra.empty()&&availW>0&&availH>0){double scale=std::min(double(availW)/image.width,double(availH)/image.height);BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=image.width;bi.bmiHeader.biHeight=-static_cast<LONG>(image.height);bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;SetStretchBltMode(dc,COLORONCOLOR);int dw=std::max(1,int(image.width*scale)),dh=std::max(1,int(image.height*scale));int mode=(virtual_palette_index(selected)>=0)?0:int(SendMessageA(filter,CB_GETCURSEL,0,0));
 if(camera_active()){dw=int(actualPlan.output.w);dh=int(actualPlan.output.h);left=render_left(actualPlan.output);previewTop=render_top(actualPlan.output);}
 if(mode>0&&(dw!=int(image.width)||dh!=int(image.height))){auto pixels=scaled_preview(dw,dh,mode);bi.bmiHeader.biWidth=dw;bi.bmiHeader.biHeight=-dh;StretchDIBits(dc,left,previewTop,dw,dh,0,0,dw,dh,pixels.data(),&bi,DIB_RGB_COLORS,SRCCOPY);}
 else StretchDIBits(dc,left,previewTop,dw,dh,0,0,image.width,image.height,bgra.data(),&bi,DIB_RGB_COLORS,SRCCOPY);
 if(virtual_palette_index(selected)>=0){auto i=SendMessageA(paletteIndex,CB_GETCURSEL,0,0);if(i>=0&&i<256&&dw>=48&&dh>=48){
 RECT mark{left+LONG(i%16)*dw/16,previewTop+LONG(i/16)*dh/16,left+LONG(i%16+1)*dw/16,previewTop+LONG(i/16+1)*dh/16};
 FrameRect(dc,&mark,reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));InflateRect(&mark,-1,-1);
 FrameRect(dc,&mark,reinterpret_cast<HBRUSH>(GetStockObject(WHITE_BRUSH)));
 }}}
 BitBlt(target,p.rcPaint.left,p.rcPaint.top,p.rcPaint.right-p.rcPaint.left,p.rcPaint.bottom-p.rcPaint.top,dc,p.rcPaint.left,p.rcPaint.top,SRCCOPY);SelectObject(dc,old);DeleteObject(bitmap);DeleteDC(dc);EndPaint(h,&p);return 0;}
 case WM_DESTROY:clear_ring_preview();asfPlayer.close();KillTimer(h,8);KillTimer(h,7);KillTimer(h,1);KillTimer(h,2);KillTimer(h,5);KillTimer(h,6);reset_gpu();if(uiFont)DeleteObject(uiFont);
 PostQuitMessage(0);return 0;
 }}catch(const std::exception& e){error(e);return 0;}return DefWindowProcA(h,m,w,l);
}
static HMENU external_window_menu(){
 auto menu=CreateMenu();auto external=CreatePopupMenu();
 if(!menu||!external){if(menu)DestroyMenu(menu);if(external)DestroyMenu(external);return nullptr;}
 bool ok=AppendMenuA(external,MF_STRING,EXT_IMPORT,"&Import external files...")&&AppendMenuA(external,MF_STRING,EXT_SHOW,"Show External Assets")&&
  AppendMenuA(external,MF_STRING,EXT_RELOAD,"Reload external files")&&AppendMenuA(external,MF_STRING,EXT_REMOVE,"Remove selected asset")&&
  AppendMenuA(external,MF_STRING,EXT_CLEAR,"Clear external assets")&&AppendMenuA(external,MF_SEPARATOR,0,nullptr)&&
  AppendMenuA(external,MF_STRING,EXT_OPTIONS,"External asset options...");
 if(!ok||!AppendMenuA(menu,MF_POPUP,reinterpret_cast<UINT_PTR>(external),"&External Assets")){DestroyMenu(external);DestroyMenu(menu);return nullptr;}
 AppendMenuA(menu,MF_STRING,53,"&Animation Diagnostics (F8)");
 return menu;
}
// Run with --external-gui-smoke on a real Windows runner. Use real HWNDs,
// button notifications, command dispatch, category hit tests and WM_DROPFILES.
// Only the interactive file chooser, context selection and confirmation
// receive deterministic test answers. No commercial asset is required.
static int external_gui_smoke(HWND h){
 auto fail=[](const char* message){throw std::runtime_error(message);};
 auto check=[&](bool ok,const char* message){if(!ok)fail(message);if(!externalSmokeError.empty())throw std::runtime_error(externalSmokeError);};
 struct TempDir{std::filesystem::path path;~TempDir(){std::error_code ec;std::filesystem::remove_all(path,ec);}};
 try{
  auto base=std::filesystem::temp_directory_path()/("mayhem-gui-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
  TempDir dir{base};std::filesystem::create_directory(base);
  auto write=[&](const std::filesystem::path& path,unsigned color){
   // Valid one-pixel direct-colour TIM.
   Bytes b{16,0,0,0,2,0,0,0,14,0,0,0,0,0,0,0,1,0,1,0,uint8_t(color),uint8_t(color>>8)};
   std::ofstream out(path,std::ios::binary);out.write(reinterpret_cast<const char*>(b.data()),std::streamsize(b.size()));if(!out)fail("Cannot write smoke fixture");
  };
  auto a=base/"Import.TIM",b=base/"Context.tim",c=base/"Drop.tim",d=base/"Menu.tim",e=base/"Options.tim";
  write(a,31);write(b,992);write(c,31744);write(d,31);write(e,31);
  UpdateWindow(h);
  auto bar=GetMenu(h);auto popup=bar?GetSubMenu(bar,0):nullptr;
  check(popup&&GetMenuItemID(popup,0)==EXT_IMPORT,"Direct native Import menu missing");
  for(auto id:{EXT_IMPORT,EXT_RELOAD,EXT_REMOVE,EXT_CLEAR,EXT_CATEGORY,EXT_OPTIONS}){
   auto control=GetDlgItem(h,id);check(control&&IsWindowVisible(control),"Visible external toolbar control missing");
  }
  check(IsWindowEnabled(externalImportButton)&&!IsWindowEnabled(externalReloadButton)&&!disc,"Incorrect no-disc startup state");
  RECT buttonRect{},treeRect{},fileRect{};
  GetWindowRect(externalClearButton,&buttonRect);GetWindowRect(tree,&treeRect);GetWindowRect(files,&fileRect);
  check(buttonRect.bottom<=treeRect.top&&buttonRect.bottom<=fileRect.top,"Toolbar overlaps list/tree");
  // Real button click; the file-picker return itself is supplied by this test.
  SendMessageA(externalCategoryCombo,CB_SETCURSEL,1,0);externalSmokePaths={a};
  SendMessageA(externalImportButton,BM_CLICK,0,0);
  check(externalAssets.files.count("import.tim")==1&&externalAssets.files.at("import.tim").category==1,"Import button failed");
  check(IsWindowEnabled(externalReloadButton)&&IsWindowEnabled(externalRemoveButton)&&selected_external_key()=="import.tim","Selection/toolbar state after import");
  check(image.width==1&&image.height==1,"Imported TIM did not preview");
  // Direct menu command, without a nested popup.
  SendMessageA(externalCategoryCombo,CB_SETCURSEL,0,0);externalSmokePaths={d};
  SendMessageA(h,WM_COMMAND,MAKEWPARAM(EXT_IMPORT,0),0);
  check(externalAssets.files.at("menu.tim").category==0,"Menu command failed");
  // Actual modal options dialog: select Import and press OK via WM_COMMAND.
  externalSmokePaths={e};externalSmokeOptionChoice=0;SendMessageA(externalOptionsButton,BM_CLICK,0,0);
  check(externalAssets.files.count("options.tim")==1,"Options dialog command failed");
  // Category right-click path: use real tree selection and screen-coordinate hit testing.
  RECT cat{};check(TreeView_GetItemRect(tree,externalCategoryItems[2],&cat,TRUE)!=FALSE,"Arena category not visible");
  POINT pt{cat.left+2,(cat.top+cat.bottom)/2};ClientToScreen(tree,&pt);
  externalSmokePaths={b};externalSmokeContextCommand=EXT_IMPORT;
  SendMessageA(h,WM_CONTEXTMENU,reinterpret_cast<WPARAM>(tree),MAKELPARAM(pt.x,pt.y));
  externalSmokeContextCommand=0;
  check(externalAssets.files.count("context.tim")==1&&externalAssets.files.at("context.tim").category==2,"Category context import failed");
  // Shell DROPFILES packet to tree child, no category prompt; target category must win.
  check(TreeView_GetItemRect(tree,externalCategoryItems[4],&cat,TRUE)!=FALSE,"Props category not visible");
  auto path=c.wstring();size_t len=(path.size()+2)*sizeof(wchar_t);
  auto mem=GlobalAlloc(GHND,sizeof(DROPFILES)+len);check(mem!=nullptr,"DROPFILES allocation failed");
  auto* packet=static_cast<DROPFILES*>(GlobalLock(mem));if(!packet){GlobalFree(mem);fail("DROPFILES lock failed");}
  packet->pFiles=sizeof(DROPFILES);packet->pt={cat.left+2,(cat.top+cat.bottom)/2};packet->fNC=FALSE;packet->fWide=TRUE;
  std::copy(path.begin(),path.end(),reinterpret_cast<wchar_t*>(reinterpret_cast<unsigned char*>(packet)+sizeof(DROPFILES)));GlobalUnlock(mem);
  SendMessageA(tree,WM_DROPFILES,reinterpret_cast<WPARAM>(mem),0);
  check(externalAssets.files.count("drop.tim")==1&&externalAssets.files.at("drop.tim").category==4,"Child-window drop/category routing failed");
  write(c,31);SendMessageA(externalReloadButton,BM_CLICK,0,0);
  check(externalAssets.files.at("drop.tim").current.original!=externalAssets.files.at("drop.tim").original.original,"Reload button failed");
  check(selected_external_key()=="drop.tim","Reload lost selected asset");
  SendMessageA(externalRemoveButton,BM_CLICK,0,0);
  check(!externalAssets.files.count("drop.tim")&&std::filesystem::exists(c),"Remove did not preserve source / clear snapshot");
  SendMessageA(externalClearButton,BM_CLICK,0,0);
  check(externalAssets.files.empty()&&std::filesystem::exists(a)&&std::filesystem::exists(b)&&std::filesystem::exists(d)&&std::filesystem::exists(e)&&!IsWindowEnabled(externalReloadButton),"Clear failed or source removed");
  for(auto item:externalCategoryItems)check(item!=nullptr,"Category not rebuilt after clear");
  // Exercise the diagnostic window and refresh command with no disc mounted.
  SendMessageA(h,WM_COMMAND,MAKEWPARAM(53,0),0);
  auto animationPanel=animationDiagnosticsWindow;
  check(animationPanel&&IsWindowVisible(animationPanel)&&IsWindowEnabled(h),"Animation diagnostics is not modeless");
  char diagnosticText[256]{};
  SendMessageA(animationPanel,WM_COMMAND,MAKEWPARAM(2,BN_CLICKED),0);
  GetWindowTextA(GetDlgItem(animationPanel,1),diagnosticText,256);
  check(std::string(diagnosticText).find("Select an animated model")!=std::string::npos,"Diagnostics no-disc message missing");
  check(GetDlgItem(animationPanel,3)!=nullptr,"PMC match button missing");
  SendMessageA(animationPanel,WM_COMMAND,MAKEWPARAM(3,BN_CLICKED),0);
  GetWindowTextA(GetDlgItem(animationPanel,1),diagnosticText,256);
  check(std::string(diagnosticText).find("Select an animated model")!=std::string::npos,"PMC match no-disc guard missing");
  SendMessageA(animationPanel,WM_CLOSE,0,0);check(!animationDiagnosticsWindow,"Diagnostics window did not close");
  // Test modeless lighting editor with synthetic fixture IDs, no commercial assets.
  arenaRig.fixtures={{"floor_1",0,6,{0,40,500},{0,1,0},96},{"floor_2",12,18,{100,40,500},{0,1,0},96}};
  openLightingEditor(h);auto editor=arenaEditorWindow;
  check(editor&&IsWindowVisible(editor)&&IsWindowEnabled(h),"Arena lighting editor is not modeless");
  SendDlgItemMessageA(editor,100,CB_SETCURSEL,1,0);SendMessageA(editor,WM_COMMAND,MAKEWPARAM(100,CBN_SELCHANGE),0);
  SetDlgItemInt(editor,204,10000,FALSE);
  check(mayhem::fixtureSettings(arenaLighting,arenaRig.fixtures[0]).intensity==10000&&mayhem::fixtureSettings(arenaLighting,arenaRig.fixtures[1]).intensity==70,"Independent fixture percentage edit failed");
  SendDlgItemMessageA(editor,103,CB_SETCURSEL,0,0);SendMessageA(editor,WM_COMMAND,MAKEWPARAM(103,CBN_SELCHANGE),0);
  SetDlgItemInt(editor,201,UINT(-90),TRUE);
  check(mayhem::fixtureSettings(arenaLighting,arenaRig.fixtures[0]).mode==0&&mayhem::fixtureSettings(arenaLighting,arenaRig.fixtures[0]).pitch==-90,"Static rotation editing failed");
  SendDlgItemMessageA(editor,500,TBM_SETPOS,TRUE,10000);SendMessageA(editor,WM_HSCROLL,TB_THUMBTRACK,reinterpret_cast<LPARAM>(GetDlgItem(editor,500)));
  check(arenaLighting.ambient==10000,"Environment slider failed");
  SendMessageA(editor,WM_COMMAND,MAKEWPARAM(125,BN_CLICKED),0);check(!arenaLighting.defaultScene&&!arenaLighting.emissive&&arenaLighting.ambient==0,"Fixture-only mode failed");
  SendDlgItemMessageA(editor,115,BM_SETCHECK,BST_CHECKED,0);SendMessageA(editor,WM_COMMAND,MAKEWPARAM(115,BN_CLICKED),0);
  check(arenaLighting.blackout&&IsWindowEnabled(h)&&IsWindowVisible(editor),"Blackout disabled UI");
  DestroyWindow(editor);arenaRig={};arenaLighting={};
  // Modeless ring editor: synthetic 12-pad layout; no game data in CI.
  clear_preview();ringAssembly.emplace();auto& synthetic=*ringAssembly;
  for(size_t i=0;i<mayhem::ringParts;++i){
   size_t c=i/3,l=i%3;int x=(c==0||c==3)?200:-200,z=c<2?200:-200,y=160-int(l)*40;
   unsigned start=unsigned(synthetic.model.vertices.size());
   synthetic.model.vertices.insert(synthetic.model.vertices.end(),{{int16_t(x-5),int16_t(y-5),int16_t(z)},{int16_t(x+5),int16_t(y-5),int16_t(z)},{int16_t(x+5),int16_t(y+5),int16_t(z)},{int16_t(x-5),int16_t(y+5),int16_t(z)}});
   synthetic.model.groups.push_back({start,4});mayhem::ObjFace f;f.count=4;f.textured=false;f.group=unsigned(i);f.index={start,start+1,start+2,start+3};
   synthetic.padFaces[i].push_back(synthetic.model.faces.size());synthetic.model.faces.push_back(f);synthetic.anchors[i]={double(x),double(y),double(z)};
  }
  openRingEditor(h);auto ringPanel=ringEditorWindow;
  check(ringPanel&&IsWindowVisible(ringPanel)&&IsWindowEnabled(h),"Ring colour editor is not modeless");
  SendDlgItemMessageA(ringPanel,100,CB_SETCURSEL,4,0);SendMessageA(ringPanel,WM_COMMAND,MAKEWPARAM(100,CBN_SELCHANGE),0);
  check(ringPreviewModel&&ringSettings==mayhem::ringPresets()[4].settings,"Ring preset selection failed");
  for(size_t i=0;i<mayhem::ringParts;++i){
   auto before=ringSettings;ringSmokeColour=mayhem::RingRgb{uint8_t(i+1),123,231};
   check(GetDlgItem(ringPanel,200+int(i))&&GetDlgItem(ringPanel,300+int(i)),"Ring individual swatch missing");
   SendMessageA(GetDlgItem(ringPanel,200+int(i)),BM_CLICK,0,0);before.ropes[i]=*ringSmokeColour;check(ringSettings==before,"Ring rope control changed wrong part");
   SendMessageA(GetDlgItem(ringPanel,300+int(i)),BM_CLICK,0,0);before.pads[i]=*ringSmokeColour;check(ringSettings==before,"Ring pad control changed wrong part");
  }
  ringSmokeColour.reset();SendMessageA(GetDlgItem(ringPanel,113),BM_CLICK,0,0);
  check(!ringPreviewModel&&!ringSettings.enabled,"Original ring reset failed");
  // Use the same synthetic ring for size control and rendered-model regression.
  ResourceNode ringFixture;ringFixture.name="ring.p3o";selected=&ringFixture;
  bindModel=synthetic.model;modelTextureImages=synthetic.textures;motionBaseTextureCount=modelTextureImages.size();
  SendMessageA(modelBackend,CB_SETCURSEL,softwareBackend,0);
  openRingSizeEditor(h);auto sizePanel=ringSizeWindow;
  check(sizePanel&&IsWindowVisible(sizePanel)&&IsWindowEnabled(h),"Ring size editor is not modeless");
  auto slide=[&](int id,int value){SendDlgItemMessageA(sizePanel,id,TBM_SETPOS,TRUE,value);SendMessageA(sizePanel,WM_HSCROLL,TB_THUMBTRACK,reinterpret_cast<LPARAM>(GetDlgItem(sizePanel,id)));};
  slide(100,200);slide(101,50);
  check(ringSize==mayhem::RingSize{200,50}&&displayModel&&displayModel->vertices==mayhem::scaleRingPreview(*bindModel,ringSize).vertices,"Ring size sliders did not resize the live model");
  SendDlgItemMessageA(ringPanel,100,CB_SETCURSEL,4,0);SendMessageA(ringPanel,WM_COMMAND,MAKEWPARAM(100,CBN_SELCHANGE),0);
  check(ringPreviewModel&&displayModel&&displayModel->vertices==mayhem::scaleRingPreview(*ringPreviewModel,ringSize).vertices,"Ring size lost on colour preset");
  slide(100,0);slide(101,400);
  check(ringSize==mayhem::RingSize{0,400}&&displayModel&&displayModel->vertices==mayhem::scaleRingPreview(*ringPreviewModel,ringSize).vertices,"Ring size endpoint failed");
  SendMessageA(GetDlgItem(sizePanel,120),BM_CLICK,0,0);
  check(ringSize==mayhem::RingSize{}&&displayModel&&displayModel->vertices==ringPreviewModel->vertices,"Ring size reset failed");
  slide(100,150);SendMessageA(sizePanel,WM_CLOSE,0,0);
  check(!ringSizeWindow&&ringSize.width==150,"Closing scaler did not retain live preview");
  SendMessageA(ringPanel,WM_CLOSE,0,0);check(!ringEditorWindow,"Ring editor close failed");clear_preview();
  check(ringSize==mayhem::RingSize{},"Ring scale leaked to another selection");
  // Synthetic archive: real preview selection and direct batch export, no game data.
  clear_preview();root=std::make_unique<ResourceNode>();root->name="ZZMUSIC.BIG";root->method="BIGF";
  const Bytes fixture{'S','C','H','l',12,0,0,0,0,0,0,0};
  for(unsigned i=0;i<26;++i){
   ResourceNode track;track.name="test_"+std::to_string(i)+".asf";track.method="EA SCHl ASF audio";track.original=fixture;
   root->children.push_back(std::move(track));
  }
  musicIndexLayout=false;musicAnalysisRevision=mayhem::MusicAnalysisRevision::Unknown;preview(root.get());
  check(IsWindowVisible(asfExportButton)&&!IsWindowVisible(asfPlayButton),"Archive audio export controls missing");
  // A tree-search filter must not silently limit a full archive export.
  musicQuery="not present";auto audioDir=base/"flat audio";export_audio(1,&audioDir);
  unsigned fileCount=0;
  for(const auto& entry:std::filesystem::directory_iterator(audioDir)){
   check(entry.is_regular_file()&&entry.path().extension()==".asf","Unexpected nested or renamed audio export");
   std::ifstream in(entry.path(),std::ios::binary);
   Bytes read{std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
   check(read==fixture,"Original ASF bytes changed");++fileCount;
  }
  check(fileCount==26,"Archive audio export did not include all 26 entries");
  preview(&root->children.front());
  check(IsWindowVisible(asfPlayButton)&&IsWindowVisible(asfExportButton),"ASF track controls missing");
  auto single=base/"test_0.asf";export_audio(1,&single);check(std::filesystem::is_regular_file(single),"Single ASF export missing");
  clear_preview();musicQuery.clear();check(!IsWindowVisible(asfExportButton),"Audio export control did not hide");
  OutputDebugStringA("External GUI smoke passed: menu, toolbar, context, drop, reload, remove, clear, lighting editor controls, single and 26-track flat ASF export.\n");
  DestroyWindow(h);return 0;
 }catch(const std::exception& e){
  OutputDebugStringA(e.what());std::fprintf(stderr,"External GUI smoke failed: %s\n",e.what());DestroyWindow(h);return 1;
 }
}

int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR args,int show){
 externalSmoke=std::string_view(args?args:"")=="--external-gui-smoke";
 SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);uiDpi=GetDpiForSystem();if(!uiDpi)uiDpi=96;
 INITCOMMONCONTROLSEX c{sizeof(c),ICC_TREEVIEW_CLASSES|ICC_BAR_CLASSES};InitCommonControlsEx(&c);
 WNDCLASSA child{};child.style=CS_OWNDC;child.lpfnWndProc=gpu_child_proc;child.hInstance=instance;child.lpszClassName="MayhemGpuPreview";child.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClassA(&child);
 WNDCLASSA osd{};osd.lpfnWndProc=diagnostic_proc;osd.hInstance=instance;osd.lpszClassName="MayhemDiagnostics";RegisterClassA(&osd);
 WNDCLASSA wc{};wc.style=CS_DBLCLKS;wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName="MayhemAssets";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);if(!RegisterClassA(&wc))return 1;
 RECT work{};SystemParametersInfoA(SPI_GETWORKAREA,0,&work,0);int initialW=std::min(ui_px(1100),int(work.right-work.left)),initialH=std::min(ui_px(720),int(work.bottom-work.top));
 auto menu=external_window_menu();
 auto h=CreateWindowA(wc.lpszClassName,"WCW Mayhem - Asset Browser (preview)",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,CW_USEDEFAULT,CW_USEDEFAULT,std::max(400,initialW),std::max(300,initialH),nullptr,menu,instance,nullptr);if(!h){if(menu)DestroyMenu(menu);return 1;}ShowWindow(h,externalSmoke?SW_SHOW:show);if(!externalSmoke)show_external();if(externalSmoke){SetActiveWindow(h);return external_gui_smoke(h);}MSG msg;while(GetMessageA(&msg,nullptr,0,0)>0){if(ringSizeWindow&&(msg.hwnd==ringSizeWindow||IsChild(ringSizeWindow,msg.hwnd))){if(IsDialogMessageA(ringSizeWindow,&msg))continue;TranslateMessage(&msg);DispatchMessageA(&msg);continue;}if(ringEditorWindow&&(msg.hwnd==ringEditorWindow||IsChild(ringEditorWindow,msg.hwnd))){if(IsDialogMessageA(ringEditorWindow,&msg))continue;TranslateMessage(&msg);DispatchMessageA(&msg);continue;}if(arenaEditorWindow&&(msg.hwnd==arenaEditorWindow||IsChild(arenaEditorWindow,msg.hwnd))){if(IsDialogMessageA(arenaEditorWindow,&msg))continue;TranslateMessage(&msg);DispatchMessageA(&msg);continue;}if(msg.message==WM_KEYDOWN&&camera_active()&&(msg.wParam==VK_F8||msg.wParam==VK_F12||msg.wParam==VK_F9||msg.wParam==VK_F10||msg.wParam==VK_F11||(previewFullscreen&&msg.wParam==VK_ESCAPE))){SendMessageA(h,msg.message,msg.wParam,msg.lParam);continue;}TranslateMessage(&msg);DispatchMessageA(&msg);}return 0;
}



