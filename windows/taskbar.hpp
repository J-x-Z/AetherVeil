// SPDX-License-Identifier: MIT
#pragma once
#include "desktop.hpp"
#include "taskbar_layout.hpp"
#include <xamlom.h>
#include <bcrypt.h>
#include "glass_id.h"

namespace veilbar {
inline std::wstring materialPath(){
    wchar_t file[MAX_PATH]{};
    DWORD n=GetModuleFileNameW(nullptr,file,MAX_PATH);
    if(!n||n>=MAX_PATH)return {};
    std::wstring path=file;
    path.resize(path.find_last_of(L'\\')+1);
    path+=L"AetherVeil.Glass." VEIL_GLASS_ID L".dll";
    return path.size()<MAX_PATH?path:std::wstring{};
}
// Only the exact companion built with this executable may supply the brush.
// Hold the verified file open for reading until Windows has opened it.
struct Companion {
    std::wstring path=materialPath();
    HANDLE file=INVALID_HANDLE_VALUE;
    Companion()=default;
    Companion(const Companion&)=delete;
    ~Companion(){if(file!=INVALID_HANDLE_VALUE)CloseHandle(file);}
    bool verify(){
        if(path.empty())return false;
        file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
        if(file==INVALID_HANDLE_VALUE)return false;
        BY_HANDLE_FILE_INFORMATION info{};
        if(!GetFileInformationByHandle(file,&info)||(info.dwFileAttributes&(FILE_ATTRIBUTE_REPARSE_POINT|FILE_ATTRIBUTE_DIRECTORY))||
           info.nFileSizeHigh||info.nFileSizeLow==0||info.nFileSizeLow>4*1024*1024)return false;
        std::vector<BYTE> bytes(info.nFileSizeLow);DWORD read=0;
        if(!ReadFile(file,bytes.data(),info.nFileSizeLow,&read,nullptr)||read!=info.nFileSizeLow)return false;
        BYTE digest[32]{};
        if(BCryptHash(BCRYPT_SHA256_ALG_HANDLE,nullptr,0,bytes.data(),read,digest,sizeof(digest))<0)return false;
        constexpr wchar_t digits[]=L"0123456789ABCDEF";
        for(int i=0;i<32;i++)
            if(VEIL_GLASS_ID[i*2]!=digits[digest[i]>>4]||VEIL_GLASS_ID[i*2+1]!=digits[digest[i]&15])return false;
        return true;
    }
};
// Explorer can retain a mapped library until sign-out. Keep upgrades and
// removal per-user, without having to restart Explorer or queue a reboot.
inline bool retireMaterial(){
    auto path=materialPath();if(path.empty())return false;
    if(DeleteFileW(path.c_str())||GetLastError()==ERROR_FILE_NOT_FOUND)return true;
    wchar_t folder[MAX_PATH]{},temp[MAX_PATH]{};
    DWORD n=GetTempPathW(MAX_PATH,folder);
    if(!n||n>=MAX_PATH||!GetTempFileNameW(folder,L"AVg",0,temp))return false;
    if(MoveFileExW(path.c_str(),temp,MOVEFILE_REPLACE_EXISTING))return true;
    DeleteFileW(temp);return false;
}
inline HRESULT openGlass(const std::shared_ptr<Channel> &channel){
    Companion module;
    if(!module.verify())return HRESULT_FROM_WIN32(ERROR_INVALID_DATA);
    if(channel->done()||channel->bar!=primaryBar())return E_ABORT;
    static HMODULE xaml=LoadLibraryExW(L"Windows.UI.Xaml.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    auto start=xaml?reinterpret_cast<decltype(&InitializeXamlDiagnosticsEx)>(GetProcAddress(xaml,"InitializeXamlDiagnosticsEx")):nullptr;
    if(!start)return E_NOINTERFACE;
    return start(L"VisualDiagConnection1",ownerOf(channel->bar),nullptr,module.path.c_str(),glassClass,nullptr);
}
struct GlassTaskbar {
    std::shared_ptr<Feed> feed;
    std::shared_ptr<Channel> link;
    bool enabled=false;
    Geometry sent[maxBars]{};
    ULONGLONG started=0,retry=0,previousStart=0;
    int failures=0;
    DWORD lastShell=0;
    bool blocked=false;
    bool active()const{return link&&(link->data->active&1);}
    bool unavailable()const{return blocked||failures>=3;}
    void drop(){
        if(link)link->stop();
        link.reset();for(auto &g:sent)g={};
    }
    void stop(){
        if(feed){SetEvent(feed->quit);feed.reset();}
        drop();retry=0;failures=0;
        if(!enabled){blocked=false;lastShell=0;previousStart=0;}
    }
    ~GlassTaskbar(){stop();}
    bool start(){
        if(feed)return true;
        if(!windows11())return false;
        auto next=std::make_shared<Feed>();
        if(!next->quit)return false;
        try{std::thread(Feed::collect,next).detach();}catch(...){return false;}
        feed=std::move(next);return true;
    }
    bool sendFrame(const Model &model,const Snapshot &next,bool hidden){
        auto &s=*link->data;
        int count=int(next.bars.size()),total=0;
        Geometry areas[maxBars]{};
        bool same=s.count==count&&bool(s.light)==next.light&&wasMotion==next.motion&&wasDim==model.dim;
        for(int i=0;i<count;i++){
            auto &g=areas[i];g=geometry(next.bars[i].shape);
            if(!g.valid())return false;
            total+=g.pixels();if(total>maxPixels)return false;
            if(s.count&&s.views[i].identity!=uint64_t(next.bars[i].bar))return false;
            if(!(g==sent[i]))same=false;
        }
        bool idle=hidden||model.frozen||!next.motion;
        s.asleep=idle;
        if(idle&&same)return true;
        float q[80]{};
        if(loom_field(next.motion?fmod(model.phase(),120.):0.,q)!=0)return false;
        // Rendering is done outside the guard. Explorer only copies complete
        // frames and never waits for a busy or terminating wallpaper process.
        packed.resize(total);
        int off=0;
        for(int i=0;i<count;i++){
            paint(areas[i],packed.data()+off,q,next.motion,model.dim);
            off+=areas[i].pixels();
        }
        FrameGuard guard(&s);
        if(!guard)return s.serial!=0;
        s.light=next.light;
        off=0;
        for(int i=0;i<count;i++){
            if(!s.count)s.views[i].identity=uint64_t(next.bars[i].bar);
            s.views[i].area=sent[i]=areas[i];s.views[i].offset=off;
            off+=areas[i].pixels();
        }
        if(!s.count)s.count=count;
        memcpy(s.pixels,packed.data(),total*sizeof(uint32_t));
        wasMotion=next.motion;wasDim=model.dim;
        InterlockedIncrement(&s.serial);return true;
    }
    std::vector<uint32_t> packed;
    bool wasMotion=true,wasDim=false;
    void tick(const Model &model){
        if(!feed||!enabled||blocked)return;
        ULONGLONG now=GetTickCount64();
        if(now<retry)return;
        Snapshot next;
        {
            std::lock_guard<std::mutex> lock(feed->mutex);
            if(feed->updated&&now<=feed->updated+5000)next=feed->layout;
        }
        if(next.bars.empty()||next.bars.size()>maxBars){drop();return;}
        bool hidden=true;
        for(const auto &layout:next.bars){
            RECT r{};MONITORINFO m{};m.cbSize=sizeof(m);
            if(!GetWindowRect(layout.bar,&r)||r.right-r.left!=layout.shape.w||r.bottom-r.top!=layout.shape.h||
               !GetMonitorInfoW(MonitorFromWindow(layout.bar,MONITOR_DEFAULTTONEAREST),&m)){drop();return;}
            if(IsWindowVisible(layout.bar)&&r.top<m.rcMonitor.bottom-3)hidden=false;
        }
        HWND main=next.bars.front().bar;
        DWORD shell=ownerOf(main);
        if(!shell){drop();return;}
        if(lastShell&&lastShell!=shell){
            // A shell which exits immediately after activation must not be
            // placed in an automatic re-attachment loop.
            if(now-previousStart<30000){blocked=true;drop();return;}
            drop();failures=0;
        }
        if(link){
            auto &s=*link->data;
            if(link->bar!=main||link->done()||int(next.bars.size())!=s.count){drop();return;}
            if(s.issue||(!(s.active&1)&&now-started>6000)){
                ++failures;retry=now+2000*failures;drop();return;
            }
            if(s.active&&now-started>10000)failures=0;
        }
        if(failures>=3)return;
        bool creating=!link;
        if(creating){
            link=std::make_shared<Channel>();
            if(!link->connect(true)){link.reset();retry=now+350;return;}
        }
        link->beat();
        if(!sendFrame(model,next,hidden)){drop();return;}
        if(creating){
            started=previousStart=now;lastShell=shell;
            try{
                std::thread([connection=link]()noexcept{
                    HRESULT init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
                    HRESULT result=init;
                    try{if(SUCCEEDED(init))result=openGlass(connection);}catch(...){result=E_FAIL;}
                    if(FAILED(result))connection->data->issue=result;
                    if(SUCCEEDED(init))CoUninitialize();
                }).detach();
            }catch(...){drop();blocked=true;}
        }
    }
};
} // namespace veilbar
