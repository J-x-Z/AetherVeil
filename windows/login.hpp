// SPDX-License-Identifier: MIT
// A per-user, visible Startup shortcut. No elevation or background service.
#pragma once
#include "panel.hpp"
#include <shlobj.h>
#include <shobjidl.h>

struct LoginLink {
    std::wstring link, state, exe;
    enum class Status { absent, enabled, previous, other, error };
    static std::wstring folder(REFKNOWNFOLDERID id){
        PWSTR raw=nullptr;
        if(FAILED(SHGetKnownFolderPath(id,KF_FLAG_DEFAULT,nullptr,&raw)))return {};
        std::wstring result(raw);CoTaskMemFree(raw);return result;
    }
    bool setup(const std::wstring &sandbox={}){
        wchar_t buffer[MAX_PATH];
        DWORD n=GetModuleFileNameW(nullptr,buffer,MAX_PATH);
        if(!n||n==MAX_PATH)return false;
        exe.assign(buffer,n);
        auto startup=sandbox.empty()?folder(FOLDERID_Startup):sandbox;
        auto data=sandbox.empty()?folder(FOLDERID_LocalAppData):sandbox;
        if(startup.empty()||data.empty())return false;
        if(sandbox.empty())data+=L"\\AetherVeil";
        link=startup+L"\\Aether Veil.lnk";
        state=data+L"\\wallpaper.v1";
        return true;
    }
    struct Shortcut {
        IShellLinkW *item=nullptr;
        IPersistFile *file=nullptr;
        Shortcut(){
            if(SUCCEEDED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&item))))
                item->QueryInterface(IID_PPV_ARGS(&file));
        }
        ~Shortcut(){if(file)file->Release();if(item)item->Release();}
    };
    Status status()const{
        if(link.empty()||exe.empty())return Status::error;
        if(GetFileAttributesW(link.c_str())==INVALID_FILE_ATTRIBUTES)
            return GetLastError()==ERROR_FILE_NOT_FOUND?Status::absent:Status::error;
        Shortcut s;wchar_t path[MAX_PATH]={},args[128]={};
        if(!s.file||FAILED(s.file->Load(link.c_str(),STGM_READ))||
           FAILED(s.item->GetPath(path,MAX_PATH,nullptr,SLGP_RAWPATH))||
           FAILED(s.item->GetArguments(args,128)))return Status::other;
        if(wcscmp(args,L"--startup")!=0)return Status::other;
        if(_wcsicmp(path,exe.c_str())==0)return Status::enabled;
        // Prior portable builds may have been moved or deleted. Only migrate
        // our own fully identified shortcut on an explicit setup request.
        wchar_t description[160]={};
        if(SUCCEEDED(s.item->GetDescription(description,160))&&
            wcscmp(description,L"Aether Veil · 登录后自动启动")==0)return Status::previous;
        return Status::other;
    }
    bool set(bool enable,bool migrate=false)const{
        Status was=status();
        bool moving=migrate&&was==Status::previous;
        if(was==Status::enabled||(moving&&!enable))return enable||(DeleteFileW(link.c_str())&&status()==Status::absent);
        if(was!=Status::absent&&!moving)return false;
        if(!enable)return true;
        Shortcut s;
        std::wstring work=exe.substr(0,exe.find_last_of(L"\\/"));
        if(!s.file||FAILED(s.item->SetPath(exe.c_str()))||
           FAILED(s.item->SetArguments(L"--startup"))||
           FAILED(s.item->SetWorkingDirectory(work.c_str()))||
           FAILED(s.item->SetIconLocation(exe.c_str(),0))||
           FAILED(s.item->SetDescription(L"Aether Veil · 登录后自动启动")))return false;
        // Publish atomically. Do not replace unrelated shortcuts.
        std::wstring temp=link+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        if(GetFileAttributesW(temp.c_str())!=INVALID_FILE_ATTRIBUTES)return false;
        if(FAILED(s.file->Save(temp.c_str(),TRUE))||status()!=was||
           !MoveFileExW(temp.c_str(),link.c_str(),MOVEFILE_WRITE_THROUGH|(moving?MOVEFILE_REPLACE_EXISTING:0))){
            DeleteFileW(temp.c_str());return false;
        }
        return status()==Status::enabled;
    }
    // Windows retains the user's own Startup Apps veto. Do not rewrite it.
    static bool disabledByWindows(){
        BYTE data[64]={};DWORD n=sizeof(data);
        return RegGetValueW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\StartupFolder",
            L"Aether Veil.lnk",RRF_RT_REG_BINARY,nullptr,data,&n)==ERROR_SUCCESS&&n>=4&&
            (data[0]==3||data[0]==7);
    }
    static bool glassEnabled(){
        DWORD value=0,n=sizeof(value);
        return RegGetValueW(HKEY_CURRENT_USER,L"Software\\AetherVeil",L"GlassTaskbar",
            RRF_RT_REG_DWORD,nullptr,&value,&n)==ERROR_SUCCESS&&value==1;
    }
    static bool glassEnabled(bool on){
        DWORD value=on?1:0;
        return RegSetKeyValueW(HKEY_CURRENT_USER,L"Software\\AetherVeil",L"GlassTaskbar",
            REG_DWORD,&value,sizeof(value))==ERROR_SUCCESS;
    }
    struct Snapshot{
        uint32_t version,rate,dim,active;
        char key[32];
        Lens view;
    };
    bool save(const Model &m)const{
        if(state.empty()||m.style<0||m.style>=AVCount)return false;
        Snapshot p{1,(uint32_t)m.fps,(uint32_t)m.dim,(uint32_t)m.applied,{},m.camera()};
        if(strcpy_s(p.key,AVKey[m.style]))return false;
        auto dir=state.substr(0,state.find_last_of(L"\\"));
        if(!CreateDirectoryW(dir.c_str(),nullptr)&&GetLastError()!=ERROR_ALREADY_EXISTS)return false;
        auto temp=state+L"."+std::to_wstring(GetCurrentProcessId())+L".tmp";
        HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        DWORD n=0;bool ok=WriteFile(f,&p,sizeof p,&n,nullptr)&&n==sizeof p;
        CloseHandle(f);
        if(!ok||!MoveFileExW(temp.c_str(),state.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)){
            DeleteFileW(temp.c_str());return false;
        }
        return true;
    }
    bool load(Model &m,bool &active)const{
        active=false;
        if(state.empty())return false;
        HANDLE f=CreateFileW(state.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f==INVALID_HANDLE_VALUE)return false;
        Snapshot p{};DWORD n=0;
        bool valid=GetFileSize(f,nullptr)==sizeof p&&ReadFile(f,&p,sizeof p,&n,nullptr)&&n==sizeof p;
        CloseHandle(f);
        if(!valid||p.version!=1||p.dim>1||p.active>1||p.key[31]!=0)return false;
        const auto &v=p.view;
        if(!(fabsf(v.yaw)<=3.15f&&fabsf(v.pitch)<=1.51f&&v.zoom>=.52f&&v.zoom<=2.2f))return false;
        if(p.rate!=15&&p.rate!=24&&p.rate!=30&&p.rate!=60)return false;
        for(int i=0;i<AVCount;i++)if(!strcmp(p.key,AVKey[i])){
            m.select(i);m.fps=(int)p.rate;m.dim=p.dim!=0;
            if(i<AVSpatialCount)m.lens[i]=v;
            active=p.active!=0;return true;
        }
        return false;
    }
    static bool check(){
        // Never access the real Startup directory during the diagnostic.
        wchar_t path[MAX_PATH]={};DWORD len=GetTempPathW(MAX_PATH,path);
        if(!len||len>=MAX_PATH)return false;
        std::wstring root=std::wstring(path)+L"Veil self check "+std::to_wstring(GetCurrentProcessId());
        if(!CreateDirectoryW(root.c_str(),nullptr))return false;
        LoginLink probe;Model source,restore;
        source.select(9);source.fps=30;source.applied=true;source.dim=true;
        source.lens[9]=Lens{.41f,-.15f,1.33f};
        bool active=false;
        bool ok=probe.setup(root)&&probe.status()==Status::absent&&probe.set(true)&&probe.set(true)
             &&probe.status()==Status::enabled&&probe.save(source)&&probe.load(restore,active)
             &&active&&restore.style==9&&restore.fps==30&&restore.dim&&restore.camera().zoom==1.33f;
        source.applied=false;
        ok=ok&&probe.save(source)&&probe.load(restore,active)&&!active&&probe.set(false)
             &&probe.status()==Status::absent;
        if(ok){
            LoginLink old=probe;
            old.exe=root+L"\\Aether-Veil-0.6.0-Windows-x64.exe";
            ok=old.set(true)&&probe.status()==Status::previous&&!probe.set(true)&&
               probe.set(true,true)&&probe.status()==Status::enabled&&probe.set(false);
        }
        if(ok){
            HANDLE foreign=CreateFileW(probe.link.c_str(),GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
            ok=foreign!=INVALID_HANDLE_VALUE;
            if(ok){CloseHandle(foreign);ok=!probe.set(true,true)&&!probe.set(false,true)&&GetFileAttributesW(probe.link.c_str())!=INVALID_FILE_ATTRIBUTES;}
        }
        DeleteFileW(probe.link.c_str());DeleteFileW(probe.state.c_str());RemoveDirectoryW(root.c_str());
        return ok;
    }
};
