// SPDX-License-Identifier: MIT
// Explicit local acceptance test, separate from the shipped program. Run it
// on the interactive desktop only. Never saves a desktop image or pixel data.
#define wWinMain appEntry
#include "../windows/host.cpp"
#undef wWinMain
static void pump(int milliseconds){
    double until=monoTime()+.001*milliseconds;
    while(monoTime()<until){
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
            if(m.message==WM_QUIT)return;
            TranslateMessage(&m);DispatchMessageW(&m);
        }
        Sleep(3);
    }
}
// Only compare unobscured points on our desktop surface. Skip every location
// owned by a different top-level app. All that leaves this loop is a count.
struct Match {int same=0,tried=0,withLayers=0,flip=0,within=0,valid=0;};
static Match compare(const Plane &p,Host h,const Pixels &f){
    Match m;HDC dc=GetDC(nullptr);
    if(!dc)return m;
    Pixels tile;if(!tile.allocate(1,1,false)){ReleaseDC(nullptr,dc);return m;}
    DWORD pid=0;GetWindowThreadProcessId(h.target,&pid);
    for(int y=p.h/3;y<p.h-48&&m.tried<18;y+=17)for(int x=19;x<p.w-12&&m.tried<18;x+=23){
        auto bgr=((const DWORD*)f.bits)[(p.h-1-y)*p.w+x];
        int r=(bgr>>16)&255,g=(bgr>>8)&255,b=bgr&255;
        if(r+g+b<99)continue;
        POINT pt={p.screen.x+x,p.screen.y+y};HWND top=WindowFromPoint(pt);
        DWORD who=0;GetWindowThreadProcessId(top,&who);
        if(top!=p.wnd){
            if(who!=pid)continue;
            HWND root=GetAncestor(top,GA_ROOT);
            if(root!=h.target&&root!=GetAncestor(h.below,GA_ROOT))continue;
        }
        COLORREF sample=GetPixel(dc,pt.x,pt.y);
        if(sample==CLR_INVALID)continue;
        m.tried++;
        if(BitBlt(tile.dc,0,0,1,1,dc,pt.x,pt.y,SRCCOPY|CAPTUREBLT)){
            GdiFlush();
            auto captured=*(DWORD*)tile.bits;
            int cr=(captured>>16)&255,cg=(captured>>8)&255,cb=captured&255;
            int diff=abs(cr-r)+abs(cg-g)+abs(cb-b);
            m.withLayers+=diff<=18;m.within+=diff<=54;m.valid++;
            auto reverse=((const DWORD*)f.bits)[y*p.w+x];
            m.flip+=abs(cr-(int)((reverse>>16)&255))+abs(cg-(int)((reverse>>8)&255))+abs(cb-(int)(reverse&255))<=18;
        }
        if(abs((int)GetRValue(sample)-r)+abs((int)GetGValue(sample)-g)+abs((int)GetBValue(sample)-b)<=18)m.same++;
    }
    ReleaseDC(nullptr,dc);
    return m;
}
static int test(FILE *log){
    Studio app;
    if(!app.make(true)){fprintf(log,"setup failed: %s\n",app.preview.problem.c_str());return 2;}
    Overlay &wall=app.wallpaper;
    auto fail=[&](int code){fprintf(log,"stage=%s winerr=%lu\n",wall.stage,wall.lastError);wall.stop();DestroyWindow(app.wnd);return code;};
    // Use the same hit test and handler as the bottom-right button.
    if(!app.capture(L"test-panel.jpg"))return fail(10);
    int button=app.panel.hit(app.panel.W-100,app.panel.H-70);
    if(button!=Wallpaper)return fail(11);
    app.act(button);
    if(!app.model.applied||!wall.valid())return fail(3);
    auto host=wall.host;
    fprintf(log,"host flags=%lx icon flags=%lx backing=%d monitorCount=%d\n",
        (DWORD)GetWindowLongPtrW(host.target,GWL_EXSTYLE),(DWORD)GetWindowLongPtrW(host.below,GWL_EXSTYLE),
        host.backing!=nullptr,(int)wall.planes.size());
    fprintf(log,"renderer=%s\n",glGetString(GL_RENDERER));
    for(auto &p:wall.planes)fprintf(log,"local %ld %ld screen %ld %ld %d %d flags=%lx\n",p.local.x,p.local.y,p.screen.x,p.screen.y,p.w,p.h,(DWORD)GetWindowLongPtrW(p.wnd,GWL_EXSTYLE));
    fflush(log);
    int seen=0;double drawTime=0;int frames=0;
    for(int j=0;j<29;j++){
        double t0=monoTime();if(!wall.draw(app.model,j/24.))return fail(4);
        drawTime+=monoTime()-t0;frames++;
        if(!wall.reconcile())return fail(5);
        if(j==6||j==22){
            DwmFlush();pump(100);
            for(auto &p:wall.planes)for(auto &s:wall.sources)if(p.w==s->pixels.w&&p.h==s->pixels.h){
                RECT a{};GetWindowRect(p.wnd,&a);
                DWORD cloaked=0;DwmGetWindowAttribute(p.wnd,DWMWA_CLOAKED,&cloaked,sizeof(cloaked));
                auto check=compare(p,host,s->pixels);
                fprintf(log,"frame=%d rect=(%ld,%ld ... %ld,%ld) shown=%d z=%d cloaked=%lu matching=%d/%d\n",
                    j,a.left,a.top,a.right,a.bottom,(int)IsWindowVisible(p.wnd),wall.inOrder(p),cloaked,check.same,check.tried);
                fprintf(log,"layer visibility exact %d/%d approximate %d flip %d\n",check.withLayers,check.valid,check.within,check.flip);
                fflush(log);if(check.same>3||check.withLayers>3)seen++;
            }
        }
        pump(33);
    }
    fprintf(log,"draw+present %.3f ms frames=%d; visible groups=%d\n",1000.*drawTime/frames,frames,seen);
    int targetCount=(int)wall.planes.size()*2;
    auto old=wall.window;app.act(button);DwmFlush();
    bool restored=!IsWindow(old)&&IsWindow(host.target)&&(!host.below||IsWindow(host.below));
    DestroyWindow(app.wnd);return !restored||app.model.applied?7:seen==targetCount?0:8;
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR,int){
    FILE *f=nullptr;wchar_t file[MAX_PATH];
    GetModuleFileNameW(nullptr,file,MAX_PATH);PathRemoveFileSpecW(file);PathAppendW(file,L"interactive.log");
    if(_wfopen_s(&f,file,L"wb")||!f)return 1;
    DWORD id=0;ProcessIdToSessionId(GetCurrentProcessId(),&id);fprintf(f,"session=%lu\n",id);fflush(f);
    HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);GdiplusStartupInput input;ULONG_PTR token=0;
    if(GdiplusStartup(&token,&input,nullptr)!=Ok)return 1;
    int result=test(f);fprintf(f,"result=%d\n",result);fclose(f);
    GdiplusShutdown(token);if(SUCCEEDED(init))CoUninitialize();return result;
}
