#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#include <commctrl.h>
#include <memory>
#include "psx_disc.hpp"
#include "resource_export.hpp"
#include "video_core.hpp"
#include "str_probe.hpp"
#include <sstream>
#include <iomanip>
using namespace wcw;
static HWND files,tree,status,win;
static std::unique_ptr<PSXDisc> disc;
static std::unique_ptr<ResourceNode> root;
static ResourceNode* selected=nullptr;
static Image image{};
static std::vector<unsigned char> bgra;
static void info(const std::string& s){SetWindowTextA(status,s.c_str());}
static void error(const std::exception& e){info(e.what());MessageBoxA(win,e.what(),"Asset browser",MB_OK|MB_ICONERROR);}
static void clear_preview(){selected=nullptr;image={};bgra.clear();InvalidateRect(win,nullptr,TRUE);}
static void insert(ResourceNode& n,HTREEITEM parent){
 std::string label=n.name+"  "+n.method;
 TVINSERTSTRUCTA t{};t.hParent=parent;t.hInsertAfter=TVI_LAST;t.item.mask=TVIF_TEXT|TVIF_PARAM;t.item.pszText=label.data();t.item.lParam=reinterpret_cast<LPARAM>(&n);
 auto item=reinterpret_cast<HTREEITEM>(SendMessageA(tree,TVM_INSERTITEMA,0,reinterpret_cast<LPARAM>(&t)));
 for(auto& c:n.children)insert(c,item);
 if(parent==TVI_ROOT)TreeView_Expand(tree,item,TVE_EXPAND);
}
static void open_disc(){
 wchar_t path[32768]{};OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrFilter=L"PS1 disc images\0*.bin;*.cue;*.iso\0All files\0*.*\0";f.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetOpenFileNameW(&f))return;
 auto next=std::make_unique<PSXDisc>(path);
 TreeView_DeleteAllItems(tree);clear_preview();root.reset();disc=std::move(next);
 SendMessageA(files,LB_RESETCONTENT,0,0);
 for(auto& e:disc->entries)SendMessageA(files,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(e.first.c_str()));
 info("Disc opened. Select a file to browse.");
}
static void preview(ResourceNode* n);
static void load_file(){
 if(!disc)return;
 auto i=SendMessageA(files,LB_GETCURSEL,0,0);if(i==LB_ERR)return;
 auto it=disc->entries.begin();std::advance(it,i);
 auto b=disc->read(it->first);TraversalBudget budget;
 auto next=std::make_unique<ResourceNode>();if(movie_name(it->first)){next->name=it->first;next->method="PS1 XA movie";next->original=std::move(b);}else *next=resource_tree(it->first,b,budget);
 TreeView_DeleteAllItems(tree);clear_preview();root=std::move(next);insert(*root,TVI_ROOT);preview(root.get());
}
static void preview(ResourceNode* n){
 clear_preview();selected=n;if(!n)return;
 info(n->name+" | "+std::to_string(n->original.size())+" bytes | "+n->method+" "+n->error);
 try{
 if(movie_name(n->name)){
 auto v=probe_str(n->original);std::ostringstream report;
 report<<n->name<<" | "<<v.width<<" x "<<v.height<<" | "<<v.complete<<" complete frames | "<<v.incomplete<<" incomplete | "<<v.audio<<" audio sectors | "<<v.invalid<<" invalid | "<<std::fixed<<std::setprecision(2)<<v.fps_at_2x<<" estimated FPS (2x CD)";
 info(report.str());return;
 }
 if(n->shpp_offset)image=shpp_texture(n->original).preview(n->original);
 else if(n->method=="SHPP")image=decode_shpp(n->original);
 else if(n->original.size()>=4&&tex_le(n->original,0,4)==16)image=decode_tim(n->original);
 else return;
 bgra.reserve(image.pixels.size()*4);
 for(std::size_t i=0;i<image.pixels.size();++i){
 auto p=image.pixels[i];unsigned x=unsigned(i%image.width),y=unsigned(i/image.width);
 unsigned base=((x/8+y/8)&1)?192:240;
 auto blend=[&](unsigned c){return static_cast<unsigned char>((c*p[3]+base*(255-p[3])+127)/255);};
 bgra.push_back(blend(p[2]));bgra.push_back(blend(p[1]));bgra.push_back(blend(p[0]));bgra.push_back(255);
 }
 InvalidateRect(win,nullptr,TRUE);
 }catch(const std::exception& e){info(n->name+" | Preview unavailable: "+e.what());}
}
static void save(bool png){
 if(!selected||(png&&bgra.empty()))return;
 wchar_t path[32768]{};OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrFilter=png?L"PNG image\0*.png\0":L"Binary file\0*.bin\0";f.lpstrDefExt=png?L"png":L"bin";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetSaveFileNameW(&f)){write_payload(path,png?encode_png(image):selected->original);info("Export complete");}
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
 wchar_t path[32768]{};OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrFilter=L"MP4 video\0*.mp4\0";f.lpstrDefExt=L"mp4";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(!GetSaveFileNameW(&f))return;output=path;
 }
 write_payload(input,selected->original);
 info("Converting PS1 movie...");UpdateWindow(status);
 convert_movie(input,output);std::filesystem::remove(input);
 
 info("MP4 conversion complete");
 }catch(...){std::error_code ec;std::filesystem::remove(input,ec);throw;}
}
static void extract(){
 if(!selected)return;
 wchar_t path[32768]{};OPENFILENAMEW f{};f.lStructSize=sizeof(f);f.hwndOwner=win;f.lpstrFile=path;f.nMaxFile=32768;f.lpstrTitle=L"Enter a NEW extraction folder name";f.Flags=OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetSaveFileNameW(&f)){export_resource_tree(*selected,path);info("Recursive extraction complete");}
}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 try{switch(m){
 case WM_CREATE:{
 win=h;auto button=[&](const char* s,int id,int x){CreateWindowA("BUTTON",s,WS_CHILD|WS_VISIBLE,x,8,130,28,h,reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),nullptr,nullptr);};
 button("Open disc",1,8);button("Export raw",2,146);button("Export PNG",3,284);button("Extract tree",4,422);button("Play video",7,560);button("Export MP4",8,698);
 files=CreateWindowA("LISTBOX","",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_VSCROLL|LBS_NOTIFY,8,44,220,400,h,(HMENU)5,nullptr,nullptr);
 tree=CreateWindowA(WC_TREEVIEWA,"",WS_CHILD|WS_VISIBLE|WS_BORDER|TVS_HASLINES|TVS_LINESATROOT|TVS_HASBUTTONS,236,44,320,400,h,(HMENU)6,nullptr,nullptr);
 status=CreateWindowA("STATIC","Open a Mayhem US disc image.",WS_CHILD|WS_VISIBLE,8,450,900,24,h,nullptr,nullptr,nullptr);return 0;}
 case WM_SIZE:{int width=LOWORD(l),height=HIWORD(l);int body=std::max(0,height-80);MoveWindow(files,8,44,220,body,TRUE);MoveWindow(tree,236,44,320,body,TRUE);MoveWindow(status,8,height-30,std::max(0,width-16),24,TRUE);return 0;}
 case WM_COMMAND: switch(LOWORD(w)){case 1:open_disc();break;case 2:save(false);break;case 3:save(true);break;case 4:extract();break;case 7:movie(true);break;case 8:movie(false);break;case 5:if(HIWORD(w)==LBN_SELCHANGE)load_file();break;}return 0;
 case WM_NOTIFY:{auto* n=reinterpret_cast<NMHDR*>(l);if(n->hwndFrom==tree&&n->code==TVN_SELCHANGEDA)preview(reinterpret_cast<ResourceNode*>(reinterpret_cast<NMTREEVIEWA*>(l)->itemNew.lParam));return 0;}
 case WM_PAINT:{PAINTSTRUCT p;auto dc=BeginPaint(h,&p);RECT r;GetClientRect(h,&r);
 if(!bgra.empty()&&r.right>572&&r.bottom>90){double scale=std::min(double(r.right-572)/image.width,double(r.bottom-90)/image.height);BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=image.width;bi.bmiHeader.biHeight=-static_cast<LONG>(image.height);bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;SetStretchBltMode(dc,COLORONCOLOR);StretchDIBits(dc,564,44,int(image.width*scale),int(image.height*scale),0,0,image.width,image.height,bgra.data(),&bi,DIB_RGB_COLORS,SRCCOPY);}EndPaint(h,&p);return 0;}
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }}catch(const std::exception& e){error(e);return 0;}return DefWindowProcA(h,m,w,l);
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR,int show){
 INITCOMMONCONTROLSEX c{sizeof(c),ICC_TREEVIEW_CLASSES};InitCommonControlsEx(&c);
 WNDCLASSA wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName="MayhemAssets";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);if(!RegisterClassA(&wc))return 1;
 auto h=CreateWindowA(wc.lpszClassName,"WCW Mayhem - Asset Browser (preview)",WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1100,720,nullptr,nullptr,instance,nullptr);if(!h)return 1;ShowWindow(h,show);MSG msg;while(GetMessageA(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageA(&msg);}return 0;
}
