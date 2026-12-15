#define UNICODE
#define _UNICODE
#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <vector>
#include <filesystem>
namespace fs=std::filesystem;
HWND listbox, address, status;
fs::path current;
std::vector<fs::path> entries;
int mode=0;
void refresh(HWND w, fs::path p){
 std::error_code ec;
 if(!fs::is_directory(p,ec)){SetWindowTextW(status,L"Folder unavailable");return;}
 current=p; SetWindowTextW(address,p.c_str()); SendMessageW(listbox,LB_RESETCONTENT,0,0); entries.clear();
 for(fs::directory_iterator it(p,fs::directory_options::skip_permission_denied,ec),end; !ec && it!=end;it.increment(ec)){
 auto q=it->path(); bool dir=it->is_directory(ec); if(ec){ec.clear();continue;}
 auto ext=q.extension().wstring(); for(auto &ch:ext)ch=towlower(ch);
 if(!dir && mode==1 && ext!=L".jpg" && ext!=L".jpeg" && ext!=L".png" && ext!=L".bmp" && ext!=L".gif" && ext!=L".webp")continue;
 if(!dir && mode==2 && ext!=L".mp4" && ext!=L".mkv" && ext!=L".mov" && ext!=L".avi" && ext!=L".webm" && ext!=L".wmv")continue;
 entries.push_back(q); auto label=(dir?L"[Folder] ":L"")+q.filename().wstring(); SendMessageW(listbox,LB_ADDSTRING,0,(LPARAM)label.c_str());
 }
 SetWindowTextW(status,(std::to_wstring(entries.size())+L" items | Media opens in Windows default player").c_str());
}
LRESULT CALLBACK proc(HWND w,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_CREATE:{
 const wchar_t* names[]={L"Files",L"Photos",L"Videos",L"Up",L"Go"};
 for(int i=0;i<5;i++)CreateWindowW(L"BUTTON",names[i],WS_CHILD|WS_VISIBLE,10+i*90,10,85,30,w,(HMENU)(INT_PTR)(100+i),nullptr,nullptr);
 address=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,10,50,700,28,w,(HMENU)200,nullptr,nullptr);
 listbox=CreateWindowW(L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,10,88,700,400,w,(HMENU)201,nullptr,nullptr);
 status=CreateWindowW(L"STATIC",L"",WS_CHILD|WS_VISIBLE,10,500,700,24,w,nullptr,nullptr,nullptr);
 wchar_t home[MAX_PATH]; if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_PROFILE,nullptr,0,home)))refresh(w,home);else refresh(w,L"C:\\");return 0;}
 case WM_SIZE:{int x=LOWORD(b),y=HIWORD(b);MoveWindow(address,10,50,max(1,x-20),28,TRUE);MoveWindow(listbox,10,88,max(1,x-20),max(1,y-120),TRUE);MoveWindow(status,10,max(90,y-28),max(1,x-20),24,TRUE);return 0;}
 case WM_COMMAND:{int id=LOWORD(a);if(id>=100&&id<=102){mode=id-100;refresh(w,current);}else if(id==103){auto p=current.parent_path();if(!p.empty())refresh(w,p);}else if(id==104){int n=GetWindowTextLengthW(address);std::wstring p(n+1,L'\0');GetWindowTextW(address,p.data(),n+1);p.resize(n);refresh(w,p);}else if(id==201&&HIWORD(a)==LBN_DBLCLK){auto i=SendMessageW(listbox,LB_GETCURSEL,0,0);if(i>=0&&(size_t)i<entries.size()){auto p=entries[i];std::error_code ec;if(fs::is_directory(p,ec))refresh(w,p);else ShellExecuteW(w,L"open",p.c_str(),nullptr,nullptr,SW_SHOWNORMAL);}}return 0;}
 case WM_CTLCOLORLISTBOX:case WM_CTLCOLOREDIT:case WM_CTLCOLORSTATIC:SetTextColor((HDC)a,RGB(240,240,240));SetBkColor((HDC)a,RGB(24,24,24));return (LRESULT)GetStockObject(BLACK_BRUSH);
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }return DefWindowProcW(w,m,a,b);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int show){WNDCLASSW wc{};wc.hInstance=h;wc.lpfnWndProc=proc;wc.lpszClassName=L"WinHustPreview";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);if(!RegisterClassW(&wc))return 1;HWND w=CreateWindowW(wc.lpszClassName,L"WinHust - Native bridge preview",WS_OVERLAPPEDWINDOW, CW_USEDEFAULT,CW_USEDEFAULT,900,650,nullptr,nullptr,h,nullptr);if(!w)return 2;ShowWindow(w,show);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return 0;}
