#pragma once
// Modeless owned Win32 tool window. The selected arena remains interactive.
namespace {
struct LightField {const char* label;int mayhem::FixtureSettings::*member;int lo,hi;};
constexpr LightField lightFields[]={
 {"Yaw (degrees)",&mayhem::FixtureSettings::yaw,0,360},
 {"Pitch (degrees)",&mayhem::FixtureSettings::pitch,-180,180},
 {"Roll (degrees)",&mayhem::FixtureSettings::roll,0,360},
 {"Rotation speed (%)",&mayhem::FixtureSettings::speed,0,10000},
 {"Intensity (%)",&mayhem::FixtureSettings::intensity,0,10000},
 {"Haze (%)",&mayhem::FixtureSettings::haze,0,10000},
 {"RGB speed (%)",&mayhem::FixtureSettings::rgbSpeed,0,10000},
 {"Beam angle (degrees)",&mayhem::FixtureSettings::beamWidth,1,160},
 {"Beam length (model units)",&mayhem::FixtureSettings::beamLength,1,12000},
 {"Red (0-255)",&mayhem::FixtureSettings::r,0,255},
 {"Green (0-255)",&mayhem::FixtureSettings::g,0,255},
 {"Blue (0-255)",&mayhem::FixtureSettings::b,0,255}};
struct EnvField{const char* label;int mayhem::ArenaLightSettings::*member;int hi;};
constexpr EnvField envFields[]={
 {"Ambient intensity (%)",&mayhem::ArenaLightSettings::ambient,10000},
 {"Ambient red",&mayhem::ArenaLightSettings::ambientR,255},
 {"Ambient green",&mayhem::ArenaLightSettings::ambientG,255},
 {"Ambient blue",&mayhem::ArenaLightSettings::ambientB,255},
 {"TitanTron emission (%)",&mayhem::ArenaLightSettings::emission,10000},
 {"Exposure (%)",&mayhem::ArenaLightSettings::exposure,10000},
 {"Bloom (%) (LDR halo)",&mayhem::ArenaLightSettings::bloom,10000}};
static bool lightEditorUpdating=false,lightEditorDirty=false;
static std::optional<mayhem::FixtureSettings> copiedLight;
static int lightEditorIndex(HWND h){return int(SendDlgItemMessageA(h,100,CB_GETCURSEL,0,0))-1;}
static mayhem::FixtureSettings editorFixture(HWND h){
 int i=lightEditorIndex(h);if(i<0)i=0;
 return arenaRig.fixtures.empty()?mayhem::FixtureSettings{}:mayhem::fixtureSettings(arenaLighting,arenaRig.fixtures.at(size_t(i)));
}
template<class Change> static void editFixtures(HWND h,Change change){
 int index=lightEditorIndex(h);for(size_t i=0;i<arenaRig.fixtures.size();++i){if(index>=0&&size_t(index)!=i)continue;auto& f=arenaRig.fixtures[i];auto p=mayhem::fixtureSettings(arenaLighting,f);change(p);arenaLighting.fixtures[f.id]=p;}
}
static void editorUpdate(HWND h){
 lightEditorUpdating=true;
 auto p=editorFixture(h);
 auto check=[&](int id,bool v){SendDlgItemMessageA(h,id,BM_SETCHECK,v?BST_CHECKED:BST_UNCHECKED,0);};
 auto val=[&](int id,int pos,int v){SetDlgItemInt(h,id,UINT(v),TRUE);SendDlgItemMessageA(h,pos,TBM_SETPOS,TRUE,v);};
 check(101,p.enabled);check(102,p.beams);
 SendDlgItemMessageA(h,103,CB_SETCURSEL,p.mode,0);SendDlgItemMessageA(h,104,CB_SETCURSEL,p.colour,0);
 for(size_t i=0;i<std::size(lightFields);++i)val(200+int(i),300+int(i),p.*lightFields[i].member);
 for(size_t i=0;i<std::size(envFields);++i)val(400+int(i),500+int(i),arenaLighting.*envFields[i].member);
 check(110,arenaLighting.enabled);check(111,arenaLighting.animate);check(112,arenaLighting.beams);
 check(113,arenaLighting.defaultScene);check(114,arenaLighting.emissive);check(115,arenaLighting.blackout);
 SetDlgItemTextA(h,116,lightEditorIndex(h)<0?"All: changes apply to every fixture; displayed values are from fixture 1.":"Editing the selected fixture only.");
 lightEditorUpdating=false;
}
static void lightEditorChanged(HWND h){if(!lightEditorDirty){lightEditorDirty=true;SetTimer(h,1,34,nullptr);}}
static void lightingPresetDialog(HWND h,bool save){
 wchar_t path[MAX_PATH]=L"";
 OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=h;f.lpstrFilter=L"Arena lighting presets (*.lighting)\0*.lighting\0All files\0*.*\0";f.lpstrFile=path;f.nMaxFile=MAX_PATH;f.lpstrDefExt=L"lighting";f.Flags=OFN_PATHMUSTEXIST|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(!(save?GetSaveFileNameW(&f):GetOpenFileNameW(&f)))return;
 if(!selected)return;
 auto hash=mayhem::lightHash(selected->original);
 if(save&&_wcsicmp(std::filesystem::path(path).extension().c_str(),L".lighting")!=0)throw std::runtime_error("Save presets using the .lighting extension");
 if(save&&externalAssets.protects(std::filesystem::path(path)))throw std::runtime_error("Refusing to overwrite imported source");
 if(save){std::ofstream out{std::filesystem::path(path)};mayhem::writeLightingPreset(out,arenaLighting,arenaRig,hash);}
 else {std::ifstream in{std::filesystem::path(path)};auto p=mayhem::readLightingPreset(in,arenaRig,hash);arenaLighting=std::move(p);arenaClock=0;arenaLast=0;editorUpdate(h);lightEditorChanged(h);}
}
static LRESULT CALLBACK light_editor_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 try{
 switch(m){
 case WM_CREATE:{
  lightEditorUpdating=true;
  auto add=[&](const char* cls,const char* t,DWORD style,int id,int x,int y,int width,int height){return uiCreate(cls,t,WS_CHILD|WS_VISIBLE|style,x,y,width,height,h,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleA(nullptr),nullptr);};
  auto label=[&](const char* t,int x,int y,int width){add("STATIC",t,0,0,x,y,width,22);};
  auto check=[&](const char* t,int id,int x,int y,int width){add("BUTTON",t,BS_AUTOCHECKBOX|WS_TABSTOP,id,x,y,width,23);};
  auto button=[&](const char* t,int id,int x,int y,int width){add("BUTTON",t,BS_PUSHBUTTON|WS_TABSTOP,id,x,y,width,27);};
  auto combo=[&](int id,int x,int y,int width){return add("COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,id,x,y,width,240);};
  auto opt=[&](HWND c,const char* s){SendMessageA(c,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(s));};
  auto field=[&](const char* name,int id,int tid,int x,int y,int lo,int hi){
   label(name,x,y+3,155);add("EDIT","",WS_BORDER|ES_AUTOHSCROLL|WS_TABSTOP,id,x+156,y,66,23);
   auto t=add(TRACKBAR_CLASSA,"",TBS_NOTICKS|WS_TABSTOP,tid,x+225,y,158,25);
   SendMessageA(t,TBM_SETRANGEMIN,FALSE,lo);SendMessageA(t,TBM_SETRANGEMAX,TRUE,hi);SendMessageA(t,TBM_SETPAGESIZE,0,std::max(1,(hi-lo)/20));
  };
  label("Fixture",12,10,60);auto c=combo(100,75,8,315);opt(c,"All fixtures");
  for(auto& f:arenaRig.fixtures)opt(c,f.id.c_str());SendMessageA(c,CB_SETCURSEL,0,0);
  add("STATIC","",0,116,12,38,380,32);
  check("Fixture enabled",101,12,70,150);check("Visible beam",102,180,70,150);
  label("Rotation mode",12,99,120);c=combo(103,145,96,245);for(auto n:{"Static","Independent sweep","Synchronized sweep"})opt(c,n);
  label("Colour mode",12,127,120);c=combo(104,145,124,245);for(auto n:{"Animated RGB","White","Blue / gold","Red / purple","Custom RGB"})opt(c,n);
  for(size_t i=0;i<std::size(lightFields);++i)field(lightFields[i].label,200+int(i),300+int(i),12,157+int(i)*29,lightFields[i].lo,lightFields[i].hi);
  button("Copy",120,12,509,75);button("Paste",121,93,509,75);button("Reset selected",122,174,509,105);button("Reset all",123,285,509,105);
  label("Environment lighting",410,10,380);
  check("Enable fixture lighting",110,410,38,190);check("Play animation",111,602,38,175);
  check("Enable beams",112,410,65,190);check("Default scene lighting",113,602,65,185);
  check("TitanTron emission",114,410,92,190);check("Total blackout",115,602,92,185);
  button("Standard lighting",124,410,124,179);button("Fixture-only lighting",125,597,124,190);
  for(size_t i=0;i<std::size(envFields);++i)field(envFields[i].label,400+int(i),500+int(i),410,157+int(i)*29,0,envFields[i].hi);
  add("STATIC","Static aim uses world yaw/pitch; animated sweeps centre on that aim. Roll rotates the head around its beam axis. A blackout overrides all sources. LDR bloom is optional; no shadow maps or real reflections.",0,0,410,371,380,94);
  button("Load preset...",126,410,472,120);button("Save preset...",127,538,472,120);button("Close",128,666,472,120);
  editorUpdate(h);return 0;
 }
 case WM_HSCROLL:{
  if(lightEditorUpdating||!l)return 0;
  int id=GetDlgCtrlID(reinterpret_cast<HWND>(l));int value=int(SendMessageA(reinterpret_cast<HWND>(l),TBM_GETPOS,0,0));
  if(id>=300&&id<300+int(std::size(lightFields))){auto field=lightFields[id-300];editFixtures(h,[&](auto& p){p.*field.member=value;});lightEditorUpdating=true;SetDlgItemInt(h,id-100,UINT(value),TRUE);lightEditorUpdating=false;lightEditorChanged(h);}
  else if(id>=500&&id<500+int(std::size(envFields))){arenaLighting.*envFields[id-500].member=value;lightEditorUpdating=true;SetDlgItemInt(h,id-100,UINT(value),TRUE);lightEditorUpdating=false;lightEditorChanged(h);}
  return 0;
 }
 case WM_COMMAND:{
  if(lightEditorUpdating)return 0;int id=LOWORD(w),code=HIWORD(w);
  if(id==100&&code==CBN_SELCHANGE){editorUpdate(h);return 0;}
  if(code==EN_CHANGE||code==EN_KILLFOCUS){
   BOOL ok=FALSE;int value=int(GetDlgItemInt(h,id,&ok,TRUE));int lo=0,hi=0,tid=0;
   if(id>=200&&id<200+int(std::size(lightFields))){auto f=lightFields[id-200];lo=f.lo;hi=f.hi;tid=id+100;if(ok&&value>=lo&&value<=hi)editFixtures(h,[&](auto& p){p.*f.member=value;});}
   else if(id>=400&&id<400+int(std::size(envFields))){auto f=envFields[id-400];hi=f.hi;tid=id+100;if(ok&&value>=lo&&value<=hi)arenaLighting.*f.member=value;}
   if(tid){if(ok&&value>=lo&&value<=hi){SendDlgItemMessageA(h,tid,TBM_SETPOS,TRUE,value);lightEditorChanged(h);}else if(code==EN_KILLFOCUS)editorUpdate(h);}return 0;
  }
  if((id==103||id==104)&&code==CBN_SELCHANGE){int v=int(SendDlgItemMessageA(h,id,CB_GETCURSEL,0,0));editFixtures(h,[&](auto& p){if(id==103)p.mode=v;else p.colour=v;});lightEditorChanged(h);return 0;}
  if(code!=BN_CLICKED)return 0;
  auto checked=[&]{return SendDlgItemMessageA(h,id,BM_GETCHECK,0,0)==BST_CHECKED;};
  switch(id){
   case 101:editFixtures(h,[&](auto& p){p.enabled=checked();});break;
   case 102:editFixtures(h,[&](auto& p){p.beams=checked();});break;
   case 110:arenaLighting.enabled=checked();break;
   case 111:arenaLighting.animate=checked();arenaLast=0;break;
   case 112:arenaLighting.beams=checked();break;
   case 113:arenaLighting.defaultScene=checked();break;
   case 114:arenaLighting.emissive=checked();break;
   case 115:arenaLighting.blackout=checked();break;
   case 120:copiedLight=editorFixture(h);return 0;
   case 121:if(copiedLight)editFixtures(h,[&](auto& p){p=*copiedLight;});break;
   case 122:{int i=lightEditorIndex(h);if(i<0)arenaLighting.fixtures.clear();else arenaLighting.fixtures.erase(arenaRig.fixtures.at(size_t(i)).id);break;}
   case 123:arenaLighting={};arenaClock=0;arenaLast=0;break;
   case 124:arenaLighting.defaultScene=true;arenaLighting.blackout=false;arenaLighting.ambient=0;arenaLighting.emissive=true;break;
   case 125:arenaLighting.defaultScene=false;arenaLighting.blackout=false;arenaLighting.ambient=0;arenaLighting.emissive=false;break;
   case 126:lightingPresetDialog(h,false);return 0;
   case 127:lightingPresetDialog(h,true);return 0;
   case 128:DestroyWindow(h);return 0;
   default:return 0;
  }editorUpdate(h);lightEditorChanged(h);return 0;
 }
 case WM_TIMER:if(w==1){KillTimer(h,1);if(lightEditorDirty){lightEditorDirty=false;if(selected&&!arenaRig.fixtures.empty())preview(selected);}return 0;}break;
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_DESTROY:KillTimer(h,1);if(lightEditorDirty){lightEditorDirty=false;if(selected&&!arenaRig.fixtures.empty())SetTimer(win,6,34,nullptr);}arenaEditorWindow=nullptr;return 0;
 }
 }catch(const std::exception& e){MessageBoxA(h,e.what(),"Arena Lighting Editor",MB_ICONERROR);return 0;}
 return DefWindowProcA(h,m,w,l);
}
static void openLightingEditor(HWND owner){
 if(arenaRig.fixtures.empty())return;
 if(arenaEditorWindow){ShowWindow(arenaEditorWindow,SW_SHOW);SetForegroundWindow(arenaEditorWindow);return;}
 WNDCLASSA c{};c.lpfnWndProc=light_editor_proc;c.hInstance=GetModuleHandleA(nullptr);c.lpszClassName="MayhemArenaLightingEditor";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
 RegisterClassA(&c);RECT rect{0,0,ui_px(804),ui_px(550)};AdjustWindowRectEx(&rect,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW);
 arenaEditorWindow=CreateWindowExA(WS_EX_TOOLWINDOW,c.lpszClassName,"Arena Lighting Editor",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,owner,nullptr,c.hInstance,nullptr);
 if(arenaEditorWindow)ShowWindow(arenaEditorWindow,SW_SHOW);
}
}
