#pragma once
// Modeless preview-only scaler, independent of Ring Colour Editor presets.
static bool ring_size_available(){
 return selected&&bindModel&&!bindModel->skeletalPose&&!bindModel->vertices.empty()&&mayhem::ringSizeAsset(selected->name,external_active());
}
static void applyRingSize(mayhem::RingSize next){
 if(!ring_size_available())throw std::runtime_error("Select a static ring P3O first.");
 if(next==ringSize)return;
 // Reject overflow before committing the setting, including composed ropes/pads.
 mayhem::scaleRingPreview(ringPreviewModel?*ringPreviewModel:*bindModel,next);
 ringSize=next;
 preview(selected);
}
static void updateRingSizeEditor(HWND h){
 for(auto [id,value]:{std::pair{100,ringSize.width},std::pair{101,ringSize.length}}){
  SendDlgItemMessageA(h,id,TBM_SETPOS,TRUE,value);
  auto text=std::to_string(value)+"%";SetDlgItemTextA(h,id+10,text.c_str());
 }
}
static LRESULT CALLBACK ring_size_proc(HWND h,UINT m,WPARAM w,LPARAM l){
 try{switch(m){
 case WM_CREATE:{
  auto add=[&](const char* cls,const char* title,DWORD style,int id,int x,int y,int width,int height){
   return uiCreate(cls,title,WS_CHILD|WS_VISIBLE|style,x,y,width,height,h,reinterpret_cast<HMENU>(INT_PTR(id)),GetModuleHandleA(nullptr),nullptr);
  };
  add("STATIC","Width (X)",0,0,12,15,100,22);
  add("STATIC","Length (Z)",0,0,12,72,100,22);
  for(int row=0;row<2;++row){
   auto slider=add(TRACKBAR_CLASSA,"",WS_TABSTOP|TBS_AUTOTICKS,100+row,112,8+row*57,300,43);
   SendMessageA(slider,TBM_SETRANGE,TRUE,MAKELPARAM(mayhem::ringSizeMin,mayhem::ringSizeMax));
   SendMessageA(slider,TBM_SETTICFREQ,100,0);
   SendMessageA(slider,TBM_SETLINESIZE,0,1);
   SendMessageA(slider,TBM_SETPAGESIZE,0,25);
   add("STATIC","",SS_RIGHT,110+row,420,15+row*57,60,22);
  }
  add("STATIC","0% collapses an axis; 400% is four times its original size.\nHeight and original files are unchanged. Zoom out for large rings.",0,0,12,124,468,44);
  add("BUTTON","Reset to 100%",WS_TABSTOP|BS_PUSHBUTTON,120,179,166,150,29);
  add("BUTTON","Close",WS_TABSTOP|BS_PUSHBUTTON,121,337,166,143,29);
  updateRingSizeEditor(h);return 0;
 }
 case WM_HSCROLL:{
  const auto sender=reinterpret_cast<HWND>(l);
  if(sender!=GetDlgItem(h,100)&&sender!=GetDlgItem(h,101))break;
  mayhem::RingSize next{int(SendDlgItemMessageA(h,100,TBM_GETPOS,0,0)),int(SendDlgItemMessageA(h,101,TBM_GETPOS,0,0))};
  applyRingSize(next);updateRingSizeEditor(h);return 0;
 }
 case WM_COMMAND:
  if(HIWORD(w)==BN_CLICKED){
   if(LOWORD(w)==120){applyRingSize({});updateRingSizeEditor(h);return 0;}
   if(LOWORD(w)==121){DestroyWindow(h);return 0;}
  }break;
 case WM_CLOSE:DestroyWindow(h);return 0;
 case WM_DESTROY:ringSizeWindow=nullptr;return 0;
 }}catch(const std::exception& e){
  updateRingSizeEditor(h);
  if(externalSmoke)externalSmokeError=e.what();else MessageBoxA(h,e.what(),"Ring Size Scaler",MB_ICONERROR);
  return 0;
 }
 return DefWindowProcA(h,m,w,l);
}
static void openRingSizeEditor(HWND owner){
 if(!ring_size_available()){info("Select ring.p3o, ringhigh.p3o or ringpsx.p3o first.");return;}
 if(ringSizeWindow){ShowWindow(ringSizeWindow,SW_SHOW);SetForegroundWindow(ringSizeWindow);return;}
 WNDCLASSA c{};c.lpfnWndProc=ring_size_proc;c.hInstance=GetModuleHandleA(nullptr);c.lpszClassName="MayhemRingSizeScaler";c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
 RegisterClassA(&c);RECT rect{0,0,ui_px(492),ui_px(207)};AdjustWindowRectEx(&rect,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,FALSE,WS_EX_TOOLWINDOW);
 ringSizeWindow=CreateWindowExA(WS_EX_TOOLWINDOW,c.lpszClassName,"Ring Size Scaler",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU,CW_USEDEFAULT,CW_USEDEFAULT,rect.right-rect.left,rect.bottom-rect.top,owner,nullptr,c.hInstance,nullptr);
 if(ringSizeWindow)ShowWindow(ringSizeWindow,SW_SHOW);
}
