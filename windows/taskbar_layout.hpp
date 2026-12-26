// SPDX-License-Identifier: MIT
#pragma once
#include "glass_channel.hpp"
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
    RECT rect{};
    Islands shape;
};
struct Snapshot {
    std::vector<Layout> bars;
    bool light=false,motion=true;
};
inline bool windows11(){
    OSVERSIONINFOEXW v{};v.dwOSVersionInfoSize=sizeof(v);v.dwBuildNumber=22000;
    return VerifyVersionInfoW(&v,VER_BUILDNUMBER,VerSetConditionMask(0,VER_BUILDNUMBER,VER_GREATER_EQUAL))!=FALSE;
}
inline bool preference(const wchar_t *name,DWORD fallback){
    DWORD value=0,size=sizeof(value);
    if(RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                    name,RRF_RT_REG_DWORD,nullptr,&value,&size)!=ERROR_SUCCESS)value=fallback;
    return value!=0;
}
inline bool available(){
    HIGHCONTRASTW contrast{};contrast.cbSize=sizeof(contrast);
    return SystemParametersInfoW(SPI_GETHIGHCONTRAST,sizeof(contrast),&contrast,0)&&
           !(contrast.dwFlags&HCF_HIGHCONTRASTON)&&preference(L"EnableTransparency",1);
}
inline bool bottomBar(HWND bar,RECT &r,int &bottom){
    MONITORINFO m{};m.cbSize=sizeof(m);
    if(!bar||!GetWindowRect(bar,&r)||
       !GetMonitorInfoW(MonitorFromWindow(bar,MONITOR_DEFAULTTONEAREST),&m))return false;
    bottom=m.rcMonitor.bottom;
    if(r.bottom-r.top<28||r.bottom-r.top>192||r.bottom<bottom||r.top>bottom||
       abs(r.left-m.rcMonitor.left)>2||abs(r.right-m.rcMonitor.right)>2||
       (GetWindowLongPtrW(bar,GWL_EXSTYLE)&WS_EX_LAYOUTRTL))return false;
    return true;
}
inline int trayEdge(HWND bar,const RECT &r){
    RECT b{};HWND notify=FindWindowExW(bar,nullptr,L"TrayNotifyWnd",nullptr);
    if(!notify||!GetWindowRect(notify,&b)||b.left<r.left+(r.right-r.left)/3||
       b.right<r.right-(r.bottom-r.top)||b.left>=r.right)return -1;
    return int(b.left-r.left);
}
// An auto-hidden taskbar still has its native notification area and task
// switcher. Keep the last measured button geometry across the slide. At
// sign-in, bootstrap a centered layout from these two shell anchors.
inline Islands hiddenLayout(HWND bar,const RECT &r,const Layout *prior,const Islands *main){
    int w=int(r.right-r.left),h=int(r.bottom-r.top),tray=trayEdge(bar,r);
    bool primary=!main;
    HWND band=FindWindowExW(bar,nullptr,primary?L"ReBarWindow32":L"WorkerW",nullptr);
    HWND strip=band?FindWindowExW(band,nullptr,primary?L"MSTaskSwWClass":L"MSTaskListWClass",nullptr):nullptr;
    HWND start=FindWindowExW(bar,nullptr,L"Start",nullptr);
    RECT b{},button{};
    bool valid=strip&&start&&GetWindowRect(strip,&b)&&GetWindowRect(start,&button)&&button.left<=b.left;
    return anchors(w,h,valid?int(button.left-r.left):-1,int(button.right-button.left),
                   valid?int(b.right-r.left):0,tray,primary,prior?&prior->shape:nullptr,main);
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
    void measure(Layout &entry,bool primary){
        HWND bar=entry.bar;
        RECT r=entry.rect;
        int w=r.right-r.left,h=r.bottom-r.top,tray=trayEdge(bar,r);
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
        auto shape=arrange(w,h,std::move(controls),tray,primary);
        if(!shape.parts.empty())entry.shape=std::move(shape);
    }
};
struct Feed {
    std::mutex mutex;
    HANDLE quit=CreateEventW(nullptr,TRUE,FALSE,nullptr);
    Snapshot layout;
    ULONGLONG updated=0;
    ~Feed(){if(quit)CloseHandle(quit);}
    static void collect(std::shared_ptr<Feed> f){
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
        if(FAILED(CoInitializeEx(nullptr,COINIT_MULTITHREADED)))return;
        {
            Reader reader;
            Snapshot previous;
            if(reader.open())for(;;){
                Snapshot next;
                HWND main=primaryBar();
                auto measure=[&](HWND bar){
                    Layout entry;entry.bar=bar;
                    int bottom=0;
                    if(!bottomBar(bar,entry.rect,bottom)||ownerOf(bar)!=ownerOf(main))return;
                    const Layout *prior=nullptr;
                    for(const auto &p:previous.bars)if(p.bar==bar)prior=&p;
                    entry.shape=hiddenLayout(bar,entry.rect,prior,bar==main?nullptr:&next.bars.front().shape);
                    if(entry.rect.bottom==bottom&&IsWindowVisible(bar))reader.measure(entry,bar==main);
                    if(!entry.shape.parts.empty())next.bars.push_back(std::move(entry));
                };
                if(main&&available()){
                    measure(main);
                    HWND other=nullptr;
                    if(!next.bars.empty()){
                        while(next.bars.size()<maxBars&&(other=FindWindowExW(nullptr,other,L"Shell_SecondaryTrayWnd",nullptr)))
                            measure(other);
                    }
                    next.light=preference(L"SystemUsesLightTheme",0);
                    BOOL animate=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&animate,0);
                    next.motion=animate!=FALSE;
                }
                previous=next;
                {
                    std::lock_guard<std::mutex> lock(f->mutex);
                    f->layout=std::move(next);
                    f->updated=GetTickCount64();
                }
                if(WaitForSingleObject(f->quit,660)!=WAIT_TIMEOUT)break;
            }
        }
        CoUninitialize();
    }
};
} // namespace veilbar
