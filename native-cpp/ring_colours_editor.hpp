#pragma once
// Modeless editor for the original static ring models. Only a transient
// preview mesh and texture table are changed; raw and bind-pose exports stay native.
static int ring_selection_kind(){return selected?mayhem::ringNativeKind(selected->name,selected->original):-1;}
static void prepareRingEditor(){
 if(ringAssembly)return;
 const int kind=ring_selection_kind();
 if(kind<0||!bindModel)throw std::runtime_error("Select an original ring.p3o, ringhigh.p3o or ringpsx.p3o.");
 mayhem::RingMesh base{*bindModel,modelTextureImages};
 std::array<mayhem::RingMesh,4> corners;
 if(kind!=2)for(size_t i=0;i<4;++i){
  const auto* name=mayhem::ringNativeAssets[i+3].name;const ResourceNode* found=nullptr;
  if(external_active()){if(externalAssets.files.count(name))found=&externalAssets.get(name);}
  else if(root&&lower_asset(root->name)=="motex.big")for(const auto& node:root->children)if(lower_asset(node.name)==name){if(found)throw std::runtime_error("Ring: ambiguous native corner");found=&node;}
  if(!found||!mayhem::ringNativeMatches(i+3,found->original))throw std::runtime_error(std::string("Ring: original ")+name+" required (import all four corner P3O/PTL pairs for external rings).");
  corners[i]={mayhem::decodeObjP3O(found->original),read_model_preview_textures(*found)};
 }
 auto prepared=mayhem::assembleNativeRing(std::move(base),kind==2,corners);
 ringOriginalTextures=modelTextureImages;ringAssembly=std::move(prepared);
}
static void applyRingColours(const mayhem::RingColours& next){
 if(!ringAssembly)throw std::runtime_error("Ring: assembly unavailable");
 if(next.enabled){
  auto result=mayhem::colourNativeRing(*ringAssembly,next);
  ringPreviewModel=std::move(result.model);modelTextureImages=std::move(result.textures);
  if(modelMode)SendMessageA(modelMode,CB_SETCURSEL,2,0);
 }else{ringPreviewModel.reset();modelTextureImages=ringOriginalTextures;}
 ringSettings=next;modelMipChains.clear();sceneMaterialCache.clear();gpuFault.clear();
 if(selected)preview(selected);
}
static std::string ringButtonText(const std::optional<mayhem::RingRgb>& rgb){
 if(!rgb)return "Native";char buffer[12]{};std::snprintf(buffer,sizeof(buffer),"#%02X%02X%02X",unsigned((*rgb)[0]),unsigned((*rgb)[1]),unsigned((*rgb)[2]));return buffer;
}
static std::optional<mayhem::RingRgb> chooseRingColour(HWND h,mayhem::RingRgb start){
 if(externalSmoke&&ringSmokeColour)return ringSmokeColour;
 static COLORREF custom[16]{};
 CHOOSECOLORW cc{};cc.lStructSize=sizeof(cc);cc.hwndOwner=h;cc.rgbResult=RGB(start[0],start[1],start[2]);cc.lpCustColors=custom;cc.Flags=CC_RGBINIT|CC_FULLOPEN;
 if(!ChooseColorW(&cc))return {};
 return mayhem::RingRgb{GetRValue(cc.rgbResult),GetGValue(cc.rgbResult),GetBValue(cc.rgbResult)};
}
static void ringEditorUpdate(HWND h){
 const auto& presets=mayhem::ringPresets();int choice=int(presets.size());
 for(size_t i=0;i<presets.size();++i)if(ringSettings==presets[i].settings){choice=int(i);break;}
 SendDlgItemMessageA(h,100,CB_SETCURSEL,choice,0);
 for(size_t i=0;i<mayhem::ringParts;++i)for(int base:{200,300}){
  auto c=base==200?std::optional<mayhem::RingRgb>{ringSettings.ropes[i]}:ringSettings.pads[i];
  auto button=GetDlgItem(h,base+int(i));SetWindowTextA(button,ringButtonText(c).c_str());InvalidateRect(button,nullptr,TRUE);
 }
 SetDlgItemTextA(h,101,ringSettings.enabled?"Live textured preview; raw and OBJ exports remain original.":"Original unassembled model. Choose a preset or edit a colour to enable the preview.");
}
static void ringPresetDialog(HWND h,bool save){
 wchar_t path[MAX_PATH]=L"";
 OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=h;f.lpstrFilter=L"Ring colour presets (*.ringcolours)\0*.ringcolours\0\0";f.lpstrFile=path;f.nMaxFile=MAX_PATH;f.lpstrDefExt=L"ringcolours";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR|(save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
 if(!(save?GetSaveFileNameW(&f):GetOpenFileNameW(&f)))return;
 const std::filesystem::path p(path);if(save){
  if(mayhem::obj_lower(p.extension().string())!=".ringcolours"||externalAssets.protects(p))throw std::runtime_error("Save to a separate .ringcolours file.");
  std::ofstream out(p);mayhem::writeRingColours(out,ringSettings);
 }else{std::ifstream in(p);auto s=mayhem::readRingColours(in);applyRingColours(s);ringEditorUpdate(h);}
}
static LRESULT CALLBACK ring_editor_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 try{switch(m){
 case WM_CREATE:{
  auto add=[&](const char* cls,const char* t,DWORD style,int id,int x,int y,int width,int height){return uiCreate(cls,t,WS_CHILD|WS_VISIBLE|style,x,y,width,height,h,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleA(nullptr),nullptr);};
  auto label=[&](const char* t,int x,int y,int width){add("STATIC",t,0,0,x,y,width,22);};
  auto button=[&](const char* t,int id,int x,int y,int width){add("BUTTON",t,BS_PUSHBUTTON|WS_TABSTOP,id,x,y,width,28);};
  label("Preset",12,13,52);auto combo=add("COMBOBOX","",CBS_DROPDOWNLIST|WS_VSCROLL|WS_TABSTOP,100,70,10,680,300);
  for(const auto& p:mayhem::ringPresets())SendMessageA(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(p.label));
  SendMessageA(combo,CB_ADDSTRING,0,reinterpret_cast<LPARAM>("Custom (individual colours)"));
  label("Ropes - four sides, three levels",12,44,355);label("Turnbuckle pads - four corners, three levels",392,44,355);
  const char* levels[]{"Top","Middle","Bottom"};
  const char* sides[]{"1 - 2 (+Z)","2 - 3 (-X)","3 - 4 (-Z)","4 - 1 (+X)"};
  const char* corners[]{"1 (+X,+Z)","2 (-X,+Z)","3 (-X,-Z)","4 (+X,-Z)"};
  for(int panel=0;panel<2;++panel){
   int x=panel?392:12;for(int k=0;k<3;++k)label(levels[k],x+98+k*86,68,78);
   for(int c=0;c<4;++c){label(panel?corners[c]:sides[c],x,96+c*35,94);for(int k=0;k<3;++k)add("BUTTON","",BS_OWNERDRAW|WS_TABSTOP,(panel?300:200)+c*3+k,x+94+k*86,91+c*35,81,29);}
  }
  button("Set all ropes...",110,12,242,166);button("Set all pads...",111,392,242,166);button("Native pads",112,566,242,180);
  button("Original model",113,12,279,166);button("Load preset...",114,186,279,166);button("Save preset...",115,392,279,166);button("Close",116,566,279,180);
  add("STATIC","",0,101,12,320,740,44);
  add("STATIC","Click any swatch for a custom RGB colour. Coordinates match native corner numbers; rotate the preview to inspect each side. Ropes are preview geometry, not a game patch.",0,0,12,369,740,55);
  ringEditorUpdate(h);return 0;
 }
 case WM_DRAWITEM:{
  auto* d=reinterpret_cast<DRAWITEMSTRUCT*>(l);if(!d)return FALSE;int id=int(d->CtlID);
  if(!((id>=200&&id<212)||(id>=300&&id<312)))break;
  auto c=id<300?std::optional<mayhem::RingRgb>{ringSettings.ropes[id-200]}:ringSettings.pads[id-300];
  auto rgb=c.value_or(mayhem::RingRgb{180,180,180});auto br=CreateSolidBrush(RGB(rgb[0],rgb[1],rgb[2]));FillRect(d->hDC,&d->rcItem,br);DeleteObject(br);
  FrameRect(d->hDC,&d->rcItem,reinterpret_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));
  SetBkMode(d->hDC,TRANSPARENT);SetTextColor(d->hDC,((int(rgb[0])*299+int(rgb[1])*587+int(rgb[2])*114)>128000)?RGB(0,0,0):RGB(255,255,255));
  auto r=d->rcItem;auto t=ringButtonText(c);DrawTextA(d->hDC,t.c_str(),-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
  if(d->itemState&ODS_FOCUS){InflateRect(&r,-3,-3);DrawFocusRect(d->hDC,&r);}return TRUE;
 }
 case WM_COMMAND:{
  const int id=LOWORD(w),code=HIWORD(w);auto next=ringSettings;
  if(id==100&&code==CBN_SELCHANGE){int i=int(SendDlgItemMessageA(h,100,CB_GETCURSEL,0,0));if(i>=0&&i<int(mayhem::ringPresets().size()))next=mayhem::ringPresets()[size_t(i)].settings;else return 0;}
  else if(code==BN_CLICKED){
   if(id>=200&&id<212){auto c=chooseRingColour(h,next.ropes[id-200]);if(!c)return 0;next.ropes[id-200]=*c;next.enabled=true;}
   else if(id>=300&&id<312){auto c=chooseRingColour(h,next.pads[id-300].value_or(mayhem::ringBlue));if(!c)return 0;next.pads[id-300]=*c;next.enabled=true;}
   else if(id==110||id==111){auto c=chooseRingColour(h,id==110?next.ropes[0]:next.pads[0].value_or(mayhem::ringBlue));if(!c)return 0;if(id==110)next.ropes.fill(*c);else next.pads.fill(*c);next.enabled=true;}
   else if(id==112){next.pads.fill(std::nullopt);next.enabled=true;}
   else if(id==113)next={};
   else if(id==114||id==115){ringPresetDialog(h,id==115);return 0;}
   else if(id==116){DestroyWindow(h);return 0;}
   else return 0;
  }else return 0;
  applyRingColours(next);ringEditorUpdate(h);return 0;
 }
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_DESTROY:ringEditorWindow=nullptr;return 0;
 }}catch(const std::exception& e){if(externalSmoke)externalSmokeError=e.what();else MessageBoxA(h,e.what(),"Ring Colour Editor",MB_ICONERROR);ringEditorUpdate(h);return 0;}
 return DefWindowProcA(h,m,w,l);
}
static void openRingEditor(HWND owner){
 if(ringEditorWindow){ShowWindow(ringEditorWindow,SW_SHOW);SetForegroundWindow(ringEditorWindow);return;}
 prepareRingEditor();
 WNDCLASSA c{};c.lpfnWndProc=ring_editor_proc;c.hInstance=GetModuleHandleA(nullptr);c.lpszClassName="MayhemRingColourEditor";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
 RegisterClassA(&c);RECT rect{0,0,ui_px(764),ui_px(426)};AdjustWindowRectEx(&rect,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW);
 ringEditorWindow=CreateWindowExA(WS_EX_TOOLWINDOW,c.lpszClassName,"Ring Colour Editor",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,owner,nullptr,c.hInstance,nullptr);
 if(ringEditorWindow)ShowWindow(ringEditorWindow,SW_SHOW);
}
