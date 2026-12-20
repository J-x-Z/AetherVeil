// SPDX-License-Identifier: MIT
#pragma once
#include "panel.hpp"
// No change to the wallpaper path, theme, startup entries or shell settings.
// Vista-style and raised desktops have different positions for the icon view.
struct Host {
    HWND target=nullptr,below=nullptr,backing=nullptr;
    static BOOL CALLBACK findPlane(HWND w,LPARAM payload){
        Host *self=(Host*)payload;
        if(FindWindowExW(w,nullptr,L"SHELLDLL_DefView",nullptr)){
            HWND worker=FindWindowExW(nullptr,w,L"WorkerW",nullptr);
            if(worker&&!FindWindowExW(worker,nullptr,L"SHELLDLL_DefView",nullptr)){
                self->target=worker;return FALSE;
            }
        }
        return TRUE;
    }
    static Host discover(){
        Host host;HWND manager=FindWindowW(L"Progman",nullptr);
        if(!manager)return host;
        DWORD_PTR result=0;
        for(LPARAM val: {0,1})SendMessageTimeoutW(manager,0x052c,0x0d,val,SMTO_ABORTIFHUNG|SMTO_NORMAL,750,&result);
        HWND icons=FindWindowExW(manager,nullptr,L"SHELLDLL_DefView",nullptr);
        HWND backing=FindWindowExW(manager,nullptr,L"WorkerW",nullptr);
        if(icons&&(backing||(GetWindowLongPtrW(manager,GWL_EXSTYLE)&WS_EX_NOREDIRECTIONBITMAP))){host.target=manager;host.below=icons;host.backing=backing;}
        else EnumWindows(findPlane,(LPARAM)&host);
        if(!host.target&&icons){host.target=manager;host.below=icons;host.backing=backing;}
        return host;
    }
};
static constexpr wchar_t wallpaperClass[]=L"AetherVeil.Passive.050";
static constexpr wchar_t previewClass[]=L"AetherVeil.Stage.050";
static LRESULT CALLBACK passive(HWND wnd,UINT msg,WPARAM w,LPARAM l){
    if(msg==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    if(msg==WM_NCHITTEST)return HTTRANSPARENT;
    if(msg==WM_ERASEBKGND)return 1;
    if(msg==WM_PAINT){ValidateRect(wnd,nullptr);return 0;}
    return DefWindowProcW(wnd,msg,w,l);
}
// The graphics context lives in an isolated window with its own DC. The
// shell only sees ordinary, passive layered children (no CS_OWNDC).
struct Pixels {
    HDC dc=nullptr;HBITMAP dib=nullptr;HGDIOBJ previous=nullptr;void *bits=nullptr;
    int w=0,h=0;
    void clear(){
        if(dc&&previous)SelectObject(dc,previous);
        if(dib)DeleteObject(dib);if(dc)DeleteDC(dc);
        dc=nullptr;dib=nullptr;previous=nullptr;bits=nullptr;w=h=0;
    }
    ~Pixels(){clear();}
    bool allocate(int width,int height,bool topDown){
        clear();w=width;h=height;
        dc=CreateCompatibleDC(nullptr);
        BITMAPINFO info{};
        auto &hdr=info.bmiHeader;
        hdr.biSize=sizeof(hdr);hdr.biWidth=w;hdr.biHeight=topDown?-h:h;
        hdr.biPlanes=1;hdr.biBitCount=32;hdr.biCompression=BI_RGB;
        dib=CreateDIBSection(dc,&info,DIB_RGB_COLORS,&bits,nullptr,0);
        if(!dc||!dib||!bits)return false;
        previous=SelectObject(dc,dib);return previous&&previous!=HGDI_ERROR;
    }
};
struct Plane {
    HWND wnd=nullptr;POINT local{},screen{};int w=0,h=0;
};
struct Source {
    GLuint target=0,colour=0;Pixels pixels;
    void release(){
        if(target)glDeleteFramebuffers(1,&target);
        if(colour)glDeleteTextures(1,&colour);
        colour=target=0;pixels.clear();
    }
    bool init(int w,int h){
        if(!pixels.allocate(w,h,false))return false;
        glGenTextures(1,&colour);glActiveTexture(GL_TEXTURE0);avTexture(colour,GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,nullptr);
        glGenFramebuffers(1,&target);glBindFramebuffer(GL_FRAMEBUFFER,target);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,colour,0);
        return glCheckFramebufferStatus(GL_FRAMEBUFFER)==GL_FRAMEBUFFER_COMPLETE;
    }
};
struct Overlay {
    HWND window=nullptr,off=nullptr;
    Host host{};Surface surface;
    std::vector<Plane> planes;
    std::vector<std::unique_ptr<Source>> sources;
    const char *stage="idle";DWORD lastError=0;
    bool failure(const char *message){lastError=GetLastError();stage=message;return false;}
    void stop(){
        for(auto &p:planes)if(IsWindow(p.wnd)&&GetParent(p.wnd)==host.target)DestroyWindow(p.wnd);
        planes.clear();window=nullptr;
        if(surface.loaded&&surface.activate())for(auto &s:sources)s->release();
        sources.clear();surface.clear();if(IsWindow(off))DestroyWindow(off);
        off=nullptr;host={};
    }
    ~Overlay(){stop();}
    bool begin(Host plane){
        stop();host=plane;
        if(!host.target)return failure("shell");
        off=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,previewClass,L"Veil renderer",WS_POPUP,
                           0,0,80,80,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!off||!surface.init(off))return failure("renderer");
        return true;
    }
    bool add(int left,int top,int w,int h){
        if(w<64||h<64)return failure("extent");
        Plane p{};p.local={left,top};p.screen=p.local;p.w=w;p.h=h;
        if(!ClientToScreen(host.target,&p.screen))return failure("origin");
        p.wnd=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_LAYERED,
                wallpaperClass,L"Aether Veil",WS_CHILD,left,top,w,h,host.target,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!p.wnd)return failure("child");
        planes.push_back(p);if(!window)window=p.wnd;
        if(GetParent(p.wnd)!=host.target||!(GetWindowLongPtrW(p.wnd,GWL_EXSTYLE)&WS_EX_LAYERED))return failure("layered child");
        // A raised desktop does not redirect a normal child of Progman.
        // Request a composited, opaque backing for this child before showing it.
        if(!SetLayeredWindowAttributes(p.wnd,0,255,LWA_ALPHA))return failure("layer redirection");
        BYTE alpha=0;DWORD flags=0;
        if(!GetLayeredWindowAttributes(p.wnd,nullptr,&alpha,&flags)||alpha!=255||!(flags&LWA_ALPHA))return failure("layer alpha");
        for(const auto &s:sources)if(s->pixels.w==w&&s->pixels.h==h)return true;
        sources.emplace_back(std::make_unique<Source>());
        return sources.back()->init(w,h)?true:failure("framebuffer");
    }
    bool start(Host plane,int left,int top,int width,int height){
        return begin(plane)&&add(left,top,width,height);
    }
    static BOOL CALLBACK discoverMonitor(HMONITOR,HDC,LPRECT rect,LPARAM data){
        ((std::vector<RECT>*)data)->push_back(*rect);return TRUE;
    }
    bool desktop(){
        if(!begin(Host::discover()))return false;
        std::vector<RECT> monitors;
        EnumDisplayMonitors(nullptr,nullptr,discoverMonitor,(LPARAM)&monitors);
        for(auto &r:monitors){
            POINT pt={r.left,r.top};
            if(!ScreenToClient(host.target,&pt)||!add(pt.x,pt.y,r.right-r.left,r.bottom-r.top))return false;
        }
        return !planes.empty()||failure("display");
    }
    bool valid()const{
        if(!IsWindow(host.target)||planes.empty()||(host.below&&!IsWindow(host.below))||
            (host.backing&&!IsWindow(host.backing)))return false;
        for(auto &p:planes)if(!IsWindow(p.wnd)||GetParent(p.wnd)!=host.target)return false;
        return true;
    }
    bool inOrder(const Plane &p)const{
        if(!(GetWindowLongPtrW(p.wnd,GWL_STYLE)&WS_VISIBLE))return false;
        if(!host.below)return true;
        for(HWND child=GetWindow(host.below,GW_HWNDNEXT);child;child=GetWindow(child,GW_HWNDNEXT)){
            if(child==p.wnd)return true;
            if(child==host.backing)break;
        }
        return false;
    }
    bool position(const Plane &p){
        if(!SetWindowPos(p.wnd,host.below?host.below:HWND_TOP,p.local.x,p.local.y,p.w,p.h,
                      SWP_SHOWWINDOW|SWP_NOACTIVATE|SWP_NOOWNERZORDER))return failure("position");
        return inOrder(p)||failure("z-order");
    }
    bool reconcile(){
        if(!valid())return false;
        for(auto &p:planes)if(!inOrder(p)&&!position(p))return false;
        return true;
    }
    bool show(Plane&p,Pixels&img){
        if(!inOrder(p)&&!position(p))return false;
        HDC dst=GetDC(p.wnd);if(!dst)return failure("wallpaper DC");
        BOOL ok=BitBlt(dst,0,0,p.w,p.h,img.dc,0,0,SRCCOPY);
        ReleaseDC(p.wnd,dst);
        return ok||failure("blit");
    }
    bool draw(const Model&m,double t){
        if(!valid()||!surface.activate())return failure("context");
        Lens l=m.camera();
        surface.gl.chime=(!m.frozen&&m.style<AVSpatialCount)?loom_chime(avLocalHour()):0.f;
        for(auto &s:sources){
            Pixels &img=s->pixels;
            if(!avDraw(&surface.gl,s->target,img.w,img.h,m.style,t,14,l.yaw,l.pitch,l.zoom,m.dim,m.fps<=15?.64f:1.f,4200000))return failure("draw");
            glReadPixels(0,0,img.w,img.h,0x80e1,GL_UNSIGNED_BYTE,img.bits);
            if(glGetError()!=GL_NO_ERROR)return failure("readback");
            for(auto &p:planes)if(p.w==img.w&&p.h==img.h&&!show(p,img))return false;
        }
        if(!GdiFlush())return failure("present");
        stage="visible";return true;
    }
};
