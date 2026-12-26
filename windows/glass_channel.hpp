// SPDX-License-Identifier: MIT
#pragma once
#include "glass_material.hpp"
#include <cstdint>
#include <cwchar>
#include <memory>
namespace veilbar {
inline constexpr CLSID glassClass={0xaf648c53,0xb8bb,0x4fc4,{0x90,0x4a,0x88,0x4d,0x52,0x7c,0x16,0xce}};
inline DWORD ownerOf(HWND w){
    DWORD id{};if(w)GetWindowThreadProcessId(w,&id);return id;
}
inline HWND primaryBar(){
    HWND bar=FindWindowW(L"Shell_TrayWnd",nullptr);
    return bar&&ownerOf(bar)==ownerOf(GetShellWindow())?bar:nullptr;
}
// Each identity is compared only with verified taskbar windows. There is no
// command channel. All displays share a single bounded pool of raster tiles.
constexpr int maxBars=4;
constexpr int maxPixels=8192*192;
struct Picture {
    Geometry area;
    int offset;
    uint64_t identity;
};
struct SharedGlass {
    DWORD version,shell,studio;
    alignas(8) volatile LONG64 pulse;
    volatile LONG stop,active,issue,locked,serial,asleep;
    int count,light;
    Picture views[maxBars];
    uint32_t pixels[maxPixels];
};
struct FrameGuard {
    SharedGlass* shared;
    explicit FrameGuard(SharedGlass *p):shared(InterlockedCompareExchange(&p->locked,1,0)==0?p:nullptr){}
    FrameGuard(const FrameGuard&)=delete;
    FrameGuard& operator=(const FrameGuard&)=delete;
    ~FrameGuard(){if(shared)InterlockedExchange(&shared->locked,0);}
    explicit operator bool()const{return shared!=nullptr;}
};
struct Channel {
    HANDLE section=nullptr;
    SharedGlass *data=nullptr;
    HWND bar=nullptr,studio=nullptr;
    Channel()=default;
    Channel(const Channel&)=delete;
    Channel &operator=(const Channel&)=delete;
    ~Channel(){
        if(data)UnmapViewOfFile(data);
        if(section)CloseHandle(section);
    }
    bool connect(bool create){
        bar=primaryBar();studio=FindWindowW(L"AetherVeil.Studio.050",L"Aether Veil");
        DWORD shell=ownerOf(bar),app=ownerOf(studio);
        if(!shell||!app||(create?app:shell)!=GetCurrentProcessId())return false;
        wchar_t name[92]{};
        swprintf_s(name,L"Local\\AetherVeil.Glass.070.%08lX.%08lX",shell,app);
        if(create){
            section=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(SharedGlass),name);
            if(!section||GetLastError()==ERROR_ALREADY_EXISTS)return false;
        }else section=OpenFileMappingW(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,name);
        if(!section)return false;
        data=static_cast<SharedGlass*>(MapViewOfFile(section,FILE_MAP_READ|FILE_MAP_WRITE,0,0,sizeof(SharedGlass)));
        if(!data)return false;
        if(create){
            data->shell=shell;data->studio=app;beat();data->version=0x070001;
        }
        return data->version==0x070001&&data->shell==shell&&data->studio==app&&!done();
    }
    void beat()const{InterlockedExchange64(&data->pulse,LONG64(GetTickCount64()));}
    bool done()const noexcept{
        return !data||data->stop||GetTickCount64()>ULONGLONG(data->pulse)+6500||
               ownerOf(studio)!=data->studio||ownerOf(bar)!=data->shell;
    }
    void stop(){if(data)InterlockedExchange(&data->stop,1);}
};
} // namespace veilbar
