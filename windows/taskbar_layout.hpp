// SPDX-License-Identifier: MIT
#pragma once
#include "glass_material.hpp"
#include <uiautomation.h>
#include <mutex>
#include <thread>

// Keep UI Automation out of the renderer's STA. Cache only rectangles, class
// names and control types. Never request app names, icons or content.
namespace veilbar {
template<class T> struct Ref {
    T *p=nullptr;
    Ref()=default;
    Ref(const Ref&)=delete;
    Ref &operator=(const Ref&)=delete;
    ~Ref(){if(p)p->Release();}
    T *operator->()const{return p;}
};
struct Layout {
    HWND bar=nullptr;
    DWORD pid=0;
    RECT rect{};
    Islands shape;
    bool valid()const{
        RECT current{};DWORD id=0;
        return bar&&IsWindowVisible(bar)&&GetWindowThreadProcessId(bar,&id)&&
               id==pid&&GetWindowRect(bar,&current)&&EqualRect(&current,&rect);
    }
};
inline bool windows11(){
    OSVERSIONINFOEXW v{};v.dwOSVersionInfoSize=sizeof(v);v.dwBuildNumber=22000;
    return VerifyVersionInfoW(&v,VER_BUILDNUMBER,VerSetConditionMask(0,VER_BUILDNUMBER,VER_GREATER_EQUAL))!=FALSE;
}
inline bool available(){
    HIGHCONTRASTW contrast{};contrast.cbSize=sizeof(contrast);
    if(!SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)||
       (contrast.dwFlags&HCF_HIGHCONTRASTON))return false;
    APPBARDATA appbar{};appbar.cbSize=sizeof(appbar);
    return (SHAppBarMessage(ABM_GETSTATE,&appbar)&ABS_AUTOHIDE)==0;
}
inline bool bottomBar(HWND bar,RECT &r){
    MONITORINFO m{};m.cbSize=sizeof(m);
    if(!IsWindowVisible(bar)||!GetWindowRect(bar,&r)||
       !GetMonitorInfoW(MonitorFromWindow(bar,MONITOR_DEFAULTTONULL),&m))return false;
    int h=r.bottom-r.top;
    return h>=28&&h<=225&&abs(r.bottom-m.rcMonitor.bottom)<=2&&
           abs(r.left-m.rcMonitor.left)<=2&&abs(r.right-m.rcMonitor.right)<=2;
}
struct Reader {
    Ref<IUIAutomation> api;
    Ref<IUIAutomationCondition> all;
    Ref<IUIAutomationCacheRequest> cache;
    bool open(){
        if(FAILED(CoCreateInstance(__uuidof(CUIAutomation8),nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&api.p))))return false;
        Ref<IUIAutomation2> modern;
        if(SUCCEEDED(api->QueryInterface(IID_PPV_ARGS(&modern.p)))){
            modern->put_ConnectionTimeout(900);
            modern->put_TransactionTimeout(1000);
        }
        return SUCCEEDED(api->CreateTrueCondition(&all.p))&&
               SUCCEEDED(api->CreateCacheRequest(&cache.p))&&
               SUCCEEDED(cache->AddProperty(UIA_BoundingRectanglePropertyId))&&
               SUCCEEDED(cache->AddProperty(UIA_ControlTypePropertyId))&&
               SUCCEEDED(cache->AddProperty(UIA_ClassNamePropertyId));
    }
    void measure(std::vector<Layout> &out,HWND bar,bool primary){
        Layout entry;entry.bar=bar;
        DWORD shell=0;GetWindowThreadProcessId(GetShellWindow(),&shell);
        if(!shell||!GetWindowThreadProcessId(bar,&entry.pid)||entry.pid!=shell||
           !bottomBar(bar,entry.rect)||(GetWindowLongPtrW(bar,GWL_EXSTYLE)&WS_EX_LAYOUTRTL))return;
        RECT r=entry.rect;
        int w=r.right-r.left,h=r.bottom-r.top,tray=-1;
        // Windows exposes the notification area as a child on some builds
        // and as individual XAML automation peers on others.
        RECT notify{};
        HWND area=FindWindowExW(bar,nullptr,L"TrayNotifyWnd",nullptr);
        if(area&&IsWindowVisible(area)&&GetWindowRect(area,&notify)&&
           notify.left>r.left+w/3&&notify.right>=r.right-h&&notify.left<r.right)
            tray=notify.left-r.left;
        Ref<IUIAutomationElement> root;
        Ref<IUIAutomationElementArray> list;
        int n=0;
        if(FAILED(api->ElementFromHandle(bar,&root.p))||!root.p||
           FAILED(root->FindAllBuildCache(TreeScope_Descendants,all.p,cache.p,&list.p))||
           !list.p||FAILED(list->get_Length(&n))||n>800)return;
        std::vector<Span> controls;
        bool foundApp=false;
        for(int i=0;i<n;i++){
            Ref<IUIAutomationElement> node;
            RECT b{};CONTROLTYPEID type=0;
            if(FAILED(list->GetElement(i,&node.p))||!node.p||
               FAILED(node->get_CachedBoundingRectangle(&b))||
               FAILED(node->get_CachedControlType(&type)))continue;
            int x=std::max(0,int(b.left-r.left)),end=std::min(w,int(b.right-r.left));
            int height=b.bottom-b.top;
            if(end-x<3||height<h/5||height>h*2||b.bottom<r.top+h/3||b.top>r.bottom-h/3)continue;
            BSTR name=nullptr;node->get_CachedClassName(&name);
            const wchar_t *cl=name?name:L"";
            bool system=wcsstr(cl,L"SystemTray")||wcsstr(cl,L"TrayNotify")||
                        wcsstr(cl,L"ClockButton")||wcsstr(cl,L"NotifyIcon")||wcsstr(cl,L"ClockIcon");
            bool app=wcsstr(cl,L"TaskListButton")||wcsstr(cl,L"StartButton")||
                     wcsstr(cl,L"SearchBox")||wcsstr(cl,L"AugmentedEntryPoint");
            SysFreeString(name);
            if(system&&x>w/3&&end>=w-11*h)tray=tray<0?x:std::min(tray,x);
            bool button=app||type==UIA_ButtonControlTypeId||type==UIA_SplitButtonControlTypeId||
                type==UIA_MenuItemControlTypeId||type==UIA_TabItemControlTypeId||
                type==UIA_CheckBoxControlTypeId||type==UIA_ListItemControlTypeId||
                type==UIA_EditControlTypeId||type==UIA_ComboBoxControlTypeId;
            if(end-x>std::min(w/2,12*h))continue;
            if(button||system||((type==UIA_TextControlTypeId||type==UIA_ImageControlTypeId||
                type==UIA_CustomControlTypeId)&&end-x<=5*h)){
                controls.push_back({x,end});
                if(button&&!system&&(app||x<w*3/4)&&(tray<0||x<tray))foundApp=true;
            }
        }
        if(!foundApp)return;
        if(tray<0){
            // A short, contiguous right-aligned cluster can identify a tray
            // without relying on localized accessibility names.
            std::sort(controls.begin(),controls.end(),[](Span a,Span b){return a.r>b.r;});
            if(!controls.empty()&&controls.front().r>=w-h/2){
                int l=controls.front().l;
                for(auto b:controls){if(b.r<l-h/2)break;l=std::min(l,b.l);}
                if(l>w/2)tray=l;
            }
        }
        entry.shape=arrange(w,h,std::move(controls),tray,primary);
        if(!entry.shape.parts.empty()&&entry.valid())out.push_back(std::move(entry));
    }
};
struct Feed {
    std::mutex mutex;
    HANDLE quit=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    std::vector<Layout> items;
    ULONGLONG updated=0;
    bool light=false,motion=true;
    ~Feed(){if(quit)CloseHandle(quit);}
    static void collect(std::shared_ptr<Feed> f){
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
        if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return;
        {
            Reader reader;
            if(reader.open())do{
                std::vector<Layout> fresh;
                if(available()){
                    reader.measure(fresh,FindWindowW(L"Shell_TrayWnd",nullptr),true);
                    HWND bar=nullptr;
                    for(int i=0;i<12&&(bar=FindWindowExW(nullptr,bar,L"Shell_SecondaryTrayWnd",nullptr));i++)
                        reader.measure(fresh,bar,false);
                }
                DWORD value=0,size=sizeof(value);
                RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                             L"SystemUsesLightTheme",RRF_RT_REG_DWORD,nullptr,&value,&size);
                BOOL animate=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animate,0);
                {
                    std::lock_guard<std::mutex> lock(f->mutex);
                    f->items.swap(fresh);f->light=value!=0;f->motion=animate!=FALSE;
                    f->updated=GetTickCount64();
                }
            }while(WaitForSingleObject(f->quit,680)==WAIT_TIMEOUT);
        }
        CoUninitialize();
    }
};
} // namespace veilbar
