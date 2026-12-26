// SPDX-License-Identifier: MIT
#pragma once
#include "desktop.hpp"
#include "taskbar_layout.hpp"

namespace veilbar {
// One transparent, non-activating light pass per taskbar. Native buttons and
// their hit testing stay in Explorer. Only window geometry crosses processes.
inline HRGN outline(const Islands &s){
    HRGN total=CreateRectRgn(0,0,0,0);
    int d=s.h-s.margin*2;
    for(auto part:s.parts){
        HRGN capsule=CreateRoundRectRgn(part.l,s.margin,part.r+1,s.h-s.margin+1,d,d);
        bool ok=total&&capsule&&CombineRgn(total,total,capsule,RGN_OR)!=ERROR;
        if(capsule)DeleteObject(capsule);
        if(!ok){if(total)DeleteObject(total);return nullptr;}
    }
    return total;
}
inline bool covered(const Layout &l){
    DWORD cloaked=0;
    if(SUCCEEDED(DwmGetWindowAttribute(l.bar,DWMWA_CLOAKED,&cloaked,sizeof(cloaked)))&&cloaked)return true;
    HWND front=GetForegroundWindow();RECT r{};
    if(!front||front==l.bar||front==GetShellWindow()||front==GetDesktopWindow())return false;
    DWORD pid=0;GetWindowThreadProcessId(front,&pid);
    if(pid==l.pid||!GetClientRect(front,&r))return false;
    POINT p={0,0};if(!ClientToScreen(front,&p))return false;
    return p.x<=l.rect.left&&p.x+r.right>=l.rect.right&&p.y<l.rect.top&&p.y+r.bottom>=l.rect.bottom;
}
inline Backdrop sample(const Overlay &wall,const RECT &r){
    for(auto &plane:wall.planes){
        if(abs(plane.screen.x-r.left)>2||abs(plane.screen.y+plane.h-r.bottom)>2||
           abs(plane.w-(r.right-r.left))>2)continue;
        for(auto &source:wall.sources){
            const Pixels &p=source->pixels;
            if(p.w!=plane.w||p.h!=plane.h||!p.bits)continue;
            int height=std::min(p.h,2*int(r.bottom-r.top));
            return {static_cast<const uint32_t*>(p.bits)+(height-1)*p.w,p.w,height,-p.w};
        }
    }
    return {};
}
struct Rim {
    static constexpr const wchar_t *marker=L"AetherVeil.Glass.Region.1";
    Layout layout;
    Material material;
    Pixels surface;
    HWND layer=nullptr;
    HRGN applied=nullptr;
    bool owned=false;
    bool matches()const{
        if(!owned||!applied||!IsWindow(layout.bar)||!GetPropW(layout.bar,marker))return false;
        HRGN current=CreateRectRgn(0,0,0,0);
        if(!current)return false;
        bool same=GetWindowRgn(layout.bar,current)!=ERROR&&EqualRgn(current,applied);
        DeleteObject(current);return same;
    }
    static void restore(HWND bar){
        // The private property lives only as long as this shell window.
        // Recover a stale shape after an abnormal exit on the next launch.
        HANDLE original=GetPropW(bar,marker);
        if(original!=(HANDLE)1&&original!=(HANDLE)2)return;
        RECT r{};
        if(!GetWindowRect(bar,&r))return;
        HRGN full=original==(HANDLE)2?CreateRectRgn(0,0,r.right-r.left,r.bottom-r.top):nullptr;
        if(original==(HANDLE)2&&!full)return;
        if(SetWindowRgn(bar,full,TRUE))RemovePropW(bar,marker);
        else if(full)DeleteObject(full);
    }
    static void recover(){
        HWND main=FindWindowW(L"Shell_TrayWnd",nullptr);
        if(main)restore(main);
        HWND b=nullptr;
        for(int i=0;i<12&&(b=FindWindowExW(nullptr,b,L"Shell_SecondaryTrayWnd",nullptr));i++)restore(b);
    }
    void clear(){
        if(layer){DestroyWindow(layer);layer=nullptr;}
        if(matches())restore(layout.bar);
        else if(owned&&IsWindow(layout.bar))RemovePropW(layout.bar,marker);
        if(applied){DeleteObject(applied);applied=nullptr;}
        owned=false;
    }
    ~Rim(){clear();}
    bool clip(){
        HWND bar=layout.bar;
        if(!layout.valid()||GetPropW(bar,marker))return false;
        const auto &s=layout.shape;
        HRGN before=CreateRectRgn(0,0,0,0),full=CreateRectRgn(0,0,s.w,s.h);
        if(!before||!full){if(before)DeleteObject(before);if(full)DeleteObject(full);return false;}
        int kind=GetWindowRgn(bar,before);
        bool free=kind==ERROR||(kind==SIMPLEREGION&&EqualRgn(full,before));
        DeleteObject(before);DeleteObject(full);
        if(!free)return false; // leave other taskbar customizations alone
        applied=outline(s);
        if(!applied)return false;
        HRGN region=CreateRectRgn(0,0,0,0);
        if(!region)return false;
        if(CombineRgn(region,applied,nullptr,RGN_COPY)==ERROR||
           !SetPropW(bar,marker,kind==ERROR?(HANDLE)1:(HANDLE)2)){
            DeleteObject(region);return false;
        }
        if(!SetWindowRgn(bar,region,TRUE)){
            RemovePropW(bar,marker);DeleteObject(region);return false;
        }
        owned=true;
        if(!matches()||!layout.valid()){restore(bar);owned=false;return false;}
        return true;
    }
    bool open(const Layout &entry){
        layout=entry;
        auto &s=layout.shape;
        if(!surface.allocate(s.w,s.h,true))return false;
        layer=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_TRANSPARENT,
              wallpaperClass,L"Aether Veil · Glass",WS_POPUP,entry.rect.left,entry.rect.top,
              s.w,s.h,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        return layer&&clip();
    }
    bool draw(const float *q,const Overlay &wall,bool light,bool dim,bool motion){
        const auto &s=layout.shape;
        material.paint(s,static_cast<uint32_t*>(surface.bits),q,sample(wall,layout.rect),light,dim,motion);
        BLENDFUNCTION alpha={AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        POINT src={},dst={layout.rect.left,layout.rect.top};
        SIZE size={s.w,s.h};
        if(!UpdateLayeredWindow(layer,nullptr,&dst,&size,surface.dc,&src,0,&alpha,ULW_ALPHA))return false;
        // Stack directly above this taskbar, below any open flyout or menu.
        bool top=(GetWindowLongPtrW(layout.bar,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0;
        if(((GetWindowLongPtrW(layer,GWL_EXSTYLE)&WS_EX_TOPMOST)!=0)!=top&&
           !SetWindowPos(layer,top?HWND_TOPMOST:HWND_NOTOPMOST,0,0,0,0,
                         SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER))return false;
        HWND prev=GetWindow(layout.bar,GW_HWNDPREV);
        if(prev!=layer||!IsWindowVisible(layer)){
            if(prev==layer)prev=GetWindow(layer,GW_HWNDPREV);
            return SetWindowPos(layer,prev?prev:(top?HWND_TOPMOST:HWND_TOP),0,0,0,0,
                  SWP_NOMOVE|SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOOWNERZORDER|SWP_SHOWWINDOW)!=FALSE;
        }
        return true;
    }
};
struct GlassTaskbar {
    std::shared_ptr<Feed> feed;
    std::vector<std::unique_ptr<Rim>> rims;
    bool enabled=false;
    ULONGLONG lastUpdate=0;
    void stop(){
        if(feed){SetEvent(feed->quit);feed.reset();}
        rims.clear();lastUpdate=0;
    }
    ~GlassTaskbar(){stop();}
    bool start(){
        if(feed)return true;
        if(!windows11())return false;
        auto next=std::make_shared<Feed>();
        if(!next->quit)return false;
        // The reader holds only its own shared snapshot, never a Studio or
        // window pointer belonging to Veil. A stalled provider cannot block exit.
        try{std::thread(Feed::collect,next).detach();}catch(...){return false;}
        feed=next;
        return true;
    }
    void tick(const Model &model,const Overlay &wall){
        if(!feed||!enabled)return;
        std::vector<Layout> items;
        bool light,motion;
        ULONGLONG update;
        {
            std::lock_guard<std::mutex> lock(feed->mutex);
            update=feed->updated;
            if(!update||GetTickCount64()-update>3500){rims.clear();return;}
            items=feed->items;light=feed->light;motion=feed->motion;
        }
        // If a taskbar moves, auto-hides, is recreated, or becomes obscured,
        // put its original region back before computing any new pixels.
        items.erase(std::remove_if(items.begin(),items.end(),[](const Layout &l){
            return !l.valid()||covered(l);
        }),items.end());
        bool changed=lastUpdate!=update;
        lastUpdate=update;
        rims.erase(std::remove_if(rims.begin(),rims.end(),[&](const std::unique_ptr<Rim> &r){
            if(!r->layout.valid()||(changed&&!r->matches()))return true;
            for(auto &l:items)if(l.bar==r->layout.bar&&l.shape==r->layout.shape)return false;
            return true;
        }),rims.end());
        if(items.empty())return;
        float q[80]={};
        if(loom_field(motion?fmod(model.phase(),120.):0.,q)!=0){rims.clear();return;}
        for(auto &l:items){
            auto it=std::find_if(rims.begin(),rims.end(),[&](const std::unique_ptr<Rim> &r){
                return l.bar==r->layout.bar;
            });
            if(it==rims.end()){
                auto rim=std::make_unique<Rim>();
                if(!rim->open(l))continue;
                rims.push_back(std::move(rim));it=rims.end()-1;
            }
            if(!(*it)->draw(q,wall,light,model.dim,motion))rims.erase(it);
        }
    }
};
} // namespace veilbar
