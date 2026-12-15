#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <shlobj.h>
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

#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "mfplay.lib")
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "shell32.lib")

namespace fs = std::filesystem;
static constexpr int ID_FILES=100, ID_PHOTOS=101, ID_VIDEOS=102, ID_UP=103;
static constexpr int ID_GO=104, ID_OPEN=105, ID_DELETE=106, ID_COPY=107;
static constexpr int ID_ADDRESS=200, ID_SEARCH=202, ID_LIST=201;
static int getX(LPARAM p) { return (int)(short)LOWORD(p); }
static int getY(LPARAM p) { return (int)(short)HIWORD(p); }
static HMENU controlId(int id) { return reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)); }
static constexpr int CMD_ZOOM_IN=300, CMD_ZOOM_OUT=301, CMD_FIT=302, CMD_ACTUAL=303, CMD_ROTATE=304, CMD_PLAY_PAUSE=310, CMD_STOP=311;
static constexpr int CMD_BACK=320, CMD_FORWARD=321, CMD_NAV_UP=322, CMD_SLIDESHOW=323;
static constexpr UINT_PTR TIMER_SLIDESHOW=77;
static constexpr UINT WM_PLAYER_READY=WM_APP+7;
static constexpr UINT WM_SCAN_COMPLETE=WM_APP+8;
static constexpr UINT WM_IMAGE_COMPLETE=WM_APP+9;

HWND g_main=nullptr, g_list=nullptr, g_address=nullptr, g_search=nullptr, g_status=nullptr, g_preview=nullptr;
HINSTANCE g_instance=nullptr;
struct ScanEntry { fs::path path; bool isDirectory=false; uintmax_t size=0; bool hasSize=false; };
struct ScanResult { uint64_t generation=0; std::vector<ScanEntry> entries; bool truncated=false; bool failed=false; };
struct ImageResult { uint64_t generation=0; fs::path path; HRESULT hr=E_FAIL; UINT width=0,height=0; std::vector<BYTE> pixels; };
fs::path g_current;
std::vector<ScanEntry> g_entries;
std::vector<fs::path> g_backHistory, g_forwardHistory;
std::atomic<uint64_t> g_scanGeneration{0};
std::atomic<uint64_t> g_imageGeneration{0};
WNDPROC g_oldListProc=nullptr;
int g_mode=0;
std::wstring g_searchText;
std::vector<BYTE> g_pixels;
UINT g_imageWidth=0, g_imageHeight=0;
std::wstring g_previewText=L"Select a photo or video to preview";
IMFPMediaPlayer* g_player=nullptr;
bool g_comReady=false, g_mfReady=false, g_videoPlaying=false, g_videoLoaded=false;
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
static void stopPlayer() {
    if(g_player) { g_player->Stop(); g_player->ClearMediaItem(); }
    g_videoPlaying=false; g_videoLoaded=false;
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
static HRESULT decodeWicImage(const fs::path& path,std::vector<BYTE>& decoded,UINT& width,UINT& height) {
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
    std::vector<BYTE> decoded; UINT width=0,height=0;
    HRESULT hr=decodeWicImage(path,decoded,width,height);
    if(FAILED(hr)) {
        clearPreview(L"Could not decode this image. It may need a Windows codec.");
        statusText(L"Image preview failed. Double-click to open with another app.");
        return false;
    }
    g_pixels=std::move(decoded); g_imageWidth=width; g_imageHeight=height;
    g_zoom=1.0; g_panX=0.0; g_panY=0.0;
    g_previewText=path.filename().wstring();
    if(g_preview) InvalidateRect(g_preview,nullptr,TRUE);
    statusText(path.filename().wstring()+L" | "+std::to_wstring(width)+L" x "+std::to_wstring(height));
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
                result->hr=decodeWicImage(path,result->pixels,result->width,result->height);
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
    LRESULT index=SendMessageW(g_list,LB_GETCURSEL,0,0);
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
static void refresh(fs::path p) {
    stopSlideshow();
    std::error_code ec;
    if(!fs::is_directory(p,ec)) { statusText(L"Folder unavailable or access denied"); return; }
    g_current=fs::weakly_canonical(p,ec);
    if(ec) g_current=p;
    SetWindowTextW(g_address,g_current.c_str());
    SendMessageW(g_list,LB_RESETCONTENT,0,0);
    g_entries.clear();
    clearPreview(L"Scanning folder...");
    const uint64_t generation=++g_scanGeneration;
    const fs::path folder=g_current;
    const int mode=g_mode;
    const std::wstring query=g_searchText;
    const HWND target=g_main;
    statusText(L"Scanning folder...");
    try {
        std::thread([generation,folder,mode,query,target]() {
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
                if(!query.empty() && lower(q.filename().wstring()).find(lower(query))==std::wstring::npos) continue;
                ScanEntry entry; entry.path=q; entry.isDirectory=dir;
                if(!dir) {
                    std::error_code sizeError;
                    entry.size=fs::file_size(q,sizeError);
                    entry.hasSize=!sizeError;
                }
                result->entries.push_back(std::move(entry));
                if(result->entries.size()>=100000) { result->truncated=true; break; }
            }
            if(g_scanGeneration.load()!=generation) return;
            result->failed=bool(error);
            std::sort(result->entries.begin(),result->entries.end(),[](const ScanEntry& a,const ScanEntry& b) {
                if(a.isDirectory!=b.isDirectory) return a.isDirectory>b.isDirectory;
                return lower(a.path.filename().wstring())<lower(b.path.filename().wstring());
            });
            ScanResult* completed=result.release();
            if(!PostMessageW(target,WM_SCAN_COMPLETE,0,reinterpret_cast<LPARAM>(completed))) delete completed;
        }).detach();
    } catch(const std::exception&) {
        statusText(L"Could not start background folder scan");
    }
}
class PlayerCallback final : public IMFPMediaPlayerCallback {
    volatile LONG refs=1;
public:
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
        if(!event || FAILED(event->hrEvent) || !g_player) return;
        if(event->eEventType==MFP_EVENT_TYPE_MEDIAITEM_CREATED) {
            auto* created=reinterpret_cast<MFP_MEDIAITEM_CREATED_EVENT*>(event);
            if(created->pMediaItem) g_player->SetMediaItem(created->pMediaItem);
        } else if(event->eEventType==MFP_EVENT_TYPE_MEDIAITEM_SET) {
            if(SUCCEEDED(g_player->Play())) { g_videoPlaying=true; g_videoLoaded=true; if(g_preview) InvalidateRect(g_preview,nullptr,TRUE); }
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
static int runMfSelfTest() {
    HRESULT startup=MFStartup(MF_VERSION,MFSTARTUP_FULL);
    if(FAILED(startup)) return 1;
    HWND target=CreateWindowExW(0,L"STATIC",L"WinHust MF test",WS_POPUP,
                                0,0,16,16,nullptr,nullptr,g_instance,nullptr);
    if(!target) { MFShutdown(); return 2; }
    auto* callback=new(std::nothrow) PlayerCallback();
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
    InvalidateRect(g_preview,nullptr,TRUE);
    statusText(L"Rotated photo 90 degrees clockwise");
}
static void stopSlideshow() {
    if(g_main) KillTimer(g_main,TIMER_SLIDESHOW);
    g_slideshow=false;
}
static void slideshowTick() {
    if(!g_slideshow || g_imageLoading || g_entries.empty()) return;
    LRESULT selected=SendMessageW(g_list,LB_GETCURSEL,0,0);
    const int count=(int)g_entries.size();
    const int start=selected<0?-1:(int)selected;
    for(int step=1;step<=count;step++) {
        const int index=(start+step+count)%count;
        const ScanEntry& item=g_entries[(size_t)index];
        if(!item.isDirectory && imageExt(item.path.extension().wstring())) {
            SendMessageW(g_list,LB_SETCURSEL,index,0);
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
    if(SendMessageW(g_list,LB_GETCURSEL,0,0)<0) slideshowTick();
}
static void toggleSlideshow() {
    if(g_slideshow) { stopSlideshow(); statusText(L"Slideshow stopped"); }
    else startSlideshow();
}
static void toggleVideoPlayback() {
    if(!g_player) { statusText(L"Open a video first"); return; }
    HRESULT hr=g_videoPlaying?g_player->Pause():g_player->Play();
    if(SUCCEEDED(hr)) g_videoPlaying=!g_videoPlaying;
    else statusText(L"Playback command failed");
}
static void stopVideoPlayback() {
    if(!g_player) return;
    if(SUCCEEDED(g_player->Stop())) g_videoPlaying=false;
}
static bool playVideo(const fs::path& path) {
    clearPreview(L"Opening video...");
    if(!g_mfReady) { statusText(L"Media Foundation could not initialize on this PC."); return false; }
    if(!g_player) {
        auto* callback=new(std::nothrow) PlayerCallback();
        if(!callback) return false;
        HRESULT hr=MFPCreateMediaPlayer(nullptr,FALSE,MFP_OPTION_NONE,callback,g_preview,&g_player);
        callback->Release();
        if(FAILED(hr)) { g_player=nullptr; statusText(L"Could not create the Windows media player."); return false; }
    } else {
        g_player->Stop();
        g_player->ClearMediaItem();
        g_videoPlaying=false; g_videoLoaded=false;
    }
    HRESULT hr=g_player->CreateMediaItemFromURL(path.c_str(),TRUE,0,nullptr);
    if(FAILED(hr)) {
        statusText(L"Windows Media Foundation could not open this video. Try another codec.");
        return false;
    }
    g_previewText=path.filename().wstring();
    statusText(L"Opening video with Windows Media Foundation...");
    InvalidateRect(g_preview,nullptr,TRUE);
    return true;
}
static void navigateTo(const fs::path& requested) {
    std::error_code ec;
    fs::path target=fs::weakly_canonical(requested,ec);
    if(ec) target=requested;
    if(!g_current.empty() && target!=g_current) {
        g_backHistory.push_back(g_current);
        if(g_backHistory.size()>128) g_backHistory.erase(g_backHistory.begin());
        g_forwardHistory.clear();
    }
    refresh(target);
}
static void navigateBack() {
    if(g_backHistory.empty()) { statusText(L"No previous folder"); return; }
    g_forwardHistory.push_back(g_current);
    fs::path target=g_backHistory.back(); g_backHistory.pop_back();
    refresh(target);
}
static void navigateForward() {
    if(g_forwardHistory.empty()) { statusText(L"No next folder"); return; }
    g_backHistory.push_back(g_current);
    fs::path target=g_forwardHistory.back(); g_forwardHistory.pop_back();
    refresh(target);
}
static LRESULT CALLBACK listProc(HWND w,UINT m,WPARAM a,LPARAM b) {
    if(m==WM_CONTEXTMENU) {
        POINT pt{getX(b),getY(b)};
        if(pt.x==-1 && pt.y==-1) GetCursorPos(&pt);
        POINT local=pt; ScreenToClient(w,&local);
        LRESULT hit=SendMessageW(w,LB_ITEMFROMPOINT,0,MAKELPARAM(local.x,local.y));
        if(HIWORD(hit)==0) {
            SendMessageW(w,LB_SETCURSEL,LOWORD(hit),0);
            showSelection();
        }
        HMENU menu=CreatePopupMenu();
        AppendMenuW(menu,MF_STRING,ID_OPEN,L"Open");
        AppendMenuW(menu,MF_STRING,ID_COPY,L"Copy path");
        AppendMenuW(menu,MF_STRING,ID_DELETE,L"Move to Recycle Bin");
        TrackPopupMenu(menu,TPM_RIGHTBUTTON|TPM_LEFTALIGN,pt.x,pt.y,0,g_main,nullptr);
        DestroyMenu(menu);
        return 0;
    }
    return g_oldListProc?CallWindowProcW(g_oldListProc,w,m,a,b):DefWindowProcW(w,m,a,b);
}
static void openSelected() {
    LRESULT index=SendMessageW(g_list,LB_GETCURSEL,0,0);
    if(index<0||(size_t)index>=g_entries.size()) return;
    const fs::path path=g_entries[(size_t)index].path;
    std::error_code ec;
    if(fs::is_directory(path,ec)) navigateTo(path);
    else if(videoExt(path.extension().wstring())) playVideo(path);
    else ShellExecuteW(g_main,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL);
}
static void recycleSelected() {
    LRESULT index=SendMessageW(g_list,LB_GETCURSEL,0,0);
    if(index<0||(size_t)index>=g_entries.size()) return;
    const fs::path path=g_entries[(size_t)index].path;
    std::wstring prompt=L"Move this item to the Recycle Bin?\n\n"+path.filename().wstring();
    if(MessageBoxW(g_main,prompt.c_str(),L"WinHust",MB_YESNO|MB_ICONWARNING)!=IDYES) return;
    std::wstring from=path.wstring(); from.push_back(L'\0'); from.push_back(L'\0');
    SHFILEOPSTRUCTW op{}; op.hwnd=g_main; op.wFunc=FO_DELETE; op.pFrom=from.c_str();
    op.fFlags=FOF_ALLOWUNDO|FOF_NOCONFIRMATION|FOF_NOERRORUI|FOF_SILENT;
    int result=SHFileOperationW(&op);
    if(result!=0||op.fAnyOperationsAborted) statusText(L"Delete failed or was cancelled.");
    else refresh(g_current);
}
static void copySelectedPath() {
    LRESULT index=SendMessageW(g_list,LB_GETCURSEL,0,0);
    if(index<0||(size_t)index>=g_entries.size()) return;
    if(!OpenClipboard(g_main)) return;
    EmptyClipboard();
    const std::wstring value=g_entries[(size_t)index].path.wstring();
    HGLOBAL memory=GlobalAlloc(GMEM_MOVEABLE,(value.size()+1)*sizeof(wchar_t));
    if(memory) {
        void* p=GlobalLock(memory);
        if(p) { memcpy(p,value.c_str(),(value.size()+1)*sizeof(wchar_t)); GlobalUnlock(memory); SetClipboardData(CF_UNICODETEXT,memory); }
        else GlobalFree(memory);
    }
    CloseClipboard();
    statusText(L"Path copied to clipboard");
}
static void layout(HWND w,int width,int height) {
    MoveWindow(g_address,10,50,max(100,width-210),28,TRUE);
    MoveWindow(GetDlgItem(w,ID_GO),width-190,50,180,28,TRUE);
    MoveWindow(g_search,width-300,10,290,28,TRUE);
    int bodyTop=88, bodyHeight=max(80,height-126), listWidth=max(220,width*42/100);
    MoveWindow(g_list,10,bodyTop,listWidth,bodyHeight,TRUE);
    MoveWindow(g_preview,listWidth+20,bodyTop,max(100,width-listWidth-30),bodyHeight,TRUE);
    MoveWindow(g_status,10,height-28,max(100,width-20),22,TRUE);
}
static LRESULT CALLBACK previewProc(HWND w,UINT m,WPARAM a,LPARAM b) {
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
        HMENU bar=CreateMenu(); HMENU view=CreatePopupMenu(); HMENU playback=CreatePopupMenu(); HMENU navigation=CreatePopupMenu();
        AppendMenuW(navigation,MF_STRING,CMD_BACK,L"Back");
        AppendMenuW(navigation,MF_STRING,CMD_FORWARD,L"Forward");
        AppendMenuW(navigation,MF_STRING,CMD_NAV_UP,L"Up");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)navigation,L"Navigate");
        AppendMenuW(view,MF_STRING,CMD_ZOOM_IN,L"Zoom in\t+");
        AppendMenuW(view,MF_STRING,CMD_ZOOM_OUT,L"Zoom out\t-");
        AppendMenuW(view,MF_STRING,CMD_FIT,L"Fit to window\t0");
        AppendMenuW(view,MF_STRING,CMD_ACTUAL,L"Actual size\t1");
        AppendMenuW(view,MF_STRING,CMD_ROTATE,L"Rotate clockwise\tR");
        AppendMenuW(view,MF_STRING,CMD_SLIDESHOW,L"Start / Stop slideshow\tF5");
        AppendMenuW(playback,MF_STRING,CMD_PLAY_PAUSE,L"Play / Pause\tSpace");
        AppendMenuW(playback,MF_STRING,CMD_STOP,L"Stop\tEsc");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)view,L"View");
        AppendMenuW(bar,MF_POPUP,(UINT_PTR)playback,L"Playback");
        SetMenu(w,bar);
        const wchar_t* names[]={L"Files",L"Photos",L"Videos",L"Up",L"Open",L"Recycle",L"Copy path"};
        const int ids[]={ID_FILES,ID_PHOTOS,ID_VIDEOS,ID_UP,ID_OPEN,ID_DELETE,ID_COPY};
        for(int i=0;i<7;i++) CreateWindowW(L"BUTTON",names[i],WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,10+i*88,10,82,28,w,controlId(ids[i]),g_instance,nullptr);
        g_address=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,10,50,700,28,w,controlId(ID_ADDRESS),g_instance,nullptr);
        CreateWindowW(L"BUTTON",L"Go",WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,720,50,180,28,w,controlId(ID_GO),g_instance,nullptr);
        g_search=CreateWindowW(L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_BORDER|ES_AUTOHSCROLL,720,10,290,28,w,controlId(ID_SEARCH),g_instance,nullptr);
        g_list=CreateWindowW(L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT|LBS_HASSTRINGS,10,88,380,450,w,controlId(ID_LIST),g_instance,nullptr);
        g_oldListProc=reinterpret_cast<WNDPROC>(SetWindowLongPtrW(g_list,GWLP_WNDPROC,reinterpret_cast<LONG_PTR>(listProc)));
        g_preview=CreateWindowW(L"WinHustPreviewPane",L"",WS_CHILD|WS_VISIBLE|WS_BORDER,400,88,500,450,w,nullptr,g_instance,nullptr);
        g_status=CreateWindowW(L"STATIC",L"Ready",WS_CHILD|WS_VISIBLE,10,590,900,22,w,nullptr,g_instance,nullptr);
        wchar_t home[MAX_PATH];
        if(SUCCEEDED(SHGetFolderPathW(nullptr,CSIDL_PROFILE,nullptr,0,home))) refresh(home); else refresh(L"C:\\");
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
        statusText(result->path.filename().wstring()+L" | "+std::to_wstring(g_imageWidth)+L" x "+std::to_wstring(g_imageHeight));
        return 0;
    }
    case WM_SCAN_COMPLETE: {
        std::unique_ptr<ScanResult> result(reinterpret_cast<ScanResult*>(b));
        if(!result || result->generation!=g_scanGeneration.load()) return 0;
        g_entries=std::move(result->entries);
        SendMessageW(g_list,LB_RESETCONTENT,0,0);
        for(const auto& item:g_entries) {
            std::wstring label=(item.isDirectory?L"[Folder] ":L"")+item.path.filename().wstring();
            if(!item.isDirectory && item.hasSize) label+=L"   ("+std::to_wstring(item.size/1024)+L" KB)";
            SendMessageW(g_list,LB_ADDSTRING,0,(LPARAM)label.c_str());
        }
        std::wstring message=std::to_wstring(g_entries.size())+L" items";
        if(result->truncated) message+=L" (first 100,000 shown)";
        if(result->failed) message+=L" | Some entries could not be read";
        statusText(message);
        return 0;
    }
    case WM_TIMER:
        if(a==TIMER_SLIDESHOW) { slideshowTick(); return 0; }
        break;
    case WM_SIZE: layout(w,LOWORD(b),HIWORD(b)); return 0;
    case WM_COMMAND: {
        int id=LOWORD(a), code=HIWORD(a);
        if(id==CMD_ZOOM_IN) zoomBy(1.25);
        else if(id==CMD_ZOOM_OUT) zoomBy(0.8);
        else if(id==CMD_FIT) fitImage();
        else if(id==CMD_ACTUAL) actualImageSize();
        else if(id==CMD_ROTATE) rotateImageClockwise();
        else if(id==CMD_SLIDESHOW) toggleSlideshow();
        else if(id==CMD_PLAY_PAUSE) toggleVideoPlayback();
        else if(id==CMD_STOP) stopVideoPlayback();
        else if(id==CMD_BACK) navigateBack();
        else if(id==CMD_FORWARD) navigateForward();
        else if(id==CMD_NAV_UP) { auto p=g_current.parent_path(); if(!p.empty()) navigateTo(p); }
        else if(id==ID_FILES||id==ID_PHOTOS||id==ID_VIDEOS) { g_mode=id-ID_FILES; refresh(g_current); }
        else if(id==ID_UP) { auto p=g_current.parent_path(); if(!p.empty()) navigateTo(p); }
        else if(id==ID_GO) { int n=GetWindowTextLengthW(g_address); std::wstring p((size_t)n+1,L'\0'); GetWindowTextW(g_address,p.data(),n+1); p.resize(n); navigateTo(p); }
        else if(id==ID_OPEN) openSelected();
        else if(id==ID_DELETE) recycleSelected();
        else if(id==ID_COPY) copySelectedPath();
        else if(id==ID_SEARCH&&code==EN_CHANGE) { int n=GetWindowTextLengthW(g_search); std::wstring q((size_t)n+1,L'\0'); GetWindowTextW(g_search,q.data(),n+1); q.resize(n); g_searchText=q; refresh(g_current); }
        else if(id==ID_LIST&&code==LBN_SELCHANGE) showSelection();
        else if(id==ID_LIST&&code==LBN_DBLCLK) openSelected();
        return 0;
    }
    case WM_KEYDOWN:
        if(a==VK_SPACE) { toggleVideoPlayback(); return 0; }
        if(a==VK_ESCAPE) { stopVideoPlayback(); return 0; }
        if(a=='R') { rotateImageClockwise(); return 0; }
        if(a=='+' || a==VK_ADD) { zoomBy(1.25); return 0; }
        if(a=='-' || a==VK_SUBTRACT) { zoomBy(0.8); return 0; }
        if(a=='0') { fitImage(); return 0; }
        if(a=='1') { actualImageSize(); return 0; }
        if(a==VK_F5) { toggleSlideshow(); return 0; }
        break;
    case WM_CTLCOLORLISTBOX: case WM_CTLCOLOREDIT: case WM_CTLCOLORSTATIC: {
        HDC dc=(HDC)a; SetTextColor(dc,RGB(238,238,238)); SetBkColor(dc,RGB(24,24,24));
        static HBRUSH brush=CreateSolidBrush(RGB(24,24,24)); return (LRESULT)brush;
    }
    case WM_DESTROY:
        stopSlideshow();
        ++g_scanGeneration; ++g_imageGeneration;
        if(g_player) { g_player->Stop(); g_player->Shutdown(); g_player->Release(); g_player=nullptr; }
        PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(w,m,a,b);
}
int WINAPI wWinMain(HINSTANCE h,HINSTANCE,LPWSTR,int show) {
    g_instance=h;
    HRESULT com=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    g_comReady=SUCCEEDED(com);
    int argc=0;
    LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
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
    if(argv && argc>=2 && _wcsicmp(argv[1],L"--mf-test")==0) {
        int result=runMfSelfTest();
        LocalFree(argv);
        if(g_comReady) CoUninitialize();
        return result;
    }
    if(argv) LocalFree(argv);
    HRESULT mf=MFStartup(MF_VERSION,MFSTARTUP_FULL);
    g_mfReady=SUCCEEDED(mf);
    WNDCLASSW preview{}; preview.hInstance=h; preview.lpfnWndProc=previewProc;
    preview.lpszClassName=L"WinHustPreviewPane"; preview.hCursor=LoadCursor(nullptr,IDC_ARROW);
    preview.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH); RegisterClassW(&preview);
    WNDCLASSW wc{}; wc.hInstance=h; wc.lpfnWndProc=mainProc; wc.lpszClassName=L"WinHustWindow";
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);
    if(!RegisterClassW(&wc)) return 1;
    HWND w=CreateWindowW(wc.lpszClassName,L"WinHust | Files, Photos & Videos",
        WS_OVERLAPPEDWINDOW,CW_USEDEFAULT,CW_USEDEFAULT,1100,720,nullptr,nullptr,h,nullptr);
    if(!w) return 2;
    g_main=w; ShowWindow(w,show); UpdateWindow(w);
    MSG msg; while(GetMessageW(&msg,nullptr,0,0)>0) { TranslateMessage(&msg); DispatchMessageW(&msg); }
    if(g_mfReady) MFShutdown();
    if(g_comReady) CoUninitialize();
    return 0;
}
