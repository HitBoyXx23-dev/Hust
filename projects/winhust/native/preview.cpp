#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <oleidl.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <knownfolders.h>
#include <dbt.h>
#include <wincodec.h>
#include <mfapi.h>
#include <mfplay.h>
#include <string>
#include <vector>
#include <filesystem>
#include <algorithm>
#include <cstdint>
#include <new>
#include <cstring>
#include <cwctype>
#include <atomic>
#include <thread>
#include <memory>
#include <cwchar>
#include <utility>
#include <initializer_list>
#include <unordered_map>
#include <unordered_set>
#include <list>

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "mfplay.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "comctl32.lib")

namespace fs = std::filesystem;
static constexpr int ID_FILES=100, ID_PHOTOS=101, ID_VIDEOS=102, ID_UP=103;
static constexpr int ID_GO=104, ID_OPEN=105, ID_DELETE=106, ID_COPY=107;
static constexpr int ID_NEW_TAB=108, ID_CLOSE_TAB=109;
static constexpr int ID_NEW_FOLDER=110, ID_RENAME=111, ID_COPY_TO=112, ID_MOVE_TO=113;
static constexpr int ID_SEEK=124, ID_PLAY_PAUSE=125, ID_STOP=126, ID_VOLUME=127, ID_SPEED=128;
static constexpr int ID_BREADCRUMB_BASE=600;
static constexpr int ID_ADDRESS=200, ID_SEARCH=202, ID_LIST=201;
static int getX(LPARAM p) { return (int)(short)LOWORD(p); }
static int getY(LPARAM p) { return (int)(short)HIWORD(p); }
static HMENU controlId(int id) { return reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)); }
static constexpr int CMD_ZOOM_IN=300, CMD_ZOOM_OUT=301, CMD_FIT=302, CMD_ACTUAL=303, CMD_ROTATE=304, CMD_PLAY_PAUSE=310, CMD_STOP=311, CMD_MUTE=312, CMD_LOOP=313;
static constexpr int CMD_BACK=320, CMD_FORWARD=321, CMD_NAV_UP=322, CMD_SLIDESHOW=323;
static constexpr int CMD_NEW_TAB=324, CMD_CLOSE_TAB=325;
static constexpr int CMD_NEW_FOLDER=326, CMD_RENAME=327, CMD_COPY_TO=328, CMD_MOVE_TO=329;
static constexpr int CMD_CUT=330, CMD_COPY_FILES=331, CMD_PASTE=332;
static constexpr int CMD_VIEW_DETAILS=333, CMD_VIEW_THUMBNAILS=334, CMD_ROTATE_CCW=335, CMD_PROPERTIES=336, CMD_SHOW_HIDDEN=337, CMD_OPEN_WITH=338;
static constexpr UINT_PTR TIMER_SLIDESHOW=77, TIMER_PLAYBACK=78, TIMER_SEARCH_DEBOUNCE=79, TIMER_DIRECTORY_DEBOUNCE=80;
static_assert(TIMER_PLAYBACK!=TIMER_SEARCH_DEBOUNCE && TIMER_DIRECTORY_DEBOUNCE!=TIMER_PLAYBACK && TIMER_DIRECTORY_DEBOUNCE!=TIMER_SEARCH_DEBOUNCE && TIMER_DIRECTORY_DEBOUNCE!=TIMER_SLIDESHOW, "UI timers must use distinct IDs");
static constexpr int SORT_NAME=0, SORT_TYPE=1, SORT_SIZE=2, SORT_MODIFIED=3;
static constexpr UINT WM_PLAYER_READY=WM_APP+7;
static constexpr UINT WM_PLAYER_FAILED=WM_APP+11;
static constexpr UINT WM_PLAYER_ENDED=WM_APP+12;
static constexpr UINT WM_SCAN_COMPLETE=WM_APP+8;
static constexpr UINT WM_IMAGE_COMPLETE=WM_APP+9;
static constexpr UINT WM_THUMBNAIL_COMPLETE=WM_APP+10;
static constexpr UINT WM_DIRECTORY_CHANGED=WM_APP+13;

HWND g_main=nullptr, g_list=nullptr, g_address=nullptr, g_search=nullptr, g_status=nullptr, g_preview=nullptr, g_tabsControl=nullptr, g_sidebar=nullptr;
HWND g_seek=nullptr, g_playPause=nullptr, g_stop=nullptr, g_volume=nullptr, g_speed=nullptr;
HMENU g_playbackMenu=nullptr, g_viewMenu=nullptr;
static constexpr float g_videoRates[]={0.5f,0.75f,1.0f,1.25f,1.5f,2.0f};
static const wchar_t* g_videoRateLabels[]={L"0.5x",L"0.75x",L"1x",L"1.25x",L"1.5x",L"2x"};
static constexpr int g_videoRateCount=6;
int g_videoRateIndex=2;
bool g_videoMuted=false, g_videoLoop=false;
std::wstring g_playbackError;
HIMAGELIST g_thumbnailList=nullptr;
bool g_thumbnailView=false;
HINSTANCE g_instance=nullptr;
struct ScanEntry {
    fs::path path;
    std::wstring name, nameKey, type, sizeText, modifiedText;
    uint64_t size=0;
    FILETIME modified{};
    bool isDirectory=false, hasSize=false, hasModified=false;
};
struct ScanResult { uint64_t generation=0; std::vector<ScanEntry> entries; bool truncated=false; bool failed=false; };
struct NavigationItemData { fs::path path; bool driveRoot=false; };
struct TabState { fs::path path; std::vector<fs::path> backHistory, forwardHistory; std::vector<fs::path> selectedPaths; fs::path focusedPath; int mode=0, sortColumn=SORT_NAME; std::wstring search; bool thumbnails=false, sortAscending=true, showHidden=false; };
struct ImageResult { uint64_t generation=0; fs::path path; HRESULT hr=E_FAIL; UINT width=0,height=0; std::wstring camera,dateTaken; std::vector<BYTE> pixels; };
struct ThumbnailResult { uint64_t generation=0; fs::path path; HRESULT hr=E_FAIL; HBITMAP bitmap=nullptr; };
fs::path g_current;
std::vector<ScanEntry> g_entries;
std::vector<fs::path> g_backHistory, g_forwardHistory;
std::vector<TabState> g_tabs;
std::vector<std::unique_ptr<NavigationItemData>> g_navigationItems;
bool g_syncingNavigation=false;
std::vector<HWND> g_breadcrumbButtons;
std::vector<fs::path> g_breadcrumbPaths;
std::vector<std::wstring> g_breadcrumbLabels;
fs::path g_breadcrumbFor;
int g_activeTab=0;
bool g_restoringTab=false, g_promptClassReady=false;
std::atomic<uint64_t> g_scanGeneration{0};
std::atomic<uint64_t> g_imageGeneration{0};
std::atomic<uint64_t> g_thumbnailGeneration{0};
std::atomic<uint64_t> g_directoryWatchGeneration{0};
std::atomic<uint64_t> g_directoryChangeEventCount{0};
std::atomic<uint64_t> g_directoryRefreshCount{0};
HANDLE g_directoryWatchStop=nullptr;
std::thread g_directoryWatchThread;
fs::path g_directoryWatchPath;
struct ThumbnailCacheEntry { int imageIndex=-1; std::list<std::wstring>::iterator lru; };
std::unordered_map<std::wstring,ThumbnailCacheEntry> g_thumbnailCache;
std::list<std::wstring> g_thumbnailLru;
std::unordered_set<std::wstring> g_thumbnailPending,g_thumbnailFailed;
WNDPROC g_oldListProc=nullptr;
int g_mode=0;
int g_sortColumn=SORT_NAME;
bool g_sortAscending=true, g_showHidden=false;
std::wstring g_searchText;
std::vector<BYTE> g_pixels;
UINT g_imageWidth=0, g_imageHeight=0;
std::wstring g_previewText=L"Select a photo or video to preview";
IMFPMediaPlayer* g_player=nullptr;
bool g_comReady=false, g_mfReady=false, g_videoPlaying=false, g_videoLoaded=false, g_userSeeking=false;
std::atomic<uint64_t> g_playerGeneration{0};
MFTIME g_videoDuration=0, g_videoPosition=0;
double g_zoom=1.0, g_panX=0.0, g_panY=0.0;
bool g_dragging=false, g_slideshow=false, g_imageLoading=false;
POINT g_dragPoint{};

static std::wstring lower(std::wstring s) {
    std::transform(s.begin(),s.end(),s.begin(),[](wchar_t c){return (wchar_t)towlower(c);});
    return s;
}
static bool imageExt(const std::wstring& e) {
    auto x=lower(e);
    return x==L".jpg"||x==L".jpeg"||x==L".jpe"||x==L".png"||x==L".bmp"||
           x==L".gif"||x==L".tif"||x==L".tiff"||x==L".webp"||x==L".ico"||
           x==L".heic"||x==L".avif";
}
static bool videoExt(const std::wstring& e) {
    auto x=lower(e);
    return x==L".mp4"||x==L".m4v"||x==L".mov"||x==L".wmv"||x==L".avi"||
           x==L".mkv"||x==L".webm"||x==L".mpeg"||x==L".mpg"||x==L".3gp";
}
static void statusText(const std::wstring& s) { if(g_status) SetWindowTextW(g_status,s.c_str()); }
static std::wstring formatSize(uint64_t bytes) {
    if(bytes<1024) return std::to_wstring(bytes)+L" B";
    const wchar_t* units[]={L"KB",L"MB",L"GB",L"TB"};
    double value=(double)bytes;
    int unit=-1;
    do { value/=1024.0; ++unit; } while(value>=1024.0 && unit<3);
    wchar_t buffer[64]{};
    swprintf_s(buffer,L"%.1f %s",value,units[unit]);
    return buffer;
}
static std::wstring formatModified(const FILETIME& modified) {
    if(modified.dwLowDateTime==0 && modified.dwHighDateTime==0) return L"";
    FILETIME local{};
    SYSTEMTIME st{};
    if(!FileTimeToLocalFileTime(&modified,&local) || !FileTimeToSystemTime(&local,&st)) return L"";
    wchar_t date[64]{},time[64]{};
    GetDateFormatEx(LOCALE_NAME_USER_DEFAULT,DATE_SHORTDATE,&st,nullptr,date,64,nullptr);
    GetTimeFormatEx(LOCALE_NAME_USER_DEFAULT,TIME_NOSECONDS,&st,nullptr,time,64);
    return std::wstring(date)+L" "+time;
}
static int compareText(const std::wstring& a,const std::wstring& b) {
    int result=CompareStringOrdinal(a.c_str(),(int)a.size(),b.c_str(),(int)b.size(),TRUE);
    return result==CSTR_LESS_THAN?-1:result==CSTR_GREATER_THAN?1:0;
}
static std::wstring sortHeaderLabel(int column,int activeColumn,bool ascending) {
    static const wchar_t* labels[]={L"Name",L"Type",L"Size",L"Date modified"};
    if(column<0 || column>=4) column=SORT_NAME;
    std::wstring label=labels[column];
    if(column==activeColumn) label+=ascending?L" \x25B2":L" \x25BC";
    return label;
}
static void updateSortHeader() {
    if(!g_list) return;
    for(int i=0;i<4;i++) {
        std::wstring label=sortHeaderLabel(i,g_sortColumn,g_sortAscending);
        LVCOLUMNW column{}; column.mask=LVCF_TEXT; column.pszText=label.data();
        ListView_SetColumn(g_list,i,&column);
    }
}
static void sortEntries(std::vector<ScanEntry>& entries,int column,bool ascending) {
    std::sort(entries.begin(),entries.end(),[column,ascending](const ScanEntry& a,const ScanEntry& b) {
        if(a.isDirectory!=b.isDirectory) return a.isDirectory>b.isDirectory;
        int cmp=0;
        switch(column) {
            case SORT_TYPE: cmp=compareText(a.type,b.type); break;
            case SORT_SIZE: cmp=a.size<b.size?-1:a.size>b.size?1:0; break;
            case SORT_MODIFIED: cmp=CompareFileTime(&a.modified,&b.modified); break;
            default: cmp=compareText(a.nameKey,b.nameKey); break;
        }
        if(cmp==0) cmp=compareText(a.nameKey,b.nameKey);
        return ascending?cmp<0:cmp>0;
    });
}
static int selectedIndex() {
    return g_list?ListView_GetNextItem(g_list,-1,LVNI_SELECTED):-1;
}
static void layoutBreadcrumbs(int width) {
    int x=10;
    const int right=max(60,width-10);
    for(size_t i=0;i<g_breadcrumbButtons.size();++i) {
        HWND button=g_breadcrumbButtons[i];
        if(!IsWindow(button)) continue;
        int desired=max(48,min(160,24+(int)g_breadcrumbLabels[i].size()*8));
        int remaining=right-x;
        if(remaining<48) { ShowWindow(button,SW_HIDE); continue; }
        int actual=min(desired,remaining);
        MoveWindow(button,x,82,actual,26,TRUE);
        ShowWindow(button,SW_SHOW);
        x+=actual+4;
    }
}
static void updateBreadcrumbs() {
    if(!g_main || g_current.empty() || g_current==g_breadcrumbFor) return;
    for(HWND button:g_breadcrumbButtons) if(IsWindow(button)) DestroyWindow(button);
    g_breadcrumbButtons.clear();
    g_breadcrumbPaths.clear();
    g_breadcrumbLabels.clear();
    std::vector<std::pair<std::wstring,fs::path>> all;
    const fs::path root=g_current.root_path();
    fs::path accumulated=root;
    if(!root.empty()) {
        std::wstring rootLabel=g_current.root_name().wstring();
        if(rootLabel.empty()) rootLabel=root.wstring();
        all.push_back({rootLabel,root});
    }
    for(const auto& part:g_current.relative_path()) {
        if(part.empty() || part==L".") continue;
        accumulated/=part;
        all.push_back({part.wstring(),accumulated});
    }
    if(all.empty()) all.push_back({g_current.wstring(),g_current});
    std::vector<std::pair<std::wstring,fs::path>> visible;
    if(all.size()>6) {
        visible.push_back(all.front());
        visible.push_back({L"...",all[all.size()-5].second});
        for(size_t i=all.size()-4;i<all.size();++i) visible.push_back(all[i]);
    } else visible=all;
    for(size_t i=0;i<visible.size();++i) {
        g_breadcrumbLabels.push_back(visible[i].first);
        g_breadcrumbPaths.push_back(visible[i].second);
        HWND button=CreateWindowW(L"BUTTON",visible[i].first.c_str(),WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,
                                  10,82,80,26,g_main,controlId(ID_BREADCRUMB_BASE+(int)i),g_instance,nullptr);
        g_breadcrumbButtons.push_back(button);
    }
    g_breadcrumbFor=g_current;
    RECT rc{}; GetClientRect(g_main,&rc);
    layoutBreadcrumbs(rc.right-rc.left);
}
static bool sameNavigationPath(const fs::path& left,const fs::path& right) {
    if(left.empty() || right.empty()) return false;
    const std::wstring a=left.lexically_normal().wstring();
    const std::wstring b=right.lexically_normal().wstring();
    return CompareStringOrdinal(a.c_str(),-1,b.c_str(),-1,TRUE)==CSTR_EQUAL;
}
static NavigationItemData* navigationData(HTREEITEM item) {
    if(!g_sidebar || !item) return nullptr;
    TVITEMW value{}; value.mask=TVIF_PARAM; value.hItem=item;
    if(!TreeView_GetItem(g_sidebar,&value)) return nullptr;
    return reinterpret_cast<NavigationItemData*>(value.lParam);
}
static HTREEITEM insertNavigationItem(HTREEITEM parent,const std::wstring& label,
                                      const fs::path& path,bool driveRoot=false) {
    auto data=std::make_unique<NavigationItemData>();
    data->path=path;
    data->driveRoot=driveRoot;
    TVINSERTSTRUCTW insert{};
    insert.hParent=parent?parent:TVI_ROOT;
    insert.hInsertAfter=TVI_LAST;
    insert.item.mask=TVIF_TEXT|TVIF_PARAM;
    insert.item.pszText=const_cast<wchar_t*>(label.c_str());
    insert.item.lParam=reinterpret_cast<LPARAM>(data.get());
    HTREEITEM item=TreeView_InsertItem(g_sidebar,&insert);
    if(item) g_navigationItems.push_back(std::move(data));
    return item;
}
static fs::path profileFolderPath() {
    wchar_t value[MAX_PATH]{};
    return SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_PROFILE,nullptr,0,value))?fs::path(value):fs::path();
}
static fs::path knownFolderPath(REFKNOWNFOLDERID id) {
    PWSTR value=nullptr;
    if(FAILED(SHGetKnownFolderPath(id,KF_FLAG_DEFAULT,nullptr,&value)) || !value) return {};
    fs::path result(value);
    CoTaskMemFree(value);
    return result;
}
static HTREEITEM findNavigationItemForPath(const fs::path& path) {
    if(!g_sidebar || path.empty()) return nullptr;
    HTREEITEM driveMatch=nullptr;
    const fs::path rootPath=path.root_path();
    for(HTREEITEM root=TreeView_GetRoot(g_sidebar);root;root=TreeView_GetNextSibling(g_sidebar,root)) {
        NavigationItemData* rootData=navigationData(root);
        if(rootData && sameNavigationPath(rootData->path,path)) return root;
        for(HTREEITEM child=TreeView_GetChild(g_sidebar,root);child;child=TreeView_GetNextSibling(g_sidebar,child)) {
            NavigationItemData* data=navigationData(child);
            if(!data || data->path.empty()) continue;
            if(sameNavigationPath(data->path,path)) return child;
            if(data->driveRoot && sameNavigationPath(data->path,rootPath)) driveMatch=child;
        }
    }
    return driveMatch;
}
static void syncNavigationSelection() {
    if(!g_sidebar) return;
    HTREEITEM target=findNavigationItemForPath(g_current);
    g_syncingNavigation=true;
    TreeView_SelectItem(g_sidebar,target);
    if(target) TreeView_EnsureVisible(g_sidebar,target);
    g_syncingNavigation=false;
}
static void populateNavigationTree() {
    if(!g_sidebar) return;
    TreeView_DeleteAllItems(g_sidebar);
    g_navigationItems.clear();
    HTREEITEM quick=insertNavigationItem(nullptr,L"Quick access",{});
    HTREEITEM thisPc=insertNavigationItem(nullptr,L"This PC",{});
    if(!quick || !thisPc) return;

    std::vector<fs::path> added;
    auto addFolder=[&](const wchar_t* label,const fs::path& path) {
        if(path.empty()) return;
        std::error_code error;
        if(!fs::is_directory(path,error) || error) return;
        for(const auto& existing:added) if(sameNavigationPath(existing,path)) return;
        if(insertNavigationItem(quick,label,path)) added.push_back(path);
    };
    addFolder(L"Home",profileFolderPath());
    addFolder(L"Desktop",knownFolderPath(FOLDERID_Desktop));
    addFolder(L"Documents",knownFolderPath(FOLDERID_Documents));
    addFolder(L"Downloads",knownFolderPath(FOLDERID_Downloads));
    addFolder(L"Pictures",knownFolderPath(FOLDERID_Pictures));
    addFolder(L"Music",knownFolderPath(FOLDERID_Music));
    addFolder(L"Videos",knownFolderPath(FOLDERID_Videos));

    const DWORD drives=GetLogicalDrives();
    for(int index=0;index<26;index++) {
        if((drives&(1u<<index))==0) continue;
        wchar_t root[4]={(wchar_t)(L'A'+index),L':',L'\\',L'\0'};
        const UINT type=GetDriveTypeW(root);
        if(type==DRIVE_NO_ROOT_DIR) continue;
        wchar_t volume[MAX_PATH]{};
        if(type==DRIVE_FIXED) GetVolumeInformationW(root,volume,MAX_PATH,nullptr,nullptr,nullptr,nullptr,0);
        const wchar_t* kind=type==DRIVE_REMOVABLE?L"Removable":
            type==DRIVE_REMOTE?L"Network":type==DRIVE_CDROM?L"CD/DVD":
            type==DRIVE_RAMDISK?L"RAM Disk":L"Local Disk";
        std::wstring label;
        label.push_back((wchar_t)(L'A'+index));
        label+=L": (";
        label+=volume[0]?volume:kind;
        label+=L")";
        insertNavigationItem(thisPc,label,fs::path(root),true);
    }
    TreeView_Expand(g_sidebar,quick,TVE_EXPAND);
    TreeView_Expand(g_sidebar,thisPc,TVE_EXPAND);
    syncNavigationSelection();
}

static HRESULT loadShellThumbnail(const fs::path& path,HBITMAP& bitmap) {
    bitmap=nullptr;
    IShellItemImageFactory* factory=nullptr;
    HRESULT hr=SHCreateItemFromParsingName(path.c_str(),nullptr,IID_PPV_ARGS(&factory));
    if(SUCCEEDED(hr)) {
        SIZE size{96,96};
        hr=factory->GetImage(size,SIIGBF_RESIZETOFIT,&bitmap);
        factory->Release();
    }
    return hr;
}
static void requestThumbnail(const fs::path& path) {
    if(!g_thumbnailList) return;
    const std::wstring key=path.wstring();
    if(g_thumbnailCache.find(key)!=g_thumbnailCache.end() ||
       g_thumbnailPending.find(key)!=g_thumbnailPending.end() ||
       g_thumbnailFailed.find(key)!=g_thumbnailFailed.end()) return;
    g_thumbnailPending.insert(key);
    const uint64_t generation=g_thumbnailGeneration.load();
    const HWND target=g_main;
    try {
        std::thread([path,generation,target]() {
            auto result=std::make_unique<ThumbnailResult>();
            result->generation=generation;
            result->path=path;
            HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            if(SUCCEEDED(com)) {
                result->hr=loadShellThumbnail(path,result->bitmap);
                CoUninitialize();
            } else result->hr=com;
            if(g_thumbnailGeneration.load()!=generation) {
                if(result->bitmap) DeleteObject(result->bitmap);
                return;
            }
            ThumbnailResult* completed=result.release();
            if(!PostMessageW(target,WM_THUMBNAIL_COMPLETE,0,reinterpret_cast<LPARAM>(completed))) {
                if(completed->bitmap) DeleteObject(completed->bitmap);
                delete completed;
            }
        }).detach();
    } catch(const std::exception&) {
        g_thumbnailPending.erase(key);
        g_thumbnailFailed.insert(key);
    }
}
static void createThumbnailImageList(HWND owner) {
    g_thumbnailList=ImageList_Create(96,96,ILC_COLOR32,16,16);
    if(!g_thumbnailList) return;
    HDC screen=GetDC(owner);
    HDC memory=screen?CreateCompatibleDC(screen):nullptr;
    HBITMAP bitmap=screen?CreateCompatibleBitmap(screen,96,96):nullptr;
    if(bitmap && memory) {
        HGDIOBJ old=SelectObject(memory,bitmap);
        RECT rect{0,0,96,96};
        HBRUSH background=CreateSolidBrush(RGB(38,38,38));
        FillRect(memory,&rect,background);
        DeleteObject(background);
        HPEN pen=CreatePen(PS_SOLID,2,RGB(100,100,100));
        HGDIOBJ oldPen=SelectObject(memory,pen);
        Rectangle(memory,22,24,74,72);
        MoveToEx(memory,27,66,nullptr); LineTo(memory,43,49); LineTo(memory,54,60); LineTo(memory,62,53); LineTo(memory,70,64);
        SelectObject(memory,oldPen);
        DeleteObject(pen);
        SelectObject(memory,old);
        ImageList_Add(g_thumbnailList,bitmap,nullptr);
        DeleteObject(bitmap);
    }
    if(memory) DeleteDC(memory);
    if(screen) ReleaseDC(owner,screen);
}
static void setThumbnailView(bool enabled) {
    if(enabled && g_mode!=1) {
        statusText(L"Switch to Photos before enabling thumbnail view");
        return;
    }
    if(!g_list) return;
    g_thumbnailView=enabled;
    LONG_PTR style=GetWindowLongPtrW(g_list,GWL_STYLE);
    style&=~LVS_TYPEMASK;
    style|=enabled?LVS_ICON:LVS_REPORT;
    SetWindowLongPtrW(g_list,GWL_STYLE,style);
    ListView_SetImageList(g_list,enabled?g_thumbnailList:nullptr,LVSIL_NORMAL);
    if(enabled) ListView_SetIconSpacing(g_list,148,140);
    ListView_SetItemCountEx(g_list,(int)g_entries.size(),LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);
    if(!g_entries.empty()) ListView_RedrawItems(g_list,0,(int)g_entries.size()-1);
    if(g_activeTab>=0 && (size_t)g_activeTab<g_tabs.size())
        g_tabs[(size_t)g_activeTab].thumbnails=enabled;
    statusText(enabled?L"Photo thumbnails view":L"Details view");
}
static std::vector<fs::path> selectedPaths() {
    std::vector<fs::path> paths;
    if(!g_list) return paths;
    for(int index=ListView_GetNextItem(g_list,-1,LVNI_SELECTED);
        index>=0;
        index=ListView_GetNextItem(g_list,index,LVNI_SELECTED)) {
        if((size_t)index<g_entries.size()) paths.push_back(g_entries[(size_t)index].path);
    }
    return paths;
}
static void restoreSelectionByPath(const std::vector<fs::path>& paths,const fs::path& primary) {
    if(!g_list) return;
    std::unordered_set<std::wstring> selected;
    for(const auto& path:paths) selected.insert(path.wstring());
    ListView_SetItemState(g_list,-1,0,LVIS_SELECTED|LVIS_FOCUSED);

    int primaryIndex=-1;
    for(size_t i=0;i<g_entries.size();++i) {
        const std::wstring path=g_entries[i].path.wstring();
        if(selected.find(path)!=selected.end())
            ListView_SetItemState(g_list,(int)i,LVIS_SELECTED,LVIS_SELECTED);
        if(!primary.empty() && path==primary.wstring()) primaryIndex=(int)i;
    }

    // Restore focus after selection. The focused row can be independent of
    // the selected rows, as in standard Ctrl+Arrow navigation.
    if(primaryIndex>=0)
        ListView_SetItemState(g_list,primaryIndex,LVIS_FOCUSED,LVIS_FOCUSED);
}
static HGLOBAL buildDropFilesBlock(const std::vector<fs::path>& paths) {
    if(paths.empty()) return nullptr;
    size_t totalChars=1;
    std::vector<std::wstring> names;
    names.reserve(paths.size());
    for(const auto& path:paths) {
        names.push_back(path.wstring());
        totalChars+=names.back().size()+1;
    }
    const size_t bytes=sizeof(DROPFILES)+totalChars*sizeof(wchar_t);
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,bytes);
    if(!memory) return nullptr;
    auto* drop=reinterpret_cast<DROPFILES*>(GlobalLock(memory));
    if(!drop) { GlobalFree(memory); return nullptr; }
    drop->pFiles=sizeof(DROPFILES);
    drop->fWide=TRUE;
    wchar_t* output=reinterpret_cast<wchar_t*>(reinterpret_cast<BYTE*>(drop)+sizeof(DROPFILES));
    for(const auto& name:names) {
        memcpy(output,name.c_str(),(name.size()+1)*sizeof(wchar_t));
        output+=name.size()+1;
    }
    *output=L'\0';
    GlobalUnlock(memory);
    return memory;
}
static void copySelectedFiles(bool cut) {
    const auto paths=selectedPaths();
    if(paths.empty()) { statusText(L"Select one or more files or folders first"); return; }
    HGLOBAL drop=buildDropFilesBlock(paths);
    if(!drop) { statusText(L"Could not prepare file clipboard data"); return; }
    const UINT effectFormat=RegisterClipboardFormatW(L"Preferred DropEffect");
    HGLOBAL effect=GlobalAlloc(GMEM_MOVEABLE|GMEM_ZEROINIT,sizeof(DWORD));
    if(!effect) { GlobalFree(drop); statusText(L"Could not prepare clipboard operation"); return; }
    auto* effectValue=static_cast<DWORD*>(GlobalLock(effect));
    if(!effectValue) { GlobalFree(drop); GlobalFree(effect); statusText(L"Could not lock clipboard data"); return; }
    *effectValue=cut?DROPEFFECT_MOVE:DROPEFFECT_COPY;
    GlobalUnlock(effect);
    if(!OpenClipboard(g_main)) {
        GlobalFree(drop); GlobalFree(effect); statusText(L"Could not open clipboard"); return;
    }
    const bool dropSet=EmptyClipboard() && SetClipboardData(CF_HDROP,drop)!=nullptr;
    bool effectSet=false;
    if(dropSet && effectFormat) effectSet=SetClipboardData(effectFormat,effect)!=nullptr;
    CloseClipboard();
    if(!dropSet) { GlobalFree(drop); GlobalFree(effect); statusText(L"Could not copy selected items to clipboard"); return; }
    if(!effectSet) {
        GlobalFree(effect);
        if(cut) {
            statusText(L"Items were copied to the clipboard, but Windows could not mark them as cut. Paste will copy.");
            return;
        }
    }
    statusText((cut?L"Cut ":L"Copied ")+std::to_wstring(paths.size())+L" item(s)");
}
static bool readClipboardFiles(std::vector<fs::path>& paths,bool& move) {
    paths.clear(); move=false;
    if(!OpenClipboard(g_main)) return false;
    HDROP drop=reinterpret_cast<HDROP>(GetClipboardData(CF_HDROP));
    if(!drop) { CloseClipboard(); return false; }
    const UINT count=DragQueryFileW(drop,0xFFFFFFFF,nullptr,0);
    for(UINT i=0;i<count;i++) {
        const UINT length=DragQueryFileW(drop,i,nullptr,0);
        if(!length) continue;
        std::wstring value((size_t)length+1,L'\0');
        DragQueryFileW(drop,i,value.data(),length+1);
        value.resize(length);
        paths.emplace_back(value);
    }
    const UINT effectFormat=RegisterClipboardFormatW(L"Preferred DropEffect");
    if(effectFormat) {
        HANDLE effect=GetClipboardData(effectFormat);
        if(effect) {
            auto* value=static_cast<const DWORD*>(GlobalLock(effect));
            if(value) { move=(*value&DROPEFFECT_MOVE)!=0; GlobalUnlock(effect); }
        }
    }
    CloseClipboard();
    return !paths.empty();
}

static void updateTabLabel() {
    if(!g_tabsControl || g_activeTab<0 || (size_t)g_activeTab>=g_tabs.size()) return;
    std::wstring label=g_tabs[(size_t)g_activeTab].path.filename().wstring();
    if(label.empty()) label=g_tabs[(size_t)g_activeTab].path.root_name().wstring();
    if(label.empty()) label=L"Home";
    if(label.size()>24) label=label.substr(0,21)+L"...";
    TCITEMW item{}; item.mask=TCIF_TEXT; item.pszText=label.data();
    TabCtrl_SetItem(g_tabsControl,g_activeTab,&item);
}

static void setPlaybackControlsEnabled(bool enabled);
static void setPlaybackControlsVisible(bool visible);
static void stopPlayer() {
    ++g_playerGeneration;
    if(g_main) KillTimer(g_main,TIMER_PLAYBACK);
    if(g_player) {
        g_player->Stop(); g_player->ClearMediaItem(); g_player->Shutdown();
        g_player->Release(); g_player=nullptr;
    }
    g_videoPlaying=false; g_videoLoaded=false; g_userSeeking=false;
    g_videoDuration=0; g_videoPosition=0; g_videoRateIndex=2; g_videoMuted=false;
    g_playbackError.clear();
    if(g_speed) SendMessageW(g_speed,CB_SETCURSEL,2,0);
    setPlaybackControlsEnabled(false);
    setPlaybackControlsVisible(false);
}
static void stopSlideshow();
static void clearPreview(const std::wstring& text) {
    ++g_imageGeneration;
    g_imageLoading=false;
    stopPlayer();
    g_pixels.clear(); g_imageWidth=0; g_imageHeight=0; g_previewText=text;
    g_zoom=1.0; g_panX=0.0; g_panY=0.0;
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
}
static std::wstring readMetadataString(IWICMetadataQueryReader* reader,const wchar_t* query) {
    if(!reader) return L"";
    PROPVARIANT value; PropVariantInit(&value);
    std::wstring result;
    if(SUCCEEDED(reader->GetMetadataByName(query,&value))) {
        if(value.vt==VT_LPWSTR && value.pwszVal) result=value.pwszVal;
        else if(value.vt==VT_BSTR && value.bstrVal) result=value.bstrVal;
        else if(value.vt==VT_LPSTR && value.pszVal) {
            const int length=MultiByteToWideChar(CP_ACP,0,value.pszVal,-1,nullptr,0);
            if(length>1) {
                result.resize((size_t)length);
                const int written=MultiByteToWideChar(CP_ACP,0,value.pszVal,-1,result.data(),length);
                if(written>0) result.resize((size_t)(written-1));
                else result.clear();
            }
        }
    }
    PropVariantClear(&value);
    return result;
}
static std::wstring readFirstMetadataString(IWICMetadataQueryReader* reader,
                                             std::initializer_list<const wchar_t*> queries) {
    for(const wchar_t* query:queries) {
        std::wstring value=readMetadataString(reader,query);
        if(!value.empty()) return value;
    }
    return L"";
}
static std::wstring makeImageStatus(const fs::path& path,UINT width,UINT height,
                                    const std::wstring& camera,const std::wstring& dateTaken) {
    std::wstring status=path.filename().wstring()+L" | "+std::to_wstring(width)+L" x "+std::to_wstring(height);
    if(!camera.empty()) status+=L" | "+camera;
    if(!dateTaken.empty()) status+=L" | Taken "+dateTaken;
    return status;
}
static HRESULT decodeWicImage(const fs::path& path,std::vector<BYTE>& decoded,UINT& width,UINT& height,std::wstring& camera,std::wstring& dateTaken) {
    IWICImagingFactory* factory=nullptr;
    IWICBitmapDecoder* decoder=nullptr;
    IWICBitmapFrameDecode* frame=nullptr;
    IWICFormatConverter* converter=nullptr;
    IWICBitmapFlipRotator* rotator=nullptr;
    HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory));
    if(SUCCEEDED(hr)) hr=factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,
                                WICDecodeMetadataCacheOnLoad,&decoder);
    if(SUCCEEDED(hr)) hr=decoder->GetFrame(0,&frame);
    if(SUCCEEDED(hr)) hr=factory->CreateFormatConverter(&converter);
    if(SUCCEEDED(hr)) hr=converter->Initialize(frame,GUID_WICPixelFormat32bppBGRA,
                                WICBitmapDitherTypeNone,nullptr,0.0,WICBitmapPaletteTypeCustom);

    WICBitmapTransformOptions orientation=WICBitmapTransformRotate0;
    camera.clear(); dateTaken.clear();
    IWICMetadataQueryReader* metadata=nullptr;
    if(SUCCEEDED(hr) && SUCCEEDED(frame->GetMetadataQueryReader(&metadata)) && metadata) {
        PROPVARIANT value; PropVariantInit(&value);
        if(SUCCEEDED(metadata->GetMetadataByName(L"/app1/ifd/{ushort=274}",&value))) {
            unsigned int exif=0;
            if(value.vt==VT_UI2) exif=value.uiVal;
            else if(value.vt==VT_UI4) exif=value.ulVal;
            switch(exif) {
                case 2: orientation=WICBitmapTransformFlipHorizontal; break;
                case 3: orientation=WICBitmapTransformRotate180; break;
                case 4: orientation=WICBitmapTransformFlipVertical; break;
                case 5: orientation=(WICBitmapTransformOptions)(WICBitmapTransformRotate90|WICBitmapTransformFlipHorizontal); break;
                case 6: orientation=WICBitmapTransformRotate90; break;
                case 7: orientation=(WICBitmapTransformOptions)(WICBitmapTransformRotate270|WICBitmapTransformFlipHorizontal); break;
                case 8: orientation=WICBitmapTransformRotate270; break;
                default: break;
            }
        }
        PropVariantClear(&value);
        const std::wstring make=readFirstMetadataString(metadata,{L"/app1/ifd/{ushort=271}",L"/ifd/{ushort=271}"});
        const std::wstring model=readFirstMetadataString(metadata,{L"/app1/ifd/{ushort=272}",L"/ifd/{ushort=272}"});
        camera=model;
        if(camera.empty()) camera=make;
        else if(!make.empty() && lower(camera).find(lower(make))==std::wstring::npos) camera=make+L" "+camera;
        dateTaken=readFirstMetadataString(metadata,{
            L"/app1/ifd/exif/{ushort=36867}",L"/ifd/exif/{ushort=36867}",
            L"/app1/ifd/{ushort=306}",L"/ifd/{ushort=306}"});
        metadata->Release();
    }
    IWICBitmapSource* pixels=converter;
    if(SUCCEEDED(hr) && orientation!=WICBitmapTransformRotate0) {
        hr=factory->CreateBitmapFlipRotator(&rotator);
        if(SUCCEEDED(hr)) hr=rotator->Initialize(converter,orientation);
        if(SUCCEEDED(hr)) pixels=rotator;
    }
    if(SUCCEEDED(hr)) hr=pixels->GetSize(&width,&height);
    if(SUCCEEDED(hr) && (width==0||height==0||width>30000||height>30000||
                         (uint64_t)width*height*4>512ull*1024*1024)) hr=E_OUTOFMEMORY;
    if(SUCCEEDED(hr)) {
        try { decoded.resize((size_t)width*(size_t)height*4); }
        catch(const std::bad_alloc&) { hr=E_OUTOFMEMORY; }
    }
    if(SUCCEEDED(hr)) hr=pixels->CopyPixels(nullptr,width*4,(UINT)decoded.size(),decoded.data());
    if(rotator) rotator->Release();
    if(converter) converter->Release();
    if(frame) frame->Release();
    if(decoder) decoder->Release();
    if(factory) factory->Release();
    return hr;
}
static bool loadWicImage(const fs::path& path) {
    clearPreview(L"Loading image...");
    std::vector<BYTE> decoded; UINT width=0,height=0; std::wstring camera,dateTaken;
    HRESULT hr=decodeWicImage(path,decoded,width,height,camera,dateTaken);
    if(FAILED(hr)) {
        clearPreview(L"Could not decode this image. It may need a Windows codec.");
        statusText(L"Image preview failed. Double-click to open with another app.");
        return false;
    }
    g_pixels=std::move(decoded); g_imageWidth=width; g_imageHeight=height;
    g_zoom=1.0; g_panX=0.0; g_panY=0.0;
    g_previewText=path.filename().wstring();
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
    statusText(makeImageStatus(path,width,height,camera,dateTaken));
    return true;
}
static void loadWicImageAsync(const fs::path& path) {
    clearPreview(L"Loading image...");
    g_imageLoading=true;
    const uint64_t generation=++g_imageGeneration;
    const HWND target=g_main;
    try {
        std::thread([generation,path,target]() {
            auto result=std::make_unique<ImageResult>();
            result->generation=generation;
            result->path=path;
            HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
            if(SUCCEEDED(com)) {
                result->hr=decodeWicImage(path,result->pixels,result->width,result->height,result->camera,result->dateTaken);
                CoUninitialize();
            } else result->hr=com;
            if(g_imageGeneration.load()!=generation) return;
            ImageResult* completed=result.release();
            if(!PostMessageW(target,WM_IMAGE_COMPLETE,0,reinterpret_cast<LPARAM>(completed))) delete completed;
        }).detach();
    } catch(const std::exception&) {
        clearPreview(L"Could not start image decoder");
        statusText(L"Could not start background image decode");
    }
}
static void showSelection() {
    LRESULT index=selectedIndex();
    if(index<0||(size_t)index>=g_entries.size()) { clearPreview(L"Select a photo or video to preview"); return; }
    const ScanEntry& item=g_entries[(size_t)index];
    const fs::path path=item.path;
    if(item.isDirectory) { clearPreview(L"Folder"); return; }
    if(imageExt(path.extension().wstring())) { loadWicImageAsync(path); return; }
    if(videoExt(path.extension().wstring())) {
        clearPreview(L"Video selected. Double-click to play in this window.");
        statusText(path.filename().wstring()+L" | Double-click to play");
        return;
    }
    clearPreview(path.filename().wstring()+L"\nDouble-click to open");
}
static int findAdjacentPhotoIndex(int current,int direction) {
    if(direction==0 || current<0 || (size_t)current>=g_entries.size()) return -1;
    for(int index=current+direction;index>=0 && (size_t)index<g_entries.size();index+=direction) {
        const ScanEntry& item=g_entries[(size_t)index];
        if(!item.isDirectory && imageExt(item.path.extension().wstring())) return index;
    }
    return -1;
}
static void navigateAdjacentPhoto(int direction) {
    const int current=(int)selectedIndex();
    const int next=findAdjacentPhotoIndex(current,direction);
    if(next<0) {
        statusText(direction<0?L"No previous photo":L"No next photo");
        return;
    }
    ListView_SetItemState(g_list,-1,0,LVIS_SELECTED|LVIS_FOCUSED);
    ListView_SetItemState(g_list,next,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    ListView_EnsureVisible(g_list,next,FALSE);
    showSelection();
}
static bool includeFileByHiddenSetting(DWORD attributes,bool showHidden) {
    return showHidden || (attributes&FILE_ATTRIBUTE_HIDDEN)==0;
}
static void stopDirectoryWatch() {
    ++g_directoryWatchGeneration;
    if(g_directoryWatchStop) SetEvent(g_directoryWatchStop);
    if(g_directoryWatchThread.joinable()) g_directoryWatchThread.join();
    if(g_directoryWatchStop) CloseHandle(g_directoryWatchStop);
    g_directoryWatchStop=nullptr;
    g_directoryWatchPath.clear();
    if(g_main) KillTimer(g_main,TIMER_DIRECTORY_DEBOUNCE);
}
static void startDirectoryWatch(const fs::path& folder) {
    HANDLE stop=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    if(!stop) { statusText(L"Folder opened, but change monitoring could not start"); return; }
    const DWORD changes=FILE_NOTIFY_CHANGE_FILE_NAME|FILE_NOTIFY_CHANGE_DIR_NAME|
                        FILE_NOTIFY_CHANGE_SIZE|FILE_NOTIFY_CHANGE_LAST_WRITE|
                        FILE_NOTIFY_CHANGE_ATTRIBUTES;
    HANDLE change=FindFirstChangeNotificationW(folder.c_str(),FALSE,changes);
    if(change==INVALID_HANDLE_VALUE) {
        CloseHandle(stop);
        statusText(L"Folder opened, but change monitoring is unavailable");
        return;
    }
    g_directoryWatchStop=stop;
    g_directoryWatchPath=folder;
    const uint64_t generation=++g_directoryWatchGeneration;
    const HWND target=g_main;
    try {
        g_directoryWatchThread=std::thread([stop,change,generation,target]() {
            HANDLE waits[]={stop,change};
            for(;;) {
                const DWORD result=WaitForMultipleObjects(2,waits,FALSE,INFINITE);
                if(result==WAIT_OBJECT_0) break;
                if(result!=WAIT_OBJECT_0+1) break;
                if(target) PostMessageW(target,WM_DIRECTORY_CHANGED,(WPARAM)generation,0);
                if(!FindNextChangeNotification(change)) break;
            }
            FindCloseChangeNotification(change);
        });
    } catch(...) {
        FindCloseChangeNotification(change);
        CloseHandle(stop);
        g_directoryWatchStop=nullptr;
        g_directoryWatchPath.clear();
        statusText(L"Folder opened, but change monitoring could not start");
    }
}
static void refresh(fs::path p,bool captureSelection=true) {
    stopSlideshow();
    std::error_code ec;
    if(!fs::is_directory(p,ec)) { statusText(L"Folder unavailable or access denied"); return; }
    fs::path normalized=fs::weakly_canonical(p,ec);
    if(ec) normalized=p;
    const bool folderChanged=normalized!=g_current;
    stopDirectoryWatch();
    if(g_activeTab>=0 && (size_t)g_activeTab<g_tabs.size()) {
        TabState& tab=g_tabs[(size_t)g_activeTab];
        const bool filterChanged=tab.mode!=g_mode || tab.search!=g_searchText || tab.showHidden!=g_showHidden;
        if(captureSelection && !folderChanged && !filterChanged) {
            tab.selectedPaths=selectedPaths();
            const int focused=ListView_GetNextItem(g_list,-1,LVNI_FOCUSED);
            tab.focusedPath=(focused>=0 && (size_t)focused<g_entries.size())?g_entries[(size_t)focused].path:fs::path();
        }
        if(folderChanged || filterChanged) {
            tab.selectedPaths.clear();
            tab.focusedPath.clear();
        }
    }
    g_current=normalized;
    syncNavigationSelection();
    startDirectoryWatch(g_current);
    if(g_activeTab>=0 && (size_t)g_activeTab<g_tabs.size()) {
        TabState& tab=g_tabs[(size_t)g_activeTab];
        tab.path=g_current; tab.mode=g_mode; tab.search=g_searchText; tab.thumbnails=g_thumbnailView;
        tab.sortColumn=g_sortColumn; tab.sortAscending=g_sortAscending; tab.showHidden=g_showHidden;
        tab.backHistory=g_backHistory; tab.forwardHistory=g_forwardHistory;
        updateTabLabel();
    }
    updateBreadcrumbs();
    SetWindowTextW(g_address,g_current.c_str());
    ListView_SetItemCountEx(g_list,0,LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);
    g_entries.clear();
    clearPreview(L"Scanning folder...");
    const uint64_t generation=++g_scanGeneration;
    const fs::path folder=g_current;
    const int mode=g_mode;
    const std::wstring query=lower(g_searchText);
    const int sortColumn=g_sortColumn;
    const bool sortAscending=g_sortAscending;
    const bool showHidden=g_showHidden;
    const HWND target=g_main;
    statusText(L"Scanning folder...");
    try {
        std::thread([generation,folder,mode,query,sortColumn,sortAscending,showHidden,target]() {
            auto result=std::make_unique<ScanResult>();
            result->generation=generation;
            std::error_code error;
            for(fs::directory_iterator it(folder,fs::directory_options::skip_permission_denied,error),end;
                !error && it!=end;it.increment(error)) {
                if(g_scanGeneration.load()!=generation) return;
                const fs::path q=it->path();
                std::error_code itemError;
                const bool dir=it->is_directory(itemError);
                if(itemError) continue;
                const std::wstring ext=q.extension().wstring();
                if(!dir && mode==1 && !imageExt(ext)) continue;
                if(!dir && mode==2 && !videoExt(ext)) continue;
                ScanEntry entry;
                entry.path=q;
                entry.name=q.filename().wstring();
                entry.nameKey=lower(entry.name);
                if(!query.empty() && entry.nameKey.find(query)==std::wstring::npos) continue;
                entry.isDirectory=dir;
                entry.type=dir?L"File folder":(ext.empty()?L"File":lower(ext.substr(1))+L" file");
                WIN32_FILE_ATTRIBUTE_DATA attributes{};
                const bool haveAttributes=GetFileAttributesExW(q.c_str(),GetFileExInfoStandard,&attributes)!=FALSE;
                if(haveAttributes && !includeFileByHiddenSetting(attributes.dwFileAttributes,showHidden)) continue;
                if(haveAttributes) {
                    entry.modified=attributes.ftLastWriteTime;
                    entry.hasModified=true;
                    entry.modifiedText=formatModified(entry.modified);
                    if(!dir) {
                        entry.size=((uint64_t)attributes.nFileSizeHigh<<32)|attributes.nFileSizeLow;
                        entry.hasSize=true;
                        entry.sizeText=formatSize(entry.size);
                    }
                }
                result->entries.push_back(std::move(entry));
                if(result->entries.size()>=100000) { result->truncated=true; break; }
            }
            if(g_scanGeneration.load()!=generation) return;
            result->failed=bool(error);
            sortEntries(result->entries,sortColumn,sortAscending);
            ScanResult* completed=result.release();
            if(!PostMessageW(target,WM_SCAN_COMPLETE,0,reinterpret_cast<LPARAM>(completed))) delete completed;
        }).detach();
    } catch(const std::exception&) {
        statusText(L"Could not start background folder scan");
    }
}
class PlayerCallback final : public IMFPMediaPlayerCallback {
    volatile LONG refs=1;
    uint64_t generation;
public:
    explicit PlayerCallback(uint64_t value):generation(value) {}
    STDMETHODIMP QueryInterface(REFIID riid, void** out) override {
        if(!out) return E_POINTER;
        *out=nullptr;
        if(riid==IID_IUnknown || riid==__uuidof(IMFPMediaPlayerCallback)) {
            *out=static_cast<IMFPMediaPlayerCallback*>(this); AddRef(); return S_OK;
        }
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() override { return (ULONG)InterlockedIncrement(&refs); }
    STDMETHODIMP_(ULONG) Release() override {
        ULONG n=(ULONG)InterlockedDecrement(&refs); if(!n) delete this; return n;
    }
    void STDMETHODCALLTYPE OnMediaPlayerEvent(MFP_EVENT_HEADER* event) override {
        if(!event || !g_player || generation!=g_playerGeneration.load()) return;
        if(FAILED(event->hrEvent)) {
            if(g_main) PostMessageW(g_main,WM_PLAYER_FAILED,(WPARAM)generation,(LPARAM)event->hrEvent);
            return;
        }
        if(event->eEventType==MFP_EVENT_TYPE_MEDIAITEM_CREATED) {
            auto* created=reinterpret_cast<MFP_MEDIAITEM_CREATED_EVENT*>(event);
            if(!created->pMediaItem) {
                if(g_main) PostMessageW(g_main,WM_PLAYER_FAILED,(WPARAM)generation,(LPARAM)E_FAIL);
                return;
            }
            HRESULT hr=g_player->SetMediaItem(created->pMediaItem);
            if(FAILED(hr) && g_main)
                PostMessageW(g_main,WM_PLAYER_FAILED,(WPARAM)generation,(LPARAM)hr);
        } else if(event->eEventType==MFP_EVENT_TYPE_MEDIAITEM_SET) {
            HRESULT hr=g_player->Play();
            if(g_main) {
                if(SUCCEEDED(hr)) PostMessageW(g_main,WM_PLAYER_READY,(WPARAM)generation,0);
                else PostMessageW(g_main,WM_PLAYER_FAILED,(WPARAM)generation,(LPARAM)hr);
            }
        } else if(event->eEventType==MFP_EVENT_TYPE_PLAYBACK_ENDED) {
            if(g_main) PostMessageW(g_main,WM_PLAYER_ENDED,(WPARAM)generation,0);
        }
    }
};
static int runWicSelfTest(const fs::path& path) {
    if(!loadWicImage(path)) return 1;
    return (g_imageWidth>0 && g_imageHeight>0 && !g_pixels.empty()) ? 0 : 2;
}
static LRESULT CALLBACK asyncWicTestProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_IMAGE_COMPLETE) {
        std::unique_ptr<ImageResult> result(reinterpret_cast<ImageResult*>(b));
        int exitCode=(!result || result->generation!=g_imageGeneration.load() ||
                      FAILED(result->hr) || result->width!=32 || result->height!=24) ? 1 : 0;
        KillTimer(w,1);
        DestroyWindow(w);
        PostQuitMessage(exitCode);
        return 0;
    }
    if(m==WM_TIMER && a==1) {
        KillTimer(w,1);
        DestroyWindow(w);
        PostQuitMessage(3);
        return 0;
    }
    return DefWindowProcW(w,m,a,b);
}
static int runWicAsyncSelfTest(const fs::path& path) {
    WNDCLASSW wc{}; wc.hInstance=g_instance; wc.lpfnWndProc=asyncWicTestProc;
    wc.lpszClassName=L"WinHustWicAsyncSelfTest";
    RegisterClassW(&wc);
    HWND test=CreateWindowW(wc.lpszClassName,L"",WS_POPUP,0,0,16,16,nullptr,nullptr,g_instance,nullptr);
    if(!test) return 4;
    g_main=test;
    SetTimer(test,1,10000,nullptr);
    loadWicImageAsync(path);
    MSG msg{};
    while(GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    g_main=nullptr;
    return (int)msg.wParam;
}
static int runListViewSelfTest() {
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_LISTVIEW_CLASSES|ICC_TAB_CLASSES|ICC_BAR_CLASSES|ICC_TREEVIEW_CLASSES};
    if(!InitCommonControlsEx(&controls)) return 1;
    HWND parent=CreateWindowExW(0,L"STATIC",L"WinHust list test",WS_POPUP,0,0,64,64,nullptr,nullptr,g_instance,nullptr);
    if(!parent) return 2;
    HWND list=CreateWindowExW(0,WC_LISTVIEWW,L"",WS_CHILD|LVS_REPORT|LVS_OWNERDATA,0,0,64,64,parent,nullptr,g_instance,nullptr);
    if(!list) { DestroyWindow(parent); return 3; }
    const wchar_t* names[]={L"Name",L"Type",L"Size",L"Date modified"};
    for(int i=0;i<4;i++) {
        LVCOLUMNW column{}; column.mask=LVCF_TEXT|LVCF_WIDTH;
        column.pszText=const_cast<wchar_t*>(names[i]); column.cx=100;
        if(ListView_InsertColumn(list,i,&column)<0) { DestroyWindow(parent); return 4; }
    }
    ListView_SetItemCountEx(list,100000,LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);
    HWND tabs=CreateWindowExW(0,WC_TABCONTROLW,L"",WS_CHILD|TCS_TABS,0,0,64,24,parent,nullptr,g_instance,nullptr);
    TCITEMW tabItem{}; tabItem.mask=TCIF_TEXT; tabItem.pszText=const_cast<wchar_t*>(L"Test");
    bool tabOk=tabs && TabCtrl_InsertItem(tabs,0,&tabItem)>=0 && TabCtrl_InsertItem(tabs,1,&tabItem)>=0;
    const bool valid=ListView_GetItemCount(list)==100000 &&
        (GetWindowLongPtrW(list,GWL_STYLE)&LVS_OWNERDATA)!=0 &&
        Header_GetItemCount(ListView_GetHeader(list))==4 && tabOk && TabCtrl_GetItemCount(tabs)==2;
    DestroyWindow(parent);
    return valid?0:5;
}
static int runMfSelfTest() {
    HRESULT startup=MFStartup(MF_VERSION,MFSTARTUP_FULL);
    if(FAILED(startup)) return 1;
    HWND target=CreateWindowExW(0,L"STATIC",L"WinHust MF test",WS_POPUP,
                                0,0,16,16,nullptr,nullptr,g_instance,nullptr);
    if(!target) { MFShutdown(); return 2; }
    auto* callback=new(std::nothrow) PlayerCallback(g_playerGeneration.load());
    if(!callback) { DestroyWindow(target); MFShutdown(); return 3; }
    IMFPMediaPlayer* player=nullptr;
    HRESULT hr=MFPCreateMediaPlayer(nullptr,FALSE,MFP_OPTION_NONE,callback,target,&player);
    callback->Release();
    if(SUCCEEDED(hr) && player) {
        player->Shutdown();
        player->Release();
    }
    DestroyWindow(target);
    MFShutdown();
    return SUCCEEDED(hr) ? 0 : 4;
}
static double fitScale() {
    if(!g_preview || !g_imageWidth || !g_imageHeight) return 1.0;
    RECT rc{}; GetClientRect(g_preview,&rc);
    const int cw=max(1,rc.right-rc.left), ch=max(1,rc.bottom-rc.top);
    return min((double)cw/g_imageWidth,(double)ch/g_imageHeight);
}
static void zoomAt(double factor,int cx,int cy) {
    if(g_pixels.empty() || !g_imageWidth || !g_imageHeight || !g_preview) return;
    RECT rc{}; GetClientRect(g_preview,&rc);
    const double cw=max(1L,rc.right-rc.left), ch=max(1L,rc.bottom-rc.top);
    const double base=fitScale(), oldZoom=g_zoom, newZoom=max(0.1,min(12.0,oldZoom*factor));
    const double oldScale=base*oldZoom, newScale=base*newZoom;
    const double oldLeft=(cw-g_imageWidth*oldScale)/2.0+g_panX;
    const double oldTop=(ch-g_imageHeight*oldScale)/2.0+g_panY;
    const double imageX=(cx-oldLeft)/oldScale, imageY=(cy-oldTop)/oldScale;
    g_panX=cx-(cw-g_imageWidth*newScale)/2.0-imageX*newScale;
    g_panY=cy-(ch-g_imageHeight*newScale)/2.0-imageY*newScale;
    g_zoom=newZoom;
    InvalidateRect(g_preview,nullptr,TRUE);
}
static void zoomBy(double factor) {
    if(!g_preview) return;
    RECT rc{}; GetClientRect(g_preview,&rc);
    zoomAt(factor,(rc.right-rc.left)/2,(rc.bottom-rc.top)/2);
    statusText(L"Photo zoom: "+std::to_wstring((int)(g_zoom*100))+L"% of fit");
}
static void fitImage() {
    g_zoom=1.0; g_panX=0.0; g_panY=0.0;
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
    statusText(L"Fit image to window");
}
static void actualImageSize() {
    if(!g_imageWidth || !g_imageHeight) return;
    double base=fitScale();
    g_zoom=max(0.1,min(12.0,1.0/base));
    g_panX=0.0; g_panY=0.0;
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
    statusText(L"Image displayed at 100% scale");
}
static void rotateImageClockwise() {
    if(g_pixels.empty() || !g_imageWidth || !g_imageHeight) return;
    const UINT oldW=g_imageWidth, oldH=g_imageHeight;
    std::vector<BYTE> rotated((size_t)oldW*(size_t)oldH*4);
    for(UINT y=0;y<oldH;y++) for(UINT x=0;x<oldW;x++) {
        const size_t from=((size_t)y*oldW+x)*4;
        const UINT nx=oldH-1-y, ny=x;
        const size_t to=((size_t)ny*oldH+nx)*4;
        rotated[to]=g_pixels[from]; rotated[to+1]=g_pixels[from+1];
        rotated[to+2]=g_pixels[from+2]; rotated[to+3]=g_pixels[from+3];
    }
    g_pixels=std::move(rotated);
    g_imageWidth=oldH; g_imageHeight=oldW;
    g_zoom=1.0; g_panX=0.0; g_panY=0.0;
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
    statusText(L"Rotated photo 90 degrees clockwise");
}
static void rotateImageCounterclockwise() {
    if(g_pixels.empty() || !g_imageWidth || !g_imageHeight) return;
    const UINT oldW=g_imageWidth, oldH=g_imageHeight;
    std::vector<BYTE> rotated((size_t)oldW*(size_t)oldH*4);
    for(UINT y=0;y<oldH;y++) for(UINT x=0;x<oldW;x++) {
        const size_t from=((size_t)y*oldW+x)*4;
        const UINT nx=y, ny=oldW-1-x;
        const size_t to=((size_t)ny*oldH+nx)*4;
        rotated[to]=g_pixels[from]; rotated[to+1]=g_pixels[from+1];
        rotated[to+2]=g_pixels[from+2]; rotated[to+3]=g_pixels[from+3];
    }
    g_pixels=std::move(rotated);
    g_imageWidth=oldH; g_imageHeight=oldW;
    g_zoom=1.0; g_panX=0.0; g_panY=0.0;
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
    statusText(L"Rotated photo 90 degrees counterclockwise");
}
static void stopSlideshow() {
    if(g_main) KillTimer(g_main,TIMER_SLIDESHOW);
    g_slideshow=false;
}
static void slideshowTick() {
    if(!g_slideshow || g_imageLoading || g_entries.empty()) return;
    LRESULT selected=selectedIndex();
    const int count=(int)g_entries.size();
    const int start=selected<0?-1:(int)selected;
    for(int step=1;step<=count;step++) {
        const int index=(start+step+count)%count;
        const ScanEntry& item=g_entries[(size_t)index];
        if(!item.isDirectory && imageExt(item.path.extension().wstring())) {
            ListView_SetItemState(g_list,index,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
            ListView_EnsureVisible(g_list,index,FALSE);
            showSelection();
            statusText(L"Slideshow | "+item.path.filename().wstring());
            return;
        }
    }
    stopSlideshow();
    statusText(L"No photos available for slideshow");
}
static void startSlideshow() {
    if(g_mode!=1 || g_entries.empty()) {
        statusText(L"Switch to Photos and open a folder containing images first");
        return;
    }
    if(!SetTimer(g_main,TIMER_SLIDESHOW,4000,nullptr)) {
        statusText(L"Could not start slideshow timer");
        return;
    }
    g_slideshow=true;
    statusText(L"Slideshow started | 4 second interval");
    if(selectedIndex()<0) slideshowTick();
}
static void toggleSlideshow() {
    if(g_slideshow) { stopSlideshow(); statusText(L"Slideshow stopped"); }
    else startSlideshow();
}
static void populateSpeedCombo(HWND combo) {
    if(!combo) return;
    for(int i=0;i<g_videoRateCount;i++) SendMessageW(combo,CB_ADDSTRING,0,(LPARAM)g_videoRateLabels[i]);
    SendMessageW(combo,CB_SETCURSEL,2,0);
}
static void setPlaybackControlsEnabled(bool enabled) {
    if(g_seek) EnableWindow(g_seek,enabled);
    if(g_playPause) EnableWindow(g_playPause,enabled);
    if(g_stop) EnableWindow(g_stop,enabled);
    if(g_volume) EnableWindow(g_volume,enabled);
    if(g_speed) EnableWindow(g_speed,enabled);
}
static void setPlaybackControlsVisible(bool visible) {
    const int command=visible?SW_SHOW:SW_HIDE;
    if(g_seek) ShowWindow(g_seek,command);
    if(g_playPause) ShowWindow(g_playPause,command);
    if(g_stop) ShowWindow(g_stop,command);
    if(g_volume) ShowWindow(g_volume,command);
    if(g_speed) ShowWindow(g_speed,command);
}
static std::wstring formatPlaybackTime(MFTIME value) {
    uint64_t seconds=(uint64_t)max((MFTIME)0,value)/10000000ull;
    uint64_t hours=seconds/3600,minutes=(seconds/60)%60,secs=seconds%60;
    wchar_t buffer[48]{};
    if(hours) swprintf_s(buffer,L"%llu:%02llu:%02llu",hours,minutes,secs);
    else swprintf_s(buffer,L"%02llu:%02llu",minutes,secs);
    return buffer;
}
static void updatePlaybackControls() {
    if(!g_player || !g_videoLoaded) return;
    MFTIME duration=0,position=0;
    PROPVARIANT durationValue; PropVariantInit(&durationValue);
    if(SUCCEEDED(g_player->GetDuration(MFP_POSITIONTYPE_100NS,&durationValue))) {
        if(durationValue.vt==VT_I8) duration=durationValue.hVal.QuadPart;
        else if(durationValue.vt==VT_UI8) duration=(MFTIME)durationValue.uhVal.QuadPart;
        if(duration>0) g_videoDuration=duration;
    }
    PropVariantClear(&durationValue);
    PROPVARIANT positionValue; PropVariantInit(&positionValue);
    if(SUCCEEDED(g_player->GetPosition(MFP_POSITIONTYPE_100NS,&positionValue))) {
        if(positionValue.vt==VT_I8) position=positionValue.hVal.QuadPart;
        else if(positionValue.vt==VT_UI8) position=(MFTIME)positionValue.uhVal.QuadPart;
        g_videoPosition=position;
    }
    PropVariantClear(&positionValue);
    if(g_seek && g_videoDuration>0 && !g_userSeeking) {
        int slider=(int)max((MFTIME)0,min((MFTIME)1000,(g_videoPosition*1000)/g_videoDuration));
        SendMessageW(g_seek,TBM_SETPOS,TRUE,slider);
    }
    if(g_volume) {
        float volume=1.0f;
        if(SUCCEEDED(g_player->GetVolume(&volume)))
            SendMessageW(g_volume,TBM_SETPOS,TRUE,(LPARAM)(int)(max(0.0f,min(1.0f,volume))*100.0f));
    }
    if(g_playPause) SetWindowTextW(g_playPause,g_videoPlaying?L"Pause":L"Play");
    if(g_speed) SendMessageW(g_speed,CB_SETCURSEL,g_videoRateIndex,0);
    BOOL muted=FALSE;
    if(SUCCEEDED(g_player->GetMute(&muted))) g_videoMuted=muted!=FALSE;
    std::wstring status=g_previewText+L" | "+formatPlaybackTime(g_videoPosition)+L" / "+formatPlaybackTime(g_videoDuration)+L" | "+g_videoRateLabels[g_videoRateIndex]+(g_videoMuted?L" | Muted":L" | Audio on");
    if(!g_playbackError.empty()) status+=L" | "+g_playbackError;
    statusText(status);
}
static void toggleVideoMute() {
    if(!g_player || !g_videoLoaded) return;
    const BOOL nextMuted=g_videoMuted?FALSE:TRUE;
    HRESULT hr=g_player->SetMute(nextMuted);
    if(SUCCEEDED(hr)) {
        g_videoMuted=nextMuted!=FALSE;
        g_playbackError.clear();
    } else {
        g_playbackError=L"Could not change the video mute state";
    }
    updatePlaybackControls();
}
static void updateHiddenMenuCheck() {
    if(g_viewMenu)
        CheckMenuItem(g_viewMenu,CMD_SHOW_HIDDEN,MF_BYCOMMAND|(g_showHidden?MF_CHECKED:MF_UNCHECKED));
}
static void toggleHiddenItems() {
    g_showHidden=!g_showHidden;
    updateHiddenMenuCheck();
    refresh(g_current);
}
static void toggleVideoLoop() {
    g_videoLoop=!g_videoLoop;
    if(g_playbackMenu)
        CheckMenuItem(g_playbackMenu,CMD_LOOP,MF_BYCOMMAND|(g_videoLoop?MF_CHECKED:MF_UNCHECKED));
    statusText(g_videoLoop?L"Loop playback enabled":L"Loop playback disabled");
}
static void seekVideoTo(int sliderPosition) {
    if(!g_player || !g_videoLoaded || g_videoDuration<=0) return;
    sliderPosition=max(0,min(1000,sliderPosition));
    MFTIME target=(g_videoDuration*sliderPosition)/1000;
    PROPVARIANT position; PropVariantInit(&position);
    position.vt=VT_I8; position.hVal.QuadPart=target;
    HRESULT hr=g_player->SetPosition(MFP_POSITIONTYPE_100NS,&position);
    PropVariantClear(&position);
    if(SUCCEEDED(hr)) { g_videoPosition=target; g_playbackError.clear(); }
    else g_playbackError=L"Could not seek to that position";
    updatePlaybackControls();
}
static void setVideoRate(int index) {
    if(index<0 || index>=g_videoRateCount || !g_player || !g_videoLoaded) return;
    HRESULT hr=g_player->SetRate(g_videoRates[index]);
    if(SUCCEEDED(hr)) {
        g_videoRateIndex=index;
        g_playbackError.clear();
        if(g_speed) SendMessageW(g_speed,CB_SETCURSEL,index,0);
    } else {
        g_playbackError=L"This video does not support the selected playback speed";
        if(g_speed) SendMessageW(g_speed,CB_SETCURSEL,g_videoRateIndex,0);
    }
    updatePlaybackControls();
}
static void seekVideoRelative(int seconds) {
    if(!g_player || !g_videoLoaded || g_videoDuration<=0) return;
    MFTIME position=0;
    PROPVARIANT current; PropVariantInit(&current);
    if(SUCCEEDED(g_player->GetPosition(MFP_POSITIONTYPE_100NS,&current))) {
        if(current.vt==VT_I8) position=current.hVal.QuadPart;
        else if(current.vt==VT_UI8) position=(MFTIME)current.uhVal.QuadPart;
    } else position=g_videoPosition;
    PropVariantClear(&current);
    const MFTIME target=max((MFTIME)0,min(g_videoDuration,position+(MFTIME)seconds*10000000));
    int slider=(int)((target*1000)/g_videoDuration);
    seekVideoTo(slider);
}
static void adjustVideoVolume(int delta) {
    if(!g_player || !g_videoLoaded) return;
    float volume=1.0f;
    if(FAILED(g_player->GetVolume(&volume))) {
        g_playbackError=L"Could not read the current volume";
        updatePlaybackControls();
        return;
    }
    volume=max(0.0f,min(1.0f,volume+(float)delta/100.0f));
    if(SUCCEEDED(g_player->SetVolume(volume))) g_playbackError.clear();
    else g_playbackError=L"Could not change the volume";
    updatePlaybackControls();
}
static void toggleVideoPlayback() {
    if(!g_player || !g_videoLoaded) { statusText(L"Video is still loading or no video is open"); return; }
    HRESULT hr=g_videoPlaying?g_player->Pause():g_player->Play();
    if(SUCCEEDED(hr)) { g_videoPlaying=!g_videoPlaying; g_playbackError.clear(); }
    else g_playbackError=L"Playback command failed";
    updatePlaybackControls();
}
static void stopVideoPlayback() {
    if(!g_player || !g_videoLoaded) return;
    if(SUCCEEDED(g_player->Stop())) { g_videoPlaying=false; g_playbackError.clear(); }
    else g_playbackError=L"Could not stop playback";
    updatePlaybackControls();
}
static bool playVideo(const fs::path& path) {
    clearPreview(L"Opening video...");
    if(!g_mfReady) { statusText(L"Media Foundation could not initialize on this PC."); return false; }
    const uint64_t generation=g_playerGeneration.load();
    auto* callback=new(std::nothrow) PlayerCallback(generation);
    if(!callback) return false;
    HRESULT hr=MFPCreateMediaPlayer(nullptr,FALSE,MFP_OPTION_NONE,callback,g_preview,&g_player);
    callback->Release();
    if(FAILED(hr)) { g_player=nullptr; statusText(L"Could not create the Windows media player."); return false; }
    g_previewText=path.filename().wstring();
    g_videoLoaded=false; g_videoPlaying=false; g_videoRateIndex=2; g_playbackError.clear();
    if(g_speed) SendMessageW(g_speed,CB_SETCURSEL,2,0);
    setPlaybackControlsEnabled(false);
    setPlaybackControlsVisible(true);
    hr=g_player->CreateMediaItemFromURL(path.c_str(),FALSE,0,nullptr);
    if(FAILED(hr)) {
        statusText(L"Windows Media Foundation could not open this video. Try another codec.");
        stopPlayer();
        return false;
    }
    statusText(L"Opening video with Windows Media Foundation...");
    InvalidateRect(g_preview,nullptr,TRUE);
    return true;
}
static void navigateTo(const fs::path& requested) {
    std::error_code ec;
    fs::path target=fs::weakly_canonical(requested,ec);
    if(ec) target=requested;
    ec.clear();
    if(!fs::is_directory(target,ec) || ec) {
        statusText(L"Folder is unavailable or access denied");
        syncNavigationSelection();
        return;
    }
    if(!g_current.empty() && target!=g_current) {
        g_backHistory.push_back(g_current);
        if(g_backHistory.size()>128) g_backHistory.erase(g_backHistory.begin());
        g_forwardHistory.clear();
    }
    refresh(target);
}
static void navigateBack() {
    if(g_backHistory.empty()) { statusText(L"No previous folder"); return; }
    const fs::path target=g_backHistory.back();
    std::error_code ec;
    if(!fs::is_directory(target,ec) || ec) {
        statusText(L"Previous folder is unavailable");
        return;
    }
    g_forwardHistory.push_back(g_current);
    g_backHistory.pop_back();
    refresh(target);
}
static void navigateForward() {
    if(g_forwardHistory.empty()) { statusText(L"No next folder"); return; }
    const fs::path target=g_forwardHistory.back();
    std::error_code ec;
    if(!fs::is_directory(target,ec) || ec) {
        statusText(L"Next folder is unavailable");
        return;
    }
    g_backHistory.push_back(g_current);
    g_forwardHistory.pop_back();
    refresh(target);
}
static void saveActiveTab() {
    if(g_activeTab<0 || (size_t)g_activeTab>=g_tabs.size()) return;
    TabState& tab=g_tabs[(size_t)g_activeTab];
    tab.path=g_current; tab.mode=g_mode; tab.search=g_searchText; tab.thumbnails=g_thumbnailView;
    tab.sortColumn=g_sortColumn; tab.sortAscending=g_sortAscending; tab.showHidden=g_showHidden;
    tab.selectedPaths=selectedPaths();
    const int focused=ListView_GetNextItem(g_list,-1,LVNI_FOCUSED);
    tab.focusedPath=(focused>=0 && (size_t)focused<g_entries.size())?g_entries[(size_t)focused].path:fs::path();
    tab.backHistory=g_backHistory; tab.forwardHistory=g_forwardHistory;
}
static void restoreTab(int index) {
    if(index<0 || (size_t)index>=g_tabs.size()) return;
    g_activeTab=index;
    if(g_tabsControl) TabCtrl_SetCurSel(g_tabsControl,index);
    TabState& tab=g_tabs[(size_t)index];
    g_current=tab.path;
    g_mode=tab.mode;
    g_searchText=tab.search;
    g_sortColumn=tab.sortColumn;
    g_sortAscending=tab.sortAscending;
    updateSortHeader();
    g_showHidden=tab.showHidden;
    updateHiddenMenuCheck();
    setThumbnailView(tab.thumbnails);
    g_backHistory=tab.backHistory;
    g_forwardHistory=tab.forwardHistory;
    if(g_search) {
        g_restoringTab=true;
        SetWindowTextW(g_search,g_searchText.c_str());
        g_restoringTab=false;
    }
    refresh(g_current,false);
}
static void switchTab(int index) {
    if(index<0 || (size_t)index>=g_tabs.size() || index==g_activeTab) return;
    saveActiveTab();
    restoreTab(index);
}
static int adjacentTabIndex(int current,int count,int direction) {
    if(count<=0 || current<0 || current>=count) return -1;
    const int step=direction<0?-1:1;
    return (current+step+count)%count;
}
static void createTab() {
    saveActiveTab();
    TabState tab; tab.path=g_current; tab.mode=0; tab.search=L"";
    tab.sortColumn=g_sortColumn; tab.sortAscending=g_sortAscending; tab.showHidden=g_showHidden;
    g_tabs.push_back(std::move(tab));
    const int index=(int)g_tabs.size()-1;
    std::wstring label=g_tabs[(size_t)index].path.filename().wstring();
    if(label.empty()) label=g_tabs[(size_t)index].path.root_name().wstring();
    if(label.empty()) label=L"Home";
    TCITEMW item{}; item.mask=TCIF_TEXT; item.pszText=label.data();
    if(TabCtrl_InsertItem(g_tabsControl,index,&item)<0) {
        g_tabs.pop_back();
        statusText(L"Could not create a new tab");
        return;
    }
    TabCtrl_SetCurSel(g_tabsControl,index);
    restoreTab(index);
}
static void closeTab() {
    if(g_tabs.size()<=1) { statusText(L"WinHust must keep at least one tab open"); return; }
    saveActiveTab();
    const int closing=g_activeTab;
    TabCtrl_DeleteItem(g_tabsControl,closing);
    g_tabs.erase(g_tabs.begin()+closing);
    const int next=min(closing,(int)g_tabs.size()-1);
    TabCtrl_SetCurSel(g_tabsControl,next);
    restoreTab(next);
}
static void openSelected();
static void recycleSelected();
static void createNewFolder();
static void renameSelected();
static void showProperties();
static void openWithSelected();
static void copySelectedFiles(bool cut);
static void pasteFiles();
static bool handleShortcut(WPARAM key) {
    const bool control=(GetKeyState(VK_CONTROL)&0x8000)!=0;
    const bool shift=(GetKeyState(VK_SHIFT)&0x8000)!=0;
    const bool alt=(GetKeyState(VK_MENU)&0x8000)!=0;
    if(key=='T' && control) { createTab(); return true; }
    if(control && (key==VK_TAB || key==VK_PRIOR || key==VK_NEXT)) {
        const int direction=(key==VK_PRIOR || (key==VK_TAB && shift))?-1:1;
        const int next=adjacentTabIndex(g_activeTab,(int)g_tabs.size(),direction);
        if(next>=0) switchTab(next);
        return true;
    }
    if(key=='H' && control) { toggleHiddenItems(); return true; }
    if(key=='W' && control) { closeTab(); return true; }
    if(key=='A' && control) { ListView_SetItemState(g_list,-1,LVIS_SELECTED,LVIS_SELECTED); return true; }
    if(key=='C' && control) { copySelectedFiles(false); return true; }
    if(key=='X' && control) { copySelectedFiles(true); return true; }
    if(key=='V' && control) { pasteFiles(); return true; }
    if(key=='L' && control) { SetFocus(g_address); SendMessageW(g_address,EM_SETSEL,0,-1); return true; }
    if(key=='F' && control) { SetFocus(g_search); SendMessageW(g_search,EM_SETSEL,0,-1); return true; }
    if(key=='1' && control) { g_mode=0; if(g_thumbnailView) setThumbnailView(false); refresh(g_current); return true; }
    if(key=='2' && control) { g_mode=1; refresh(g_current); return true; }
    if(key=='3' && control) { g_mode=2; if(g_thumbnailView) setThumbnailView(false); refresh(g_current); return true; }
    if(key=='N' && control && shift) { createNewFolder(); return true; }
    if(key==VK_F2) { renameSelected(); return true; }
    if(key==VK_F5) { refresh(g_current); return true; }
    if(key==VK_F6) { toggleSlideshow(); return true; }
    if(key==VK_BACK) { auto parent=g_current.parent_path(); if(!parent.empty()) navigateTo(parent); return true; }
    if(key==VK_LEFT && alt) { navigateBack(); return true; }
    if(key==VK_RIGHT && alt) { navigateForward(); return true; }
    if(key==VK_DELETE) { recycleSelected(); return true; }
    if(key==VK_RETURN && alt) { showProperties(); return true; }
    if(key==VK_RETURN) { openSelected(); return true; }
    if(key==VK_SPACE) { toggleVideoPlayback(); return true; }
    if(key==VK_ESCAPE) { stopVideoPlayback(); return true; }
    if(key=='M') { toggleVideoMute(); return true; }
    if(key=='L' && !(GetKeyState(VK_CONTROL)&0x8000)) { toggleVideoLoop(); return true; }
    if(key=='R' && shift) { rotateImageCounterclockwise(); return true; }
    if(key=='R') { rotateImageClockwise(); return true; }
    if(key=='+' || key==VK_ADD) { zoomBy(1.25); return true; }
    if(key=='-' || key==VK_SUBTRACT) { zoomBy(0.8); return true; }
    if(key=='0') { fitImage(); return true; }
    if(key=='1') { actualImageSize(); return true; }
    return false;
}
static LRESULT CALLBACK listProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_KEYDOWN && handleShortcut(a)) return 0;
    if(m==WM_CONTEXTMENU) {
        POINT pt{getX(b),getY(b)};
        if(pt.x==-1 && pt.y==-1) GetCursorPos(&pt);
        POINT local=pt; ScreenToClient(w,&local);
        LVHITTESTINFO hitInfo{}; hitInfo.pt=local;
        int hit=ListView_HitTest(w,&hitInfo);
        if(hit>=0) {
            if(!(ListView_GetItemState(w,hit,LVIS_SELECTED)&LVIS_SELECTED)) {
                ListView_SetItemState(w,-1,0,LVIS_SELECTED);
                ListView_SetItemState(w,hit,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
            }
            showSelection();
        }
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,ID_OPEN,L"Open");
        AppendMenuW(menu,MF_STRING,CMD_OPEN_WITH,L"Open with...");
        AppendMenuW(menu,MF_STRING,CMD_RENAME,L"Rename\tF2");
        AppendMenuW(menu,MF_STRING,CMD_CUT,L"Cut\tCtrl+X");
        AppendMenuW(menu,MF_STRING,CMD_COPY_FILES,L"Copy files\tCtrl+C");
        AppendMenuW(menu,MF_STRING,CMD_PASTE,L"Paste\tCtrl+V");
        AppendMenuW(menu,MF_STRING,CMD_NEW_FOLDER,L"New folder");
        AppendMenuW(menu,MF_STRING,CMD_COPY_TO,L"Copy to...");
        AppendMenuW(menu,MF_STRING,CMD_MOVE_TO,L"Move to...");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,ID_COPY,L"Copy path");
        AppendMenuW(menu,MF_STRING,CMD_PROPERTIES,L"Properties\tAlt+Enter");
        AppendMenuW(menu,MF_SEPARATOR,0,nullptr);
        AppendMenuW(menu,MF_STRING,ID_DELETE,L"Move to Recycle Bin");
        TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_LEFTALIGN,pt.x,pt.y,0,g_main,nullptr);
        DestroyMenu(menu);
        return 0;
    }
    return g_oldListProc?CallWindowProcW(g_oldListProc,w,m,a,b):DefWindowProcW(w,m,a,b);
}
static void openSelected() {
    LRESULT index=selectedIndex();
    if(index<0||(size_t)index>=g_entries.size()) return;
    const fs::path path=g_entries[(size_t)index].path;
    std::error_code ec;
    if(fs::is_directory(path,ec)) navigateTo(path);
    else if(videoExt(path.extension().wstring())) playVideo(path);
    else ShellExecuteW(g_main,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
}
static bool resolvePropertiesTarget(const std::vector<fs::path>& paths,const fs::path& current,
                                    fs::path& target,std::wstring& error) {
    if(paths.size()>1) {
        error=L"Select one item to view its properties";
        return false;
    }
    target=paths.empty()?current:paths.front();
    if(target.empty()) {
        error=L"There is no folder to show properties for";
        return false;
    }
    error.clear();
    return true;
}
static void showProperties() {
    fs::path target;
    std::wstring error;
    if(!resolvePropertiesTarget(selectedPaths(),g_current,target,error)) {
        statusText(error);
        return;
    }

    SHELLEXECUTEINFOW execute{};
    execute.cbSize=sizeof(execute);
    execute.fMask=SEE_MASK_INVOKEIDLIST|SEE_MASK_FLAG_NO_UI;
    execute.hwnd=g_main;
    execute.lpVerb=L"properties";
    execute.lpFile=target.c_str();
    execute.nShow=SW_SHOWNORMAL;
    if(!ShellExecuteExW(&execute)) {
        const DWORD code=GetLastError();
        statusText(L"Could not open properties (Windows error "+std::to_wstring(code)+L")");
        return;
    }
    statusText(L"Opened properties for "+target.wstring());
}
static void openWithSelected() {
    const auto paths=selectedPaths();
    if(paths.size()!=1) {
        statusText(L"Select one file to choose an application");
        return;
    }
    std::error_code ec;
    if(fs::is_directory(paths.front(),ec)) {
        statusText(L"Open with is available for files, not folders");
        return;
    }
    HINSTANCE result=ShellExecuteW(g_main,L"openas",paths.front().c_str(),nullptr,nullptr,SW_SHOWNORMAL);
    if((INT_PTR)result<=32)
        statusText(L"Windows could not open the Open With dialog");
}
static void recycleSelected() {
    const auto paths=selectedPaths();
    if(paths.empty()) return;
    std::wstring prompt=L"Move "+std::to_wstring(paths.size())+L" selected item(s) to the Recycle Bin?";
    if(paths.size()==1) prompt+=L"\n\n"+paths.front().filename().wstring();
    else {
        prompt+=L"\n\n";
        for(size_t i=0;i<min((size_t)4,paths.size());++i) prompt+=paths[i].filename().wstring()+L"\n";
        if(paths.size()>4) prompt+=L"...";
    }
    if(MessageBoxW(g_main,prompt.c_str(),L"WinHust",MB_YESNO|MB_ICONWARNING)!=IDYES) return;
    std::wstring from;
    for(const auto& path:paths) { from+=path.wstring(); from.push_back(L'\0'); }
    from.push_back(L'\0');
    SHFILEOPSTRUCTW op{}; op.hwnd=g_main; op.wFunc=FO_DELETE; op.pFrom=from.c_str();
    op.fFlags=FOF_ALLOWUNDO|FOF_NOCONFIRMATION|FOF_NOERRORUI|FOF_SILENT;
    int result=SHFileOperationW(&op);
    if(result!=0||op.fAnyOperationsAborted) statusText(L"Delete failed or was cancelled.");
    else { statusText(std::to_wstring(paths.size())+L" item(s) moved to Recycle Bin"); refresh(g_current); }
}
static void copySelectedPath() {
    const auto paths=selectedPaths();
    if(paths.empty()) return;
    std::wstring value;
    for(size_t i=0;i<paths.size();++i) {
        if(i) value+=L"\r\n";
        value+=paths[i].wstring();
    }
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,(value.size()+1)*sizeof(wchar_t));
    if(!memory) { statusText(L"Could not allocate clipboard memory"); return; }
    void* data=GlobalLock(memory);
    if(!data) { GlobalFree(memory); statusText(L"Could not lock clipboard memory"); return; }
    memcpy(data,value.c_str(),(value.size()+1)*sizeof(wchar_t));
    GlobalUnlock(memory);
    if(!OpenClipboard(g_main)) { GlobalFree(memory); statusText(L"Could not open clipboard"); return; }
    const bool copied=EmptyClipboard() && SetClipboardData(CF_UNICODETEXT,memory)!=nullptr;
    CloseClipboard();
    if(!copied) { GlobalFree(memory); statusText(L"Could not copy selected paths"); return; }
    statusText(std::to_wstring(paths.size())+L" path(s) copied to clipboard");
}
struct PromptState { std::wstring title, label, value; bool accepted=false; HWND edit=nullptr; };
static constexpr int PROMPT_OK=1, PROMPT_CANCEL=2;
static LRESULT CALLBACK promptProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_NCCREATE) {
        auto* create=reinterpret_cast<CREATESTRUCTW*>(b);
        SetWindowLongPtrW(w,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return TRUE;
    }
    auto* state=reinterpret_cast<PromptState*>(GetWindowLongPtrW(w,GWLP_USERDATA));
    switch(m) {
        case WM_CREATE:
            if(state) {
                CreateWindowW(L"STATIC",state->label.c_str(),WS_CHILD|WS_VISIBLE,16,14,390,22,w,nullptr,g_instance,nullptr);
                state->edit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",state->value.c_str(),
                    WS_CHILD|WS_VISIBLE|WS_TABSTOP|ES_AUTOHSCROLL,16,42,390,28,w,controlId(10),g_instance,nullptr);
                CreateWindowW(L"BUTTON",L"OK",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_DEFPUSHBUTTON,
                    244,86,76,28,w,controlId(PROMPT_OK),g_instance,nullptr);
                CreateWindowW(L"BUTTON",L"Cancel",WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_PUSHBUTTON,
                    330,86,76,28,w,controlId(PROMPT_CANCEL),g_instance,nullptr);
                SetFocus(state->edit);
            }
            return 0;
        case WM_COMMAND:
            if(LOWORD(a)==PROMPT_OK && state) {
                int n=GetWindowTextLengthW(state->edit);
                state->value.assign((size_t)n+1,L'\0');
                GetWindowTextW(state->edit,state->value.data(),n+1);
                state->value.resize(n);
                state->accepted=true;
                DestroyWindow(w);
                return 0;
            }
            if(LOWORD(a)==PROMPT_CANCEL) { DestroyWindow(w); return 0; }
            break;
        case WM_CLOSE: DestroyWindow(w); return 0;
        case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: {
            HDC dc=(HDC)a;
            SetTextColor(dc,RGB(238,238,238)); SetBkColor(dc,RGB(30,30,30));
            static HBRUSH brush=CreateSolidBrush(RGB(30,30,30));
            return (LRESULT)brush;
        }
    }
    return DefWindowProcW(w,m,a,b);
}
static bool promptText(const std::wstring& title,const std::wstring& label,
                       const std::wstring& initial,std::wstring& value) {
    if(!g_promptClassReady) {
        WNDCLASSW wc{}; wc.hInstance=g_instance; wc.lpfnWndProc=promptProc;
        wc.lpszClassName=L"WinHustPromptDialog"; wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
        wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
        if(!RegisterClassW(&wc) && GetLastError()!=ERROR_CLASS_ALREADY_EXISTS) return false;
        g_promptClassReady=true;
    }
    PromptState state; state.title=title; state.label=label; state.value=initial;
    RECT owner{}; GetWindowRect(g_main,&owner);
    const int x=owner.left+max(0,((owner.right-owner.left)-440)/2);
    const int y=owner.top+max(0,((owner.bottom-owner.top)-150)/2);
    EnableWindow(g_main,FALSE);
    HWND dialog=CreateWindowExW(WS_EX_DLGMODALFRAME|WS_EX_CONTROLPARENT,
        L"WinHustPromptDialog",title.c_str(),WS_POPUP|WS_CAPTION|WS_SYSMENU,
        x,y,440,150,g_main,nullptr,g_instance,&state);
    if(!dialog) { EnableWindow(g_main,TRUE); SetActiveWindow(g_main); return false; }
    ShowWindow(dialog,SW_SHOW);
    SetForegroundWindow(dialog);
    SetFocus(state.edit);
    MSG msg{};
    while(IsWindow(dialog)) {
        BOOL got=GetMessageW(&msg,nullptr,0,0);
        if(got<=0) break;
        if(!IsDialogMessageW(dialog,&msg)) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    }
    if(IsWindow(dialog)) DestroyWindow(dialog);
    EnableWindow(g_main,TRUE);
    SetActiveWindow(g_main);
    if(g_list) SetFocus(g_list);
    if(state.accepted) value=state.value;
    return state.accepted;
}
static bool validLeafName(const std::wstring& name) {
    if(name.empty() || name==L"." || name==L".." || name.back()==L' ' || name.back()==L'.') return false;
    if(name.find_first_of(L"<>:\"/\\\\|?*")!=std::wstring::npos) return false;
    const size_t dot=name.find(L'.');
    const std::wstring stem=lower(name.substr(0,dot));
    if(stem==L"con"||stem==L"prn"||stem==L"aux"||stem==L"nul") return false;
    if(stem.size()==4 && (stem.substr(0,3)==L"com"||stem.substr(0,3)==L"lpt") &&
       stem[3]>=L'1' && stem[3]<=L'9') return false;
    fs::path leaf(name);
    return !leaf.has_root_path() && leaf.filename()==leaf;
}
static bool createFolderNamed(const fs::path& parent,const std::wstring& name,fs::path& created,std::wstring& error) {
    if(!validLeafName(name)) { error=L"That folder name is not valid on Windows."; return false; }
    created=parent/name;
    std::error_code ec;
    if(fs::exists(created,ec)) { error=L"A file or folder with that name already exists."; return false; }
    if(!fs::create_directory(created,ec) || ec) {
        error=L"Could not create the folder. Check permissions and try again.";
        return false;
    }
    return true;
}
static bool renamePath(const fs::path& source,const std::wstring& name,fs::path& destination,std::wstring& error) {
    if(!validLeafName(name)) { error=L"That name is not valid on Windows."; return false; }
    destination=source.parent_path()/name;
    if(destination==source) return true;
    std::error_code ec;
    if(fs::exists(destination,ec)) { error=L"A file or folder with that name already exists."; return false; }
    fs::rename(source,destination,ec);
    if(ec) { error=L"Could not rename the item. Check permissions and try again."; return false; }
    return true;
}
static int CALLBACK browseFolderProc(HWND window,UINT message,LPARAM,LPARAM data) {
    if(message==BFFM_INITIALIZED && data)
        SendMessageW(window,BFFM_SETSELECTIONW,TRUE,data);
    return 0;
}
static bool chooseFolder(fs::path& folder,const std::wstring& title) {
    std::wstring initial=g_current.wstring();
    BROWSEINFOW browse{};
    browse.hwndOwner=g_main;
    browse.lpszTitle=title.c_str();
    browse.ulFlags=BIF_RETURNONLYFSDIRS|BIF_NEWDIALOGSTYLE|BIF_EDITBOX;
    browse.lpfn=browseFolderProc;
    browse.lParam=reinterpret_cast<LPARAM>(initial.c_str());
    LPITEMIDLIST selected=SHBrowseForFolderW(&browse);
    if(!selected) return false;
    wchar_t path[MAX_PATH]{};
    const bool ok=SHGetPathFromIDListW(selected,path)!=FALSE;
    CoTaskMemFree(selected);
    if(!ok) return false;
    folder=path;
    return true;
}
static bool pathIsWithin(const fs::path& child,const fs::path& parent) {
    std::error_code childError,parentError;
    fs::path c=fs::weakly_canonical(child,childError);
    fs::path p=fs::weakly_canonical(parent,parentError);
    if(childError) c=child.lexically_normal();
    if(parentError) p=parent.lexically_normal();
    auto ci=c.begin(),pi=p.begin();
    for(;pi!=p.end();++pi,++ci) {
        if(ci==c.end() || compareText(pi->wstring(),ci->wstring())!=0) return false;
    }
    return true;
}
static bool performFileOperation(const std::vector<fs::path>& paths,const fs::path& requestedDestination,bool move) {
    if(paths.empty()) return false;
    std::error_code ec;
    fs::path destination=fs::weakly_canonical(requestedDestination,ec);
    if(ec) { statusText(L"Could not resolve the destination folder"); return false; }
    for(const auto& source:paths) {
        if(move && destination==source.parent_path()) {
            statusText(L"The selected item is already in this folder");
            return false;
        }
        std::error_code typeError;
        if(fs::is_directory(source,typeError) && pathIsWithin(destination,source)) {
            MessageBoxW(g_main,L"A folder cannot be copied or moved into itself or one of its subfolders.",
                        L"WinHust",MB_OK|MB_ICONWARNING);
            return false;
        }
    }
    std::wstring from;
    for(const auto& source:paths) { from+=source.wstring(); from.push_back(L'\0'); }
    from.push_back(L'\0');
    std::wstring to=destination.wstring(); to.push_back(L'\0'); to.push_back(L'\0');
    SHFILEOPSTRUCTW operation{};
    operation.hwnd=g_main; operation.wFunc=move?FO_MOVE:FO_COPY;
    operation.pFrom=from.c_str(); operation.pTo=to.c_str();
    operation.fFlags=FOF_NOCONFIRMMKDIR|FOF_RENAMEONCOLLISION;
    const int result=SHFileOperationW(&operation);
    if(result!=0 || operation.fAnyOperationsAborted) {
        statusText(move?L"Move failed or was cancelled":L"Copy failed or was cancelled");
        return false;
    }
    statusText((move?L"Moved ":L"Copied ")+std::to_wstring(paths.size())+
               L" item(s) to "+destination.filename().wstring());
    if(move) refresh(g_current);
    return true;
}
static void copyMoveSelected(bool move) {
    const auto paths=selectedPaths();
    if(paths.empty()) { statusText(L"Select one or more items first"); return; }
    fs::path destination;
    const std::wstring title=move?L"Choose a destination to move the selected items":L"Choose a destination to copy the selected items";
    if(chooseFolder(destination,title)) performFileOperation(paths,destination,move);
}
static void pasteFiles() {
    std::vector<fs::path> paths; bool move=false;
    if(!readClipboardFiles(paths,move)) { statusText(L"Clipboard does not contain copied files or folders"); return; }
    performFileOperation(paths,g_current,move);
}
static void createNewFolder() {
    std::wstring name;
    if(!promptText(L"New folder",L"Enter a name for the new folder:",L"New folder",name)) return;
    fs::path created; std::wstring error;
    if(!createFolderNamed(g_current,name,created,error)) {
        MessageBoxW(g_main,error.c_str(),L"WinHust",MB_OK|MB_ICONERROR);
        return;
    }
    statusText(L"Created folder "+created.filename().wstring());
    refresh(g_current);
}
static void renameSelected() {
    const auto paths=selectedPaths();
    if(paths.size()!=1) { statusText(L"Select exactly one item to rename"); return; }
    std::wstring name;
    if(!promptText(L"Rename",L"Enter the new name:",paths.front().filename().wstring(),name)) return;
    fs::path destination; std::wstring error;
    if(!renamePath(paths.front(),name,destination,error)) {
        MessageBoxW(g_main,error.c_str(),L"WinHust",MB_OK|MB_ICONERROR);
        return;
    }
    statusText(L"Renamed to "+destination.filename().wstring());
    refresh(g_current);
}
static void layout(HWND w,int width,int height) {
    MoveWindow(g_tabsControl,10,50,max(160,width-150),28,TRUE);
    MoveWindow(GetDlgItem(w,ID_NEW_TAB),max(170,width-132),50,55,28,TRUE);
    MoveWindow(GetDlgItem(w,ID_CLOSE_TAB),width-70,50,60,28,TRUE);
    layoutBreadcrumbs(width);
    MoveWindow(g_address,10,114,max(100,width-210),28,TRUE);
    MoveWindow(GetDlgItem(w,ID_GO),width-190,114,180,28,TRUE);
    MoveWindow(g_search,width-300,10,290,28,TRUE);
    const int bodyTop=152, bodyHeight=max(80,height-190);
    const int sidebarWidth=180;
    const int listX=10+sidebarWidth+10;
    const int listWidth=max(220,(width-listX-20)*42/100);
    MoveWindow(g_sidebar,10,bodyTop,sidebarWidth,bodyHeight,TRUE);
    MoveWindow(g_list,listX,bodyTop,listWidth,bodyHeight,TRUE);
    if(!g_thumbnailView) {
        ListView_SetColumnWidth(g_list,0,max(120,listWidth*42/100));
        ListView_SetColumnWidth(g_list,1,max(70,listWidth*20/100));
        ListView_SetColumnWidth(g_list,2,max(70,listWidth*15/100));
        ListView_SetColumnWidth(g_list,3,max(100,listWidth*23/100));
    }
    const int rightX=listX+listWidth+10,rightWidth=max(100,width-rightX-10);
    const int previewHeight=max(40,bodyHeight-36);
    const int controlsY=bodyTop+previewHeight+4;
    MoveWindow(g_preview,rightX,bodyTop,rightWidth,previewHeight,TRUE);
    const int seekWidth=max(40,rightWidth-305);
    MoveWindow(g_seek,rightX,controlsY,seekWidth,28,TRUE);
    MoveWindow(g_playPause,rightX+seekWidth+5,controlsY,58,28,TRUE);
    MoveWindow(g_stop,rightX+seekWidth+67,controlsY,52,28,TRUE);
    MoveWindow(g_volume,rightX+seekWidth+123,controlsY,96,28,TRUE);
    MoveWindow(g_speed,rightX+seekWidth+225,controlsY,78,160,TRUE);
    MoveWindow(g_status,10,height-28,max(100,width-20),22,TRUE);
}
static LRESULT CALLBACK previewProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_LBUTTONDOWN) SetFocus(w);
    if(m==WM_KEYDOWN) {
        if(a==VK_LEFT && (GetKeyState(VK_MENU)&0x8000)) { navigateBack(); return 0; }
        if(a==VK_RIGHT && (GetKeyState(VK_MENU)&0x8000)) { navigateForward(); return 0; }
        if(a==VK_LEFT) {
            if(g_videoLoaded) seekVideoRelative(-5);
            else if(g_imageLoading || !g_pixels.empty()) navigateAdjacentPhoto(-1);
            return 0;
        }
        if(a==VK_RIGHT) {
            if(g_videoLoaded) seekVideoRelative(5);
            else if(g_imageLoading || !g_pixels.empty()) navigateAdjacentPhoto(1);
            return 0;
        }
        if(a==VK_UP) { adjustVideoVolume(5); return 0; }
        if(a==VK_DOWN) { adjustVideoVolume(-5); return 0; }
        if(handleShortcut(a)) return 0;
    }
    if(m==WM_MOUSEWHEEL && !g_pixels.empty()) {
        POINT pt{getX(b),getY(b)}; ScreenToClient(w,&pt);
        double factor=GET_WHEEL_DELTA_WPARAM(a)>0?1.2:1.0/1.2;
        zoomAt(factor,pt.x,pt.y); return 0;
    }
    if(m==WM_LBUTTONDOWN && !g_pixels.empty() && g_zoom>1.0) {
        g_dragging=true; g_dragPoint={GET_X_LPARAM(b),GET_Y_LPARAM(b)}; SetCapture(w); SetFocus(w); return 0;
    }
    if(m==WM_MOUSEMOVE && g_dragging) {
        POINT pt{GET_X_LPARAM(b),GET_Y_LPARAM(b)};
        g_panX+=pt.x-g_dragPoint.x; g_panY+=pt.y-g_dragPoint.y; g_dragPoint=pt;
        InvalidateRect(w,nullptr,TRUE); return 0;
    }
    if(m==WM_LBUTTONUP && g_dragging) { g_dragging=false; ReleaseCapture(); return 0; }
    if(m==WM_PAINT) {
        if(g_videoLoaded) return DefWindowProcW(w,m,a,b);
        PAINTSTRUCT ps; HDC dc=BeginPaint(w,&ps);
        RECT rc; GetClientRect(w,&rc);
        HBRUSH bg=CreateSolidBrush(RGB(18,18,18)); FillRect(dc,&rc,bg); DeleteObject(bg);
        if(!g_pixels.empty()&&g_imageWidth&&g_imageHeight) {
            const int cw=rc.right-rc.left,ch=rc.bottom-rc.top;
            double scale=min((double)cw/g_imageWidth,(double)ch/g_imageHeight);
            scale*=g_zoom;
            int dw=(int)(g_imageWidth*scale),dh=(int)(g_imageHeight*scale);
            int x=(cw-dw)/2+(int)g_panX,y=(ch-dh)/2+(int)g_panY;
            BITMAPINFO info{}; info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth=(LONG)g_imageWidth; info.bmiHeader.biHeight=-(LONG)g_imageHeight;
            info.bmiHeader.biPlanes=1; info.bmiHeader.biBitCount=32; info.bmiHeader.biCompression=BI_RGB;
            SetStretchBltMode(dc,HALFTONE);
            StretchDIBits(dc,x,y,dw,dh,0,0,g_imageWidth,g_imageHeight,g_pixels.data(),&info,DIB_RGB_COLORS,SRCCOPY);
        } else {
            SetBkMode(dc,TRANSPARENT); SetTextColor(dc,RGB(220,220,220));
            RECT textRc=rc; InflateRect(&textRc,-24,-24);
            DrawTextW(dc,g_previewText.c_str(),-1,&textRc,DT_CENTER|DT_VCENTER|DT_WORDBREAK);
        }
        EndPaint(w,&ps); return 0;
    }
    return DefWindowProcW(w,m,a,b);
}
static LRESULT CALLBACK mainProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    switch(m) {
    case WM_CREATE: {
        g_main=w;
        HMENU bar=CreateMenu(); HMENU file=CreatePopupMenu(); HMENU edit=CreatePopupMenu(); HMENU view=CreatePopupMenu(); HMENU playback=CreatePopupMenu(); HMENU navigation=CreatePopupMenu();
        g_playbackMenu=playback; g_viewMenu=view;
        AppendMenuW(file,MF_STRING,CMD_NEW_TAB,L"New tab\tCtrl+T");
        AppendMenuW(file,MF_STRING,CMD_CLOSE_TAB,L"Close tab\tCtrl+W");
        AppendMenuW(file,MF_SEPARATOR,0,nullptr);
        AppendMenuW(file,MF_STRING,CMD_NEW_FOLDER,L"New folder\tCtrl+Shift+N");
        AppendMenuW(file,MF_STRING,CMD_RENAME,L"Rename\tF2");
        AppendMenuW(file,MF_STRING,CMD_OPEN_WITH,L"Open with...");
        AppendMenuW(file,MF_STRING,CMD_COPY_TO,L"Copy to...");
        AppendMenuW(file,MF_STRING,CMD_MOVE_TO,L"Move to...");
        AppendMenuW(file,MF_SEPARATOR,0,nullptr);
        AppendMenuW(file,MF_STRING,CMD_PROPERTIES,L"Properties\tAlt+Enter");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)file,L"File");
        AppendMenuW(edit,MF_STRING,CMD_CUT,L"Cut\tCtrl+X");
        AppendMenuW(edit,MF_STRING,CMD_COPY_FILES,L"Copy files\tCtrl+C");
        AppendMenuW(edit,MF_STRING,CMD_PASTE,L"Paste\tCtrl+V");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)edit,L"Edit");
        AppendMenuW(navigation,MF_STRING,CMD_BACK,L"Back");
        AppendMenuW(navigation,MF_STRING,CMD_FORWARD,L"Forward");
        AppendMenuW(navigation,MF_STRING,CMD_NAV_UP,L"Up");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)navigation,L"Navigate");
        AppendMenuW(view,MF_STRING,CMD_ZOOM_IN,L"Zoom in\t+");
        AppendMenuW(view,MF_STRING,CMD_ZOOM_OUT,L"Zoom out\t-");
        AppendMenuW(view,MF_STRING,CMD_FIT,L"Fit to window\t0");
        AppendMenuW(view,MF_STRING,CMD_ACTUAL,L"Actual size\t1");
        AppendMenuW(view,MF_STRING,CMD_ROTATE,L"Rotate clockwise\tR");
        AppendMenuW(view,MF_STRING,CMD_ROTATE_CCW,L"Rotate counterclockwise\tShift+R");
        AppendMenuW(view,MF_STRING,CMD_SLIDESHOW,L"Start / Stop slideshow\tF6");
        AppendMenuW(view,MF_SEPARATOR,0,nullptr);
        AppendMenuW(view,MF_STRING,CMD_VIEW_DETAILS,L"Details view");
        AppendMenuW(view,MF_STRING,CMD_VIEW_THUMBNAILS,L"Photo thumbnails");
        AppendMenuW(view,MF_SEPARATOR,0,nullptr);
        AppendMenuW(view,MF_STRING|MF_UNCHECKED,CMD_SHOW_HIDDEN,L"Show hidden items\tCtrl+H");
        AppendMenuW(playback,MF_STRING,CMD_PLAY_PAUSE,L"Play / Pause\tSpace");
        AppendMenuW(playback,MF_STRING,CMD_STOP,L"Stop\tEsc");
        AppendMenuW(playback,MF_STRING,CMD_MUTE,L"Toggle mute\tM");
        AppendMenuW(playback,MF_STRING|MF_UNCHECKED,CMD_LOOP,L"Loop playback\tL");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)view,L"View");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)playback,L"Playback");
        SetMenu(w,bar);
        const wchar_t* names[]={L"Files",L"Photos",L"Videos",L"Up",L"Open",L"Recycle",L"Copy path"};
        const int ids[]={ID_FILES,ID_PHOTOS,ID_VIDEOS,ID_UP,ID_OPEN,ID_DELETE,ID_COPY};
        for(int i=0;i<7;i++) CreateWindowW(L"BUTTON",names[i],WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,10+i*88,10,82,28,w,controlId(ids[i]),g_instance,nullptr);
        g_tabsControl=CreateWindowExW(0,WC_TABCONTROLW,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|TCS_TABS|TCS_SINGLELINE,10,50,800,28,w,nullptr,g_instance,nullptr);
        CreateWindowW(L"BUTTON",L"+",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,820,50,55,28,w,controlId(ID_NEW_TAB),g_instance,nullptr);
        CreateWindowW(L"BUTTON",L"Close",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,880,50,60,28,w,controlId(ID_CLOSE_TAB),g_instance,nullptr);
        g_address=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,10,114,700,28,w,controlId(ID_ADDRESS),g_instance,nullptr);
        CreateWindowW(L"BUTTON",L"Go",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,720,114,180,28,w,controlId(ID_GO),g_instance,nullptr);
        g_search=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,720,10,290,28,w,controlId(ID_SEARCH),g_instance,nullptr);
        g_sidebar=CreateWindowExW(WS_EX_CLIENTEDGE,WC_TREEVIEWW,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|TVS_HASBUTTONS|TVS_HASLINES|TVS_LINESATROOT|TVS_SHOWSELALWAYS,10,152,180,450,w,nullptr,g_instance,nullptr);
        TreeView_SetBkColor(g_sidebar,RGB(24,24,24));
        TreeView_SetTextColor(g_sidebar,RGB(238,238,238));
        populateNavigationTree();
        g_list=CreateWindowExW(WS_EX_CLIENTEDGE,WC_LISTVIEWW,L"",WS_CHILD|WS_VISIBLE|WS_TABSTOP|LVS_REPORT|LVS_OWNERDATA|LVS_SHOWSELALWAYS,200,152,380,450,w,controlId(ID_LIST),g_instance,nullptr);
        ListView_SetExtendedListViewStyle(g_list,LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER|LVS_EX_LABELTIP|LVS_EX_HEADERDRAGDROP);
        ListView_SetBkColor(g_list,RGB(24,24,24));
        ListView_SetTextBkColor(g_list,RGB(24,24,24));
        ListView_SetTextColor(g_list,RGB(238,238,238));
        createThumbnailImageList(w);
        const wchar_t* columns[]={L"Name",L"Type",L"Size",L"Date modified"};
        const int widths[]={210,95,90,145};
        for(int i=0;i<4;i++) {
            LVCOLUMNW column{}; column.mask=LVCF_TEXT|LVCF_WIDTH|LVCF_SUBITEM;
            column.pszText=const_cast<wchar_t*>(columns[i]); column.cx=widths[i]; column.iSubItem=i;
            ListView_InsertColumn(g_list,i,&column);
        }
        updateSortHeader();
        g_oldListProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(g_list,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(listProc)));
        g_preview=CreateWindowW(L"WinHustPreviewPane",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|WS_TABSTOP,400,152,500,410,w,nullptr,g_instance,nullptr);
        g_seek=CreateWindowExW(0,TRACKBAR_CLASSW,L"",WS_CHILD|TBS_HORZ|TBS_NOTICKS,400,566,260,28,w,controlId(ID_SEEK),g_instance,nullptr);
        SendMessageW(g_seek,TBM_SETRANGE,TRUE,MAKELONG(0,1000));
        g_playPause=CreateWindowW(L"BUTTON",L"Play",WS_CHILD|BS_PUSHBUTTON,665,566,58,28,w,controlId(ID_PLAY_PAUSE),g_instance,nullptr);
        g_stop=CreateWindowW(L"BUTTON",L"Stop",WS_CHILD|BS_PUSHBUTTON,727,566,52,28,w,controlId(ID_STOP),g_instance,nullptr);
        g_volume=CreateWindowExW(0,TRACKBAR_CLASSW,L"",WS_CHILD|TBS_HORZ|TBS_NOTICKS,785,566,96,28,w,controlId(ID_VOLUME),g_instance,nullptr);
        SendMessageW(g_volume,TBM_SETRANGE,TRUE,MAKELONG(0,100));
        SendMessageW(g_volume,TBM_SETPOS,TRUE,100);
        g_speed=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|CBS_DROPDOWNLIST|WS_VSCROLL,885,566,78,160,w,controlId(ID_SPEED),g_instance,nullptr);
        populateSpeedCombo(g_speed);
        setPlaybackControlsEnabled(false);
        setPlaybackControlsVisible(false);
        g_status=CreateWindowW(L"STATIC",L"Ready",WS_CHILD|WS_VISIBLE,10,590,900,22,w,nullptr,g_instance,nullptr);
        wchar_t home[MAX_PATH];
        fs::path initial=SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_PROFILE,nullptr,0,home))?fs::path(home):fs::path(L"C:\\");
        TabState first; first.path=initial; g_tabs.push_back(first);
        TCITEMW firstItem{}; firstItem.mask=TCIF_TEXT; firstItem.pszText=const_cast<wchar_t*>(L"Home");
        TabCtrl_InsertItem(g_tabsControl,0,&firstItem);
        TabCtrl_SetCurSel(g_tabsControl,0);
        restoreTab(0);
        return 0;
    }
    case WM_IMAGE_COMPLETE: {
        std::unique_ptr<ImageResult> result(reinterpret_cast<ImageResult*>(b));
        if(!result || result->generation!=g_imageGeneration.load()) return 0;
        if(FAILED(result->hr)) {
            g_imageLoading=false;
            clearPreview(L"Could not decode this image. It may need a Windows codec.");
            statusText(L"Image preview failed. Double-click to open with another app.");
            return 0;
        }
        g_imageLoading=false;
        g_pixels=std::move(result->pixels);
        g_imageWidth=result->width; g_imageHeight=result->height;
        g_zoom=1.0; g_panX=0.0; g_panY=0.0;
        g_previewText=result->path.filename().wstring();
        InvalidateRect(g_preview,nullptr,TRUE);
        statusText(makeImageStatus(result->path,g_imageWidth,g_imageHeight,result->camera,result->dateTaken));
        return 0;
    }
    case WM_DIRECTORY_CHANGED:
        if((uint64_t)a!=g_directoryWatchGeneration.load() || g_directoryWatchPath!=g_current) return 0;
        ++g_directoryChangeEventCount;
        KillTimer(w,TIMER_DIRECTORY_DEBOUNCE);
        SetTimer(w,TIMER_DIRECTORY_DEBOUNCE,250,nullptr);
        return 0;
    case WM_SCAN_COMPLETE: {
        std::unique_ptr<ScanResult> result(reinterpret_cast<ScanResult*>(b));
        if(!result || result->generation!=g_scanGeneration.load()) return 0;
        g_entries=std::move(result->entries);
        ListView_SetItemCountEx(g_list,(int)g_entries.size(),LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);
        if(g_activeTab>=0 && (size_t)g_activeTab<g_tabs.size()) {
            TabState& tab=g_tabs[(size_t)g_activeTab];
            restoreSelectionByPath(tab.selectedPaths,tab.focusedPath);
            tab.selectedPaths=selectedPaths();
            const int focused=ListView_GetNextItem(g_list,-1,LVNI_FOCUSED);
            tab.focusedPath=(focused>=0 && (size_t)focused<g_entries.size())?g_entries[(size_t)focused].path:fs::path();
        }
        if(!g_entries.empty()) ListView_RedrawItems(g_list,0,(int)g_entries.size()-1);
        std::wstring message=std::to_wstring(g_entries.size())+L" items";
        if(result->truncated) message+=L" (first 100,000 shown)";
        if(result->failed) message+=L" | Some entries could not be read";
        statusText(message);
        return 0;
    }
    case WM_TIMER:
        if(a==TIMER_PLAYBACK) { updatePlaybackControls(); return 0; }
        if(a==TIMER_SLIDESHOW) { slideshowTick(); return 0; }
        if(a==TIMER_SEARCH_DEBOUNCE) { KillTimer(w,TIMER_SEARCH_DEBOUNCE); refresh(g_current); return 0; }
        if(a==TIMER_DIRECTORY_DEBOUNCE) {
            KillTimer(w,TIMER_DIRECTORY_DEBOUNCE);
            ++g_directoryRefreshCount;
            if(g_directoryWatchPath==g_current) refresh(g_current);
            return 0;
        }
        break;
    case WM_PLAYER_READY:
        if((uint64_t)a!=g_playerGeneration.load() || !g_player) return 0;
        g_videoPlaying=true; g_videoLoaded=true;
        setPlaybackControlsEnabled(true);
        SetTimer(w,TIMER_PLAYBACK,250,nullptr);
        updatePlaybackControls();
        InvalidateRect(g_preview,nullptr,TRUE);
        return 0;
    case WM_PLAYER_FAILED:
        if((uint64_t)a!=g_playerGeneration.load()) return 0;
        stopPlayer();
        statusText(L"Could not play this video. It may be damaged or require a Windows codec that is not installed.");
        InvalidateRect(g_preview,nullptr,TRUE);
        return 0;
    case WM_PLAYER_ENDED:
        if((uint64_t)a!=g_playerGeneration.load() || !g_player || !g_videoLoaded) return 0;
        if(g_videoLoop) {
            seekVideoTo(0);
            HRESULT hr=g_player->Play();
            if(SUCCEEDED(hr)) g_videoPlaying=true;
            else { g_videoPlaying=false; g_playbackError=L"Could not restart looped playback"; }
        } else {
            g_videoPlaying=false;
            g_videoPosition=g_videoDuration;
        }
        updatePlaybackControls();
        if(!g_videoLoop) {
            if(g_seek) SendMessageW(g_seek,TBM_SETPOS,TRUE,1000);
            if(g_playPause) SetWindowTextW(g_playPause,L"Play");
        }
        return 0;
    case WM_THUMBNAIL_COMPLETE: {
        std::unique_ptr<ThumbnailResult> result(reinterpret_cast<ThumbnailResult*>(b));
        if(!result) return 0;
        const std::wstring key=result->path.wstring();
        g_thumbnailPending.erase(key);
        if(result->generation!=g_thumbnailGeneration.load()) {
            if(result->bitmap) DeleteObject(result->bitmap);
            return 0;
        }
        if(SUCCEEDED(result->hr) && result->bitmap && g_thumbnailList) {
            if(g_thumbnailCache.size()>=256 && !g_thumbnailLru.empty()) {
                const std::wstring victim=g_thumbnailLru.back();
                auto cached=g_thumbnailCache.find(victim);
                if(cached!=g_thumbnailCache.end()) {
                    const int removed=cached->second.imageIndex;
                    if(!ImageList_Remove(g_thumbnailList,removed)) {
                        if(result->bitmap) DeleteObject(result->bitmap);
                        result->bitmap=nullptr;
                        g_thumbnailFailed.insert(key);
                        return 0;
                    }
                    g_thumbnailCache.erase(cached);
                    g_thumbnailLru.pop_back();
                    for(auto& entry:g_thumbnailCache)
                        if(entry.second.imageIndex>removed) --entry.second.imageIndex;
                }
            }
            const int index=ImageList_Add(g_thumbnailList,result->bitmap,nullptr);
            DeleteObject(result->bitmap);
            result->bitmap=nullptr;
            if(index>=0) {
                g_thumbnailLru.push_front(key);
                ThumbnailCacheEntry entry; entry.imageIndex=index; entry.lru=g_thumbnailLru.begin();
                g_thumbnailCache[key]=entry;
            } else g_thumbnailFailed.insert(key);
        } else {
            if(result->bitmap) DeleteObject(result->bitmap);
            g_thumbnailFailed.insert(key);
            if(g_thumbnailFailed.size()>512) g_thumbnailFailed.clear();
        }
        if(g_thumbnailView && !g_entries.empty()) ListView_RedrawItems(g_list,0,(int)g_entries.size()-1);
        return 0;
    }
    case WM_NOTIFY: {
        NMHDR* header=reinterpret_cast<NMHDR*>(b);
        if(header && header->hwndFrom==g_sidebar && header->code==TVN_SELCHANGEDW) {
            auto* change=reinterpret_cast<NMTREEVIEWW*>(b);
            if(change && !g_syncingNavigation) {
                NavigationItemData* item=navigationData(change->itemNew.hItem);
                if(item && !item->path.empty()) {
                    std::error_code ec;
                    if(fs::is_directory(item->path,ec) && !ec) navigateTo(item->path);
                    else { statusText(L"This location is no longer available"); syncNavigationSelection(); }
                }
            }
            return 0;
        }
        if(header && header->hwndFrom==g_tabsControl && header->code==TCN_SELCHANGE) { switchTab(TabCtrl_GetCurSel(g_tabsControl)); return 0; }
        if(header && header->hwndFrom==g_list) {
            if(header->code==NM_CUSTOMDRAW) {
                auto* draw=reinterpret_cast<NMLVCUSTOMDRAW*>(b);
                if(draw->nmcd.dwDrawStage==CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
                if(draw->nmcd.dwDrawStage==CDDS_ITEMPREPAINT) return CDRF_NOTIFYSUBITEMDRAW;
                if(draw->nmcd.dwDrawStage==(CDDS_ITEMPREPAINT|CDDS_SUBITEM)) {
                    draw->clrText=RGB(238,238,238);
                    draw->clrTextBk=(draw->nmcd.uItemState&CDIS_SELECTED)?RGB(58,58,58):RGB(24,24,24);
                    return CDRF_NEWFONT;
                }
                return CDRF_DODEFAULT;
            }
            if(header->code==LVN_GETDISPINFOW) {
                auto* info=reinterpret_cast<NMLVDISPINFOW*>(b);
                if((info->item.mask&LVIF_IMAGE) && g_thumbnailView &&
                   info->item.iItem>=0 && (size_t)info->item.iItem<g_entries.size()) {
                    const ScanEntry& item=g_entries[(size_t)info->item.iItem];
                    const std::wstring key=item.path.wstring();
                    auto cached=g_thumbnailCache.find(key);
                    if(cached!=g_thumbnailCache.end()) {
                        info->item.iImage=cached->second.imageIndex;
                        g_thumbnailLru.splice(g_thumbnailLru.begin(),g_thumbnailLru,cached->second.lru);
                    }
                    else {
                        info->item.iImage=0;
                        if(!item.isDirectory && imageExt(item.path.extension().wstring())) requestThumbnail(item.path);
                    }
                }
                if((info->item.mask&LVIF_TEXT) && info->item.iItem>=0 && (size_t)info->item.iItem<g_entries.size()) {
                    const ScanEntry& item=g_entries[(size_t)info->item.iItem];
                    const std::wstring* value=&item.name;
                    static const std::wstring empty;
                    switch(info->item.iSubItem) {
                        case 0: value=&item.name; break;
                        case 1: value=&item.type; break;
                        case 2: value=item.isDirectory?&empty:&item.sizeText; break;
                        case 3: value=&item.modifiedText; break;
                        default: value=&empty; break;
                    }
                    if(info->item.pszText && info->item.cchTextMax>0)
                        wcsncpy_s(info->item.pszText,info->item.cchTextMax,value->c_str(),_TRUNCATE);
                }
                return 0;
            }
            if(header->code==LVN_ITEMCHANGED) {
                auto* change=reinterpret_cast<NMLISTVIEW*>(b);
                if((change->uNewState&LVIS_SELECTED) && !(change->uOldState&LVIS_SELECTED)) showSelection();
                return 0;
            }
            if(header->code==NM_DBLCLK) { openSelected(); return 0; }
            if(header->code==LVN_COLUMNCLICK) {
                auto* click=reinterpret_cast<NMLISTVIEW*>(b);
                int column=click->iSubItem;
                if(column==g_sortColumn) g_sortAscending=!g_sortAscending;
                else { g_sortColumn=column; g_sortAscending=true; }
                updateSortHeader();
                const auto selectedBefore=selectedPaths();
                const int focusedBefore=ListView_GetNextItem(g_list,-1,LVNI_FOCUSED);
                fs::path primaryPath;
                if(focusedBefore>=0 && (size_t)focusedBefore<g_entries.size())
                    primaryPath=g_entries[(size_t)focusedBefore].path;
                sortEntries(g_entries,g_sortColumn,g_sortAscending);
                if(!g_entries.empty()) ListView_RedrawItems(g_list,0,(int)g_entries.size()-1);
                restoreSelectionByPath(selectedBefore,primaryPath);
                showSelection();
                statusText(L"Sorted by "+std::wstring(column==0?L"Name":column==1?L"Type":column==2?L"Size":L"Date modified")+(g_sortAscending?L" ascending":L" descending"));
                return 0;
            }
        }
        break;
    }
    case WM_SIZE: layout(w,LOWORD(b),HIWORD(b)); return 0;
    case WM_DEVICECHANGE:
        if(a==DBT_DEVICEARRIVAL || a==DBT_DEVICEREMOVECOMPLETE) {
            populateNavigationTree();
            std::error_code ec;
            if(!g_current.empty() && (!fs::is_directory(g_current,ec) || ec)) {
                const fs::path home=profileFolderPath();
                if(!home.empty()) navigateTo(home);
                else statusText(L"The current drive was removed");
            } else syncNavigationSelection();
            return TRUE;
        }
        break;
    case WM_HSCROLL:
        if((HWND)b==g_seek) {
            if(a==TB_THUMBTRACK) g_userSeeking=true;
            if(a==TB_THUMBTRACK||a==TB_THUMBPOSITION||a==TB_ENDTRACK||a==TB_LINEUP||a==TB_LINEDOWN||a==TB_PAGEUP||a==TB_PAGEDOWN)
                seekVideoTo((int)SendMessageW(g_seek,TBM_GETPOS,0,0));
            if(a==TB_ENDTRACK) g_userSeeking=false;
            return 0;
        }
        if((HWND)b==g_volume && g_player && g_videoLoaded) {
            const int volume=(int)SendMessageW(g_volume,TBM_GETPOS,0,0);
            if(SUCCEEDED(g_player->SetVolume((float)volume/100.0f))) g_playbackError.clear();
            else g_playbackError=L"Could not change the volume";
            updatePlaybackControls();
            return 0;
        }
        break;
    case WM_COMMAND: {
        int id=LOWORD(a), code=HIWORD(a);
        if(id==ID_SPEED && code==CBN_SELCHANGE) { setVideoRate((int)SendMessageW(g_speed,CB_GETCURSEL,0,0)); return 0; }
        if(id==CMD_ZOOM_IN) zoomBy(1.25);
        else if(id==CMD_ZOOM_OUT) zoomBy(0.8);
        else if(id==CMD_FIT) fitImage();
        else if(id==CMD_ACTUAL) actualImageSize();
        else if(id==CMD_ROTATE) rotateImageClockwise();
        else if(id==CMD_ROTATE_CCW) rotateImageCounterclockwise();
        else if(id==CMD_SLIDESHOW) toggleSlideshow();
        else if(id==CMD_VIEW_DETAILS) setThumbnailView(false);
        else if(id==CMD_VIEW_THUMBNAILS) setThumbnailView(true);
        else if(id==ID_PLAY_PAUSE) toggleVideoPlayback();
        else if(id==ID_STOP) stopVideoPlayback();
        else if(id==CMD_PLAY_PAUSE) toggleVideoPlayback();
        else if(id==CMD_STOP) stopVideoPlayback();
        else if(id==CMD_MUTE) toggleVideoMute();
        else if(id==CMD_LOOP) toggleVideoLoop();
        else if(id==CMD_BACK) navigateBack();
        else if(id==CMD_FORWARD) navigateForward();
        else if(id==CMD_NEW_TAB||id==ID_NEW_TAB) createTab();
        else if(id==CMD_CLOSE_TAB||id==ID_CLOSE_TAB) closeTab();
        else if(id==CMD_NEW_FOLDER||id==ID_NEW_FOLDER) createNewFolder();
        else if(id==CMD_RENAME||id==ID_RENAME) renameSelected();
        else if(id==CMD_COPY_TO||id==ID_COPY_TO) copyMoveSelected(false);
        else if(id==CMD_MOVE_TO||id==ID_MOVE_TO) copyMoveSelected(true);
        else if(id==CMD_PROPERTIES) showProperties();
        else if(id==CMD_OPEN_WITH) openWithSelected();
        else if(id==CMD_SHOW_HIDDEN) toggleHiddenItems();
        else if(id==CMD_CUT) copySelectedFiles(true);
        else if(id==CMD_COPY_FILES) copySelectedFiles(false);
        else if(id==CMD_PASTE) pasteFiles();
        else if(id>=ID_BREADCRUMB_BASE && (size_t)(id-ID_BREADCRUMB_BASE)<g_breadcrumbPaths.size()) navigateTo(g_breadcrumbPaths[(size_t)(id-ID_BREADCRUMB_BASE)]);
        else if(id==CMD_NAV_UP) { auto p=g_current.parent_path(); if(!p.empty()) navigateTo(p); }
        else if(id==ID_FILES||id==ID_PHOTOS||id==ID_VIDEOS) { g_mode=id-ID_FILES; if(g_mode!=1 && g_thumbnailView) setThumbnailView(false); refresh(g_current); }
        else if(id==ID_UP) { auto p=g_current.parent_path(); if(!p.empty()) navigateTo(p); }
        else if(id==ID_GO) { int n=GetWindowTextLengthW(g_address); std::wstring p((size_t)n+1,L'\0'); GetWindowTextW(g_address,p.data(),n+1); p.resize(n); navigateTo(p); }
        else if(id==ID_OPEN) openSelected();
        else if(id==ID_DELETE) recycleSelected();
        else if(id==ID_COPY) copySelectedPath();
        else if(id==ID_SEARCH&&code==EN_CHANGE) {
            if(g_restoringTab) return 0;
            int n=GetWindowTextLengthW(g_search);
            std::wstring q((size_t)n+1,L'\0');
            GetWindowTextW(g_search,q.data(),n+1); q.resize(n); g_searchText=q;
            KillTimer(w,TIMER_SEARCH_DEBOUNCE);
            SetTimer(w,TIMER_SEARCH_DEBOUNCE,180,nullptr);
        }
        return 0;
    }
    case WM_KEYDOWN:
        if(handleShortcut(a)) return 0;
        break;
    case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: {
        HDC dc=(HDC)a; SetTextColor(dc,RGB(238,238,238)); SetBkColor(dc,RGB(24,24,24));
        static HBRUSH brush=CreateSolidBrush(RGB(24,24,24)); return (LRESULT)brush;
    }
    case WM_DESTROY:
        ++g_thumbnailGeneration;
        KillTimer(w,TIMER_SEARCH_DEBOUNCE);
        stopDirectoryWatch();
        stopSlideshow();
        ++g_scanGeneration; ++g_imageGeneration;
        stopPlayer();
        if(g_thumbnailList) { if(g_list) ListView_SetImageList(g_list,nullptr,LVSIL_NORMAL); ImageList_Destroy(g_thumbnailList); g_thumbnailList=nullptr; }
        g_playbackMenu=nullptr; g_viewMenu=nullptr;
        if(g_sidebar) TreeView_DeleteAllItems(g_sidebar);
        g_navigationItems.clear(); g_sidebar=nullptr; g_syncingNavigation=false;
        g_thumbnailCache.clear(); g_thumbnailLru.clear(); g_thumbnailPending.clear(); g_thumbnailFailed.clear();
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,m,a,b);
}
static int runTabsSelfTest() {
    if(sortHeaderLabel(SORT_NAME,SORT_NAME,true)!=L"Name \x25B2" ||
       sortHeaderLabel(SORT_SIZE,SORT_SIZE,false)!=L"Size \x25BC" ||
       sortHeaderLabel(SORT_TYPE,SORT_SIZE,false)!=L"Type") return 18;
    if(adjacentTabIndex(0,2,-1)!=1 || adjacentTabIndex(1,2,1)!=0 ||
       adjacentTabIndex(0,0,1)!=-1 || adjacentTabIndex(2,2,1)!=-1) return 17;
    HWND window=CreateWindowW(L"WinHustWindow",L"WinHust tab test",WS_OVERLAPPEDWINDOW,
                              0,0,900,600,nullptr,nullptr,g_instance,nullptr);
    if(!window) return 1;
    if(g_tabs.size()!=1 || g_activeTab!=0) { DestroyWindow(window); return 2; }
    const fs::path firstPath=g_current;
    const fs::path parent=firstPath.parent_path();
    if(parent.empty() || !fs::is_directory(parent)) { DestroyWindow(window); return 3; }
    createTab();
    if(g_tabs.size()!=2 || g_activeTab!=1) { DestroyWindow(window); return 4; }
    navigateTo(parent);
    if(g_breadcrumbFor!=parent || g_breadcrumbPaths.empty()) { DestroyWindow(window); return 8; }
    if(g_breadcrumbPaths.size()>1) {
        const fs::path rootPath=g_breadcrumbPaths.front();
        SendMessageW(g_main,WM_COMMAND,MAKEWPARAM(ID_BREADCRUMB_BASE,0),0);
        if(g_current!=rootPath) { DestroyWindow(window); return 9; }
        navigateBack();
        if(g_current!=parent) { DestroyWindow(window); return 10; }
    }
    g_mode=2;
    g_searchText=L"tab-test-filter";
    refresh(g_current);
    g_entries.clear();
    for(const wchar_t* name:{L"alpha.txt",L"beta.txt",L"gamma.txt"}) {
        ScanEntry entry; entry.path=fs::path(L"C:\\WinHustTest")/name;
        entry.name=name; entry.nameKey=lower(entry.name); entry.type=L"txt file";
        g_entries.push_back(std::move(entry));
    }
    ListView_SetItemCountEx(g_list,(int)g_entries.size(),LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);
    ListView_SetItemState(g_list,-1,0,LVIS_SELECTED|LVIS_FOCUSED);
    ListView_SetItemState(g_list,0,LVIS_SELECTED,LVIS_SELECTED);
    ListView_SetItemState(g_list,2,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    if(selectedPaths().size()!=2) { DestroyWindow(window); return 11; }
    const auto selectedBeforeSort=selectedPaths();
    const fs::path primaryBeforeSort=g_entries[2].path;
    sortEntries(g_entries,0,false);
    restoreSelectionByPath(selectedBeforeSort,primaryBeforeSort);
    const auto selectedAfterSort=selectedPaths();
    const int focusedAfterSort=ListView_GetNextItem(g_list,-1,LVNI_FOCUSED);
    if(selectedAfterSort.size()!=2 || focusedAfterSort<0 || g_entries[(size_t)focusedAfterSort].path!=primaryBeforeSort) {
        DestroyWindow(window); return 12;
    }
    std::unordered_set<std::wstring> restoredSelection;
    for(const auto& path:selectedAfterSort) restoredSelection.insert(path.wstring());
    if(restoredSelection.find((fs::path(L"C:\\WinHustTest")/L"alpha.txt").wstring())==restoredSelection.end() ||
       restoredSelection.find((fs::path(L"C:\\WinHustTest")/L"gamma.txt").wstring())==restoredSelection.end()) {
        DestroyWindow(window); return 13;
    }
    restoreSelectionByPath(selectedBeforeSort,fs::path(L"C:\\WinHustTest")/L"missing.txt");
    if(ListView_GetNextItem(g_list,-1,LVNI_FOCUSED)>=0 || selectedPaths().size()!=2) {
        DestroyWindow(window); return 14;
    }
    restoreSelectionByPath(selectedBeforeSort,primaryBeforeSort);
    if(ListView_GetNextItem(g_list,-1,LVNI_FOCUSED)<0) {
        DestroyWindow(window); return 15;
    }
    g_sortColumn=SORT_SIZE; g_sortAscending=false; g_showHidden=true;
    switchTab(0);
    if(g_activeTab!=0 || g_current!=firstPath || g_mode!=0 || !g_searchText.empty() ||
       g_sortColumn!=SORT_NAME || !g_sortAscending || g_showHidden) {
        DestroyWindow(window); return 5;
    }
    switchTab(1);
    if(g_activeTab!=1 || g_current!=parent || g_mode!=2 ||
       g_searchText!=L"tab-test-filter" || g_backHistory.size()!=1 ||
       g_backHistory.front()!=firstPath || g_sortColumn!=SORT_SIZE || g_sortAscending ||
       !g_showHidden || g_tabs[1].selectedPaths.size()!=2 || g_tabs[1].focusedPath!=primaryBeforeSort) {
        DestroyWindow(window); return 6;
    }
    g_entries.clear();
    for(const wchar_t* name:{L"alpha.txt",L"beta.txt",L"gamma.txt"}) {
        ScanEntry entry; entry.path=fs::path(L"C:\\WinHustTest")/name;
        entry.name=name; entry.nameKey=lower(entry.name); entry.type=L"txt file";
        g_entries.push_back(std::move(entry));
    }
    ListView_SetItemCountEx(g_list,(int)g_entries.size(),LVSICF_NOINVALIDATEALL|LVSICF_NOSCROLL);
    restoreSelectionByPath(g_tabs[1].selectedPaths,g_tabs[1].focusedPath);
    const int restoredTabFocus=ListView_GetNextItem(g_list,-1,LVNI_FOCUSED);
    if(selectedPaths().size()!=2 || restoredTabFocus<0 ||
       g_entries[(size_t)restoredTabFocus].path!=primaryBeforeSort) {
        DestroyWindow(window); return 16;
    }
    closeTab();
    if(g_tabs.size()!=1 || g_activeTab!=0 || g_current!=firstPath || g_showHidden) {
        DestroyWindow(window); return 7;
    }
    DestroyWindow(window);
    return 0;
}
static int runNavigationTreeSelfTest() {
    HWND window=CreateWindowW(L"WinHustWindow",L"WinHust navigation test",WS_OVERLAPPEDWINDOW,
                              0,0,900,600,nullptr,nullptr,g_instance,nullptr);
    if(!window) return 1;
    if(!g_sidebar) { DestroyWindow(window); return 2; }
    HTREEITEM quick=TreeView_GetRoot(g_sidebar);
    HTREEITEM thisPc=quick?TreeView_GetNextSibling(g_sidebar,quick):nullptr;
    if(!quick || !thisPc) { DestroyWindow(window); return 3; }
    wchar_t label[64]{};
    TVITEMW value{}; value.mask=TVIF_TEXT; value.hItem=quick; value.pszText=label; value.cchTextMax=64;
    if(!TreeView_GetItem(g_sidebar,&value) || wcscmp(label,L"Quick access")!=0) {
        DestroyWindow(window); return 4;
    }
    value={}; value.mask=TVIF_TEXT; value.hItem=thisPc; value.pszText=label; value.cchTextMax=64;
    if(!TreeView_GetItem(g_sidebar,&value) || wcscmp(label,L"This PC")!=0) {
        DestroyWindow(window); return 5;
    }
    HTREEITEM home=findNavigationItemForPath(g_current);
    NavigationItemData* homeData=navigationData(home);
    if(!home || !homeData || !sameNavigationPath(homeData->path,g_current)) {
        DestroyWindow(window); return 6;
    }
    HTREEITEM drive=TreeView_GetChild(g_sidebar,thisPc);
    NavigationItemData* driveData=navigationData(drive);
    if(!drive || !driveData || !driveData->driveRoot) { DestroyWindow(window); return 7; }
    const fs::path nested=driveData->path/L"WinHustNavigationTest"/L"child";
    if(findNavigationItemForPath(nested)!=drive) { DestroyWindow(window); return 8; }
    syncNavigationSelection();
    if(TreeView_GetSelection(g_sidebar)!=home) { DestroyWindow(window); return 9; }

    const fs::path original=g_current;
    const auto backBefore=g_backHistory;
    const auto forwardBefore=g_forwardHistory;
    navigateTo(original/L"__winhust_missing_navigation_test__");
    if(g_current!=original || g_backHistory!=backBefore || g_forwardHistory!=forwardBefore) {
        DestroyWindow(window); return 10;
    }
    g_backHistory={original/L"__winhust_missing_history_test__"};
    const auto invalidBack=g_backHistory;
    navigateBack();
    if(g_backHistory!=invalidBack || !g_forwardHistory.empty()) { DestroyWindow(window); return 11; }
    g_backHistory=backBefore;
    g_forwardHistory={original/L"__winhust_missing_history_test__"};
    const auto invalidForward=g_forwardHistory;
    navigateForward();
    if(g_forwardHistory!=invalidForward || g_backHistory!=backBefore) { DestroyWindow(window); return 12; }
    DestroyWindow(window);
    return 0;
}

static int runDirectoryWatchSelfTest() {
    wchar_t temp[MAX_PATH]{},tempFile[MAX_PATH]{};
    if(!GetTempPathW(MAX_PATH,temp) || !GetTempFileNameW(temp,L"WH",0,tempFile)) return 1;
    DeleteFileW(tempFile);
    if(!CreateDirectoryW(tempFile,nullptr)) return 2;
    const fs::path folder=tempFile;
    fs::path created;
    HWND window=CreateWindowW(L"WinHustWindow",L"WinHust directory watch test",WS_OVERLAPPEDWINDOW,
                              0,0,900,600,nullptr,nullptr,g_instance,nullptr);
    if(!window) { fs::remove_all(folder); return 3; }
    navigateTo(folder);
    bool initialScan=false;
    const ULONGLONG initialDeadline=GetTickCount64()+4000;
    while(GetTickCount64()<initialDeadline && !initialScan) {
        MSG message;
        while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
            TranslateMessage(&message); DispatchMessageW(&message);
        }
        wchar_t status[128]{};
        if(g_status) GetWindowTextW(g_status,status,128);
        initialScan=wcsstr(status,L"items")!=nullptr;
        Sleep(20);
    }
    if(!initialScan) {
        DestroyWindow(window); fs::remove_all(folder); return 4;
    }
    if(g_directoryWatchPath.empty() || g_directoryWatchPath!=g_current) {
        DestroyWindow(window); fs::remove_all(folder); return 7;
    }
    created=g_current/L"watch-created.txt";
    const uint64_t eventsBefore=g_directoryChangeEventCount.load();
    const uint64_t refreshesBefore=g_directoryRefreshCount.load();
    HANDLE file=CreateFileW(created.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE) { DestroyWindow(window); fs::remove_all(folder); return 5; }
    CloseHandle(file);

    bool discovered=false;
    const ULONGLONG deadline=GetTickCount64()+5000;
    while(GetTickCount64()<deadline && !discovered) {
        MSG message;
        while(PeekMessageW(&message,nullptr,0,0,PM_REMOVE)) {
            TranslateMessage(&message); DispatchMessageW(&message);
        }
        for(const auto& entry:g_entries) {
            if(sameNavigationPath(entry.path,created)) { discovered=true; break; }
        }
        Sleep(20);
    }
    const bool eventReceived=g_directoryChangeEventCount.load()>eventsBefore;
    const bool refreshed=g_directoryRefreshCount.load()>refreshesBefore;
    DestroyWindow(window);
    fs::remove_all(folder);
    if(!eventReceived) return 8;
    if(!refreshed) return 9;
    return discovered?0:6;
}

static int runFileOpsSelfTest() {
    wchar_t temp[MAX_PATH]{},tempFile[MAX_PATH]{};
    if(!GetTempPathW(MAX_PATH,temp) || !GetTempFileNameW(temp,L"WH",0,tempFile)) return 1;
    DeleteFileW(tempFile);
    if(!CreateDirectoryW(tempFile,nullptr)) return 2;
    fs::path folder=tempFile;
    if(!validLeafName(L"New folder") || validLeafName(L"..") ||
       validLeafName(L"bad/name") || validLeafName(L"CON.txt")) {
        fs::remove_all(folder); return 3;
    }
    fs::path created; std::wstring error;
    if(!createFolderNamed(folder,L"Created",created,error) || !fs::is_directory(created)) {
        fs::remove_all(folder); return 4;
    }
    fs::path original=folder/L"old.txt";
    HANDLE handle=CreateFileW(original.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(handle==INVALID_HANDLE_VALUE) { fs::remove_all(folder); return 5; }
    CloseHandle(handle);
    fs::path renamed;
    if(!renamePath(original,L"renamed.txt",renamed,error) || !fs::exists(renamed) || fs::exists(original)) {
        fs::remove_all(folder); return 6;
    }
    if(!pathIsWithin(created,folder) || pathIsWithin(folder,created)) { fs::remove_all(folder); return 7; }
    fs::path duplicate;
    if(createFolderNamed(folder,L"Created",duplicate,error)) { fs::remove_all(folder); return 8; }
    HGLOBAL block=buildDropFilesBlock({renamed,created});
    if(!block) { fs::remove_all(folder); return 9; }
    const UINT dropped=DragQueryFileW(reinterpret_cast<HDROP>(block),0xFFFFFFFF,nullptr,0);
    GlobalFree(block);
    if(dropped!=2) { fs::remove_all(folder); return 10; }
    fs::path propertiesTarget;
    std::wstring propertiesError;
    if(!resolvePropertiesTarget({},folder,propertiesTarget,propertiesError) ||
       propertiesTarget!=folder || !propertiesError.empty()) {
        fs::remove_all(folder); return 11;
    }
    if(!resolvePropertiesTarget({renamed},folder,propertiesTarget,propertiesError) ||
       propertiesTarget!=renamed || !propertiesError.empty()) {
        fs::remove_all(folder); return 12;
    }
    if(resolvePropertiesTarget({renamed,created},folder,propertiesTarget,propertiesError) ||
       propertiesError.empty()) {
        fs::remove_all(folder); return 13;
    }
    if(!includeFileByHiddenSetting(FILE_ATTRIBUTE_NORMAL,false) ||
       includeFileByHiddenSetting(FILE_ATTRIBUTE_HIDDEN,false) ||
       !includeFileByHiddenSetting(FILE_ATTRIBUTE_HIDDEN,true)) {
        fs::remove_all(folder); return 14;
    }
    fs::remove_all(folder);
    return 0;
}
static int runPhotoTransformSelfTest() {
    const std::vector<BYTE> original={
        1,2,3,4, 5,6,7,8,
        9,10,11,12, 13,14,15,16,
        17,18,19,20, 21,22,23,24
    };
    const std::vector<BYTE> clockwise={
        17,18,19,20, 9,10,11,12, 1,2,3,4,
        21,22,23,24, 13,14,15,16, 5,6,7,8
    };
    g_pixels=original; g_imageWidth=2; g_imageHeight=3;
    rotateImageClockwise();
    if(g_imageWidth!=3 || g_imageHeight!=2 || g_pixels!=clockwise) return 1;
    rotateImageCounterclockwise();
    const bool restored=g_imageWidth==2 && g_imageHeight==3 && g_pixels==original;
    g_pixels.clear(); g_imageWidth=0; g_imageHeight=0;
    return restored?0:2;
}
static int runPhotoNavigationSelfTest() {
    g_entries.clear();
    ScanEntry first; first.path=fs::path(L"C:\\photos\\first.jpg");
    ScanEntry text; text.path=fs::path(L"C:\\photos\\notes.txt");
    ScanEntry second; second.path=fs::path(L"C:\\photos\\second.png");
    ScanEntry folder; folder.path=fs::path(L"C:\\photos\\folder.jpg"); folder.isDirectory=true;
    g_entries.push_back(first);
    g_entries.push_back(text);
    g_entries.push_back(second);
    g_entries.push_back(folder);
    const bool valid=findAdjacentPhotoIndex(0,1)==2 &&
                     findAdjacentPhotoIndex(2,-1)==0 &&
                     findAdjacentPhotoIndex(0,-1)==-1 &&
                     findAdjacentPhotoIndex(2,1)==-1 &&
                     findAdjacentPhotoIndex(3,-1)==2;
    g_entries.clear();
    return valid?0:1;
}
static int runControlsSelfTest() {
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_BAR_CLASSES};
    if(!InitCommonControlsEx(&controls)) return 1;
    HWND parent=CreateWindowW(L"STATIC",L"WinHust control test",WS_POPUP,0,0,320,80,
                              nullptr,nullptr,g_instance,nullptr);
    if(!parent) return 2;
    HWND seek=CreateWindowExW(0,TRACKBAR_CLASSW,L"",WS_CHILD|WS_VISIBLE|TBS_HORZ,
                              8,8,220,28,parent,controlId(ID_SEEK),g_instance,nullptr);
    HWND volume=CreateWindowExW(0,TRACKBAR_CLASSW,L"",WS_CHILD|WS_VISIBLE|TBS_HORZ,
                                8,40,120,28,parent,controlId(ID_VOLUME),g_instance,nullptr);
    HWND speed=CreateWindowW(L"COMBOBOX",L"",WS_CHILD|WS_VISIBLE|CBS_DROPDOWNLIST|WS_VSCROLL,
                             140,8,90,160,parent,controlId(ID_SPEED),g_instance,nullptr);
    if(!seek || !volume || !speed) { DestroyWindow(parent); return 3; }
    populateSpeedCombo(speed);
    SendMessageW(seek,TBM_SETRANGE,TRUE,MAKELONG(0,1000));
    SendMessageW(volume,TBM_SETRANGE,TRUE,MAKELONG(0,100));
    SendMessageW(seek,TBM_SETPOS,TRUE,500);
    SendMessageW(volume,TBM_SETPOS,TRUE,75);
    SendMessageW(speed,CB_SETCURSEL,5,0);
    const bool valid=SendMessageW(seek,TBM_GETPOS,0,0)==500 &&
                     SendMessageW(volume,TBM_GETPOS,0,0)==75 &&
                     SendMessageW(speed,CB_GETCOUNT,0,0)==g_videoRateCount &&
                     SendMessageW(speed,CB_GETCURSEL,0,0)==5;
    DestroyWindow(parent);
    return valid?0:4;
}
static int runThumbnailSelfTest(const fs::path& path) {
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_LISTVIEW_CLASSES};
    if(!InitCommonControlsEx(&controls)) return 1;
    HBITMAP bitmap=nullptr;
    HRESULT hr=loadShellThumbnail(path,bitmap);
    if(FAILED(hr) || !bitmap) return 2;
    HIMAGELIST list=ImageList_Create(96,96,ILC_COLOR32,1,1);
    if(!list) { DeleteObject(bitmap); return 3; }
    const int index=ImageList_Add(list,bitmap,nullptr);
    DeleteObject(bitmap);
    const int count=ImageList_GetImageCount(list);
    ImageList_Destroy(list);
    return index>=0 && count==1?0:4;
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int show) {
    g_instance=h;
    HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    g_comReady=SUCCEEDED(com);
    int argc=0;
    LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    const bool tabsTest=argv && argc>=2 && _wcsicmp(argv[1],L"--tabs-test")==0;
    const bool navigationTest=argv && argc>=2 && _wcsicmp(argv[1],L"--navigation-test")==0;
    const bool directoryWatchTest=argv && argc>=2 && _wcsicmp(argv[1],L"--directory-watch-test")==0;
    if(argv && argc>=3 && _wcsicmp(argv[1],L"--wic-test")==0) {
        int result=runWicSelfTest(fs::path(argv[2]));
        LocalFree(argv);
        if(g_comReady) CoUninitialize();
        return result;
    }
    if(argv && argc>=3 && _wcsicmp(argv[1],L"--wic-async-test")==0) {
        int result=runWicAsyncSelfTest(fs::path(argv[2]));
        LocalFree(argv);
        if(g_comReady) CoUninitialize();
        return result;
    }
    if(argv && argc>=2 && _wcsicmp(argv[1],L"--listview-test")==0) { int result=runListViewSelfTest(); LocalFree(argv); if(g_comReady) CoUninitialize(); return result; }
    if(argv && argc>=2 && _wcsicmp(argv[1],L"--fileops-test")==0) { int result=runFileOpsSelfTest(); LocalFree(argv); if(g_comReady) CoUninitialize(); return result; }
    if(argv && argc>=3 && _wcsicmp(argv[1],L"--thumbnail-test")==0) { int result=runThumbnailSelfTest(fs::path(argv[2])); LocalFree(argv); if(g_comReady) CoUninitialize(); return result; }
    if(argv && argc>=2 && _wcsicmp(argv[1],L"--controls-test")==0) { int result=runControlsSelfTest(); LocalFree(argv); if(g_comReady) CoUninitialize(); return result; }
    if(argv && argc>=2 && _wcsicmp(argv[1],L"--photo-nav-test")==0) { int result=runPhotoNavigationSelfTest(); LocalFree(argv); if(g_comReady) CoUninitialize(); return result; }
    if(argv && argc>=2 && _wcsicmp(argv[1],L"--photo-transform-test")==0) { int result=runPhotoTransformSelfTest(); LocalFree(argv); if(g_comReady) CoUninitialize(); return result; }
    if(argv && argc>=2 && _wcsicmp(argv[1],L"--mf-test")==0) {
        int result=runMfSelfTest();
        LocalFree(argv);
        if(g_comReady) CoUninitialize();
        return result;
    }
    if(argv) LocalFree(argv);
    INITCOMMONCONTROLSEX controls{sizeof(controls),ICC_LISTVIEW_CLASSES|ICC_TAB_CLASSES|ICC_BAR_CLASSES|ICC_TREEVIEW_CLASSES};
    if(!InitCommonControlsEx(&controls)) { if(g_comReady) CoUninitialize(); return 9; }
    HRESULT mf=MFStartup(MF_VERSION,MFSTARTUP_FULL);
    g_mfReady=SUCCEEDED(mf);
    WNDCLASSW preview{}; preview.hInstance=h; preview.lpfnWndProc=previewProc;
    preview.lpszClassName=L"WinHustPreviewPane"; preview.hCursor=LoadCursor(nullptr,IDC_ARROW);
    preview.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&preview);
    WNDCLASSW wc{}; wc.hInstance=h; wc.lpfnWndProc=mainProc; wc.lpszClassName=L"WinHustWindow";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    if(!RegisterClassW(&wc)) return 1;
    if(tabsTest) { int result=runTabsSelfTest(); if(g_mfReady) MFShutdown(); if(g_comReady) CoUninitialize(); return result; }
    if(navigationTest) { int result=runNavigationTreeSelfTest(); if(g_mfReady) MFShutdown(); if(g_comReady) CoUninitialize(); return result; }
    if(directoryWatchTest) { int result=runDirectoryWatchSelfTest(); if(g_mfReady) MFShutdown(); if(g_comReady) CoUninitialize(); return result; }
    HWND w=CreateWindowW(wc.lpszClassName,L"WinHust | Files, Photos & Videos",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1100,720,nullptr,nullptr,h,nullptr);
    if(!w) return 2;
    g_main=w; ShowWindow(w,show); UpdateWindow(w); SetFocus(g_list);
    MSG msg; while(GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    if(g_mfReady) MFShutdown();
    if(g_comReady) CoUninitialize();
    return 0;
}
