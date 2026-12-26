// SPDX-License-Identifier: MIT
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0A00
#endif
// Win32 shell. The default launch only opens the gallery and its preview.
#include "opening.hpp"
#include "login.hpp"
#include "taskbar.hpp"
static constexpr wchar_t studioClass[]=L"AetherVeil.Studio.050";
static constexpr UINT traySignal=WM_APP+11,repair=WM_APP+12;
static const UINT taskbarReady=RegisterWindowMessageW(L"TaskbarCreated");
static int px(float n){return (int)lroundf(n);}
static void describe(HWND wnd,const std::wstring &what){
    MessageBoxW(wnd,what.c_str(),L"Aether Veil",MB_OK|MB_ICONINFORMATION);
}
struct Studio {
    HWND wnd=nullptr,stage=nullptr;
    Surface preview;
    Panel panel;
    Model model;
    Overlay wallpaper;
    Opening opening;
    LoginLink login;
    veilbar::GlassTaskbar glass;
    int loginTries=0;
    void glassPace(){
        if(testing||!wnd)return;
        KillTimer(wnd,5);
        if(!glass.enabled||locked){glass.stop();return;}
        if(!glass.start()||!SetTimer(wnd,5,model.frozen?600:std::max(50,1000/model.fps),nullptr)){
            glass.stop();glass.enabled=false;
        }
    }
    void remember(){
        if(!testing&&model.applied)SetTimer(wnd,4,300,nullptr);
    }
    void cancelLogin(){loginTries=0;KillTimer(wnd,3);}
    void startWallpaper(){
        if(!loginTries)return;
        --loginTries;
        if(!inTray)tray(true);
        if(FindWindowW(L"Progman",nullptr)&&GetShellWindow()){
            attach(true);
            if(model.applied){cancelLogin();return;}
        }
        if(!loginTries||!SetTimer(wnd,3,1200,nullptr)){
            cancelLogin();restore();
            describe(wnd,L"桌面尚未就绪，已保留原壁纸。可在画廊重新应用。");
        }
    }
    bool dragging=false,dirty=true,inTray=false,testing=false,locked=false;
    int mx=0,my=0,pressed=CNone;
    double last=0,painted=0,check=0;
    NOTIFYICONDATAW icon{};
    HPOWERNOTIFY energy=nullptr;
    void tray(bool show){
        if(inTray==show)return;
        if(!show){Shell_NotifyIconW(NIM_DELETE,&icon);inTray=false;return;}
        icon.cbSize=sizeof icon;icon.hWnd=wnd;icon.uID=77;icon.uFlags=NIF_ICON|NIF_TIP|NIF_MESSAGE;
        icon.hIcon=LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1));
        icon.uCallbackMessage=traySignal;wcscpy_s(icon.szTip,L"Aether Veil");
        inTray=!!Shell_NotifyIconW(NIM_ADD,&icon);
        if(!inTray&&!testing)SetTimer(wnd,6,2000,nullptr);
        else KillTimer(wnd,6);
    }
    void resize(){
        if(!wnd||!stage||IsIconic(wnd))return;
        RECT bounds;GetClientRect(wnd,&bounds);
        panel.layout(model,bounds.right,bounds.bottom,GetDpiForWindow(wnd)/96.f);
        Box b=panel.art;
        int w=px(b.w*panel.scale),h=px(b.h*panel.scale);
        if(w<32||h<32)return;
        SetWindowPos(stage,nullptr,px(b.x*panel.scale),px(b.y*panel.scale),w,h,SWP_NOACTIVATE|SWP_NOZORDER);
        if(model.focus){
            int r=px(42.f*panel.scale);
            HRGN area=CreateRoundRectRgn(0,0,w+1,h+1,r,r);
            if(!SetWindowRgn(stage,area,FALSE))DeleteObject(area);
        }else SetWindowRgn(stage,nullptr,FALSE);
        dirty=true;InvalidateRect(wnd,nullptr,FALSE);
    }
    bool drawScene(double t,bool present){
        if(!preview.activate())return false;
        RECT b{};GetClientRect(stage,&b);if(b.right<32||b.bottom<32)return true;
        Lens l=model.camera();
        double local=avLocalHour();
        if(model.rehearsal>=0.){
            double age=monoTime()-model.rehearsal;
            if(age>=(model.halfHour?10.:16.))model.rehearsal=-1.;
            else local=(model.halfHour?1800.:0.)+age;
        }
        preview.gl.chime=(!testing&&!model.frozen&&model.style<AVSpatialCount)?loom_chime(local):0.f;
        if(!avDraw(&preview.gl,0,b.right,b.bottom,model.style,t,14,l.yaw,l.pitch,l.zoom,model.dim,.76f,2300000))return false;
        return !present||!!SwapBuffers(preview.dc);
    }
    void refresh(){dirty=true;InvalidateRect(wnd,nullptr,FALSE);}
    void restore(){
        ShowWindow(wnd,IsIconic(wnd)?SW_RESTORE:SW_SHOW);
        SetForegroundWindow(wnd);setPace();resize();refresh();
    }
    void drop(){wallpaper.stop();model.applied=false;setPace();refresh();}
    void showStudio(){
        ShowWindow(wnd,SW_SHOWNORMAL);UpdateWindow(wnd);setPace();refresh();timer();
    }
    void playIntro(bool again){
        KillTimer(wnd,2);
        if(opening.begin(wnd,again)&&SetTimer(wnd,2,16,nullptr))return;
        opening.end();if(!again)showStudio();
    }
    void attach(bool quiet=false){
        if(!wallpaper.desktop()||!wallpaper.draw(model,model.phase())||!wallpaper.reconcile()){
            auto problem=wide(wallpaper.stage)+L" ("+std::to_wstring(wallpaper.lastError)+L")";
            drop();if(!testing&&!quiet)describe(wnd,L"桌面图层未就绪，已保留原壁纸。\n"+problem);return;
        }
        model.applied=true;model.displays=(int)wallpaper.planes.size();setPace();refresh();
    }
    void timer(){
        if(testing||locked)return;
        bool visible=IsWindowVisible(wnd)&&!IsIconic(wnd);
        double now=monoTime();
        if(model.applied&&now-check>.6){check=now;if(!wallpaper.reconcile()){PostMessageW(wnd,repair,0,0);return;}}
        if(!visible&&!model.applied)return;
        if(!dirty&&(model.frozen||now-last<.95/model.fps))return;
        double t=model.phase();bool immediate=dirty;dirty=false;last=now;
        if(model.applied&&!wallpaper.draw(model,t)){PostMessageW(wnd,repair,0,0);return;}
        if(visible){
            if(!drawScene(t,true)){KillTimer(wnd,1);drop();describe(wnd,L"绘制中断，请重新打开 Aether Veil。");return;}
            if(!model.focus&&(immediate||now-painted>=.14)){InvalidateRect(wnd,nullptr,FALSE);painted=now;}
        }
    }
    void menu(POINT p){
        HMENU pop=CreatePopupMenu();
        AppendMenuW(pop,MF_STRING,Restore,L"打开画廊");
        AppendMenuW(pop,MF_STRING,Motion,model.frozen?L"继续动画":L"定格");
        AppendMenuW(pop,MF_STRING,Wallpaper,model.applied?L"恢复原桌面":L"应用到桌面");
        if(model.style<AVSpatialCount&&!model.frozen)AppendMenuW(pop,MF_STRING,Chime,L"预演整点特效    T");
        AppendMenuW(pop,MF_STRING,Dim,model.dim?L"恢复亮度":L"低亮度");
        AppendMenuW(pop,MF_SEPARATOR,0,nullptr);
        bool supported=veilbar::windows11();
        AppendMenuW(pop,MF_STRING|(glass.enabled?MF_CHECKED:MF_UNCHECKED)|(supported?0:MF_GRAYED),GlassBar,
            !supported?L"液态玻璃任务栏（需要 Windows 11）":
            (glass.enabled&&glass.rims.empty()?L"液态玻璃任务栏（等待兼容布局）":L"液态玻璃任务栏"));
        auto state=login.status();
        bool enabled=state==LoginLink::Status::enabled;
        bool disabled=enabled&&LoginLink::disabledByWindows();
        AppendMenuW(pop,MF_STRING|(enabled&&!disabled?MF_CHECKED:MF_UNCHECKED),AutoStart,
            disabled?L"登录后自动启动（系统已禁用）":state==LoginLink::Status::previous?
            L"登录后自动启动（迁移旧快捷方式）":L"登录后自动启动");
        AppendMenuW(pop,MF_STRING,StartupSettings,L"Windows 启动应用设置…");
        AppendMenuW(pop,MF_STRING,About,L"关于 Aether Veil");
        AppendMenuW(pop,MF_STRING,Quit,L"退出并恢复桌面");
        SetForegroundWindow(wnd);
        int id=TrackPopupMenu(pop,TPM_RETURNCMD|TPM_RIGHTBUTTON,p.x,p.y,0,wnd,nullptr);
        DestroyMenu(pop);if(id)act(id);
    }
    void act(int id){
        if(id>=Pick&&id<Pick+AVCount)model.select(id-Pick);
        else if(id>=Rate&&id<Rate+4){model.fps=rates[id-Rate];setPace();glassPace();}
        else switch(id){
            case Replay:playIntro(true);break;
            case Files:case Fold:model.compact=!model.compact;resize();break;
            case Hide:case Wallpaper:
                cancelLogin();
                if(model.applied){drop();if(!testing)login.save(model);}
                else{attach();if(model.applied&&!testing)login.save(model);}
                break;
            case GlassBar:{
                if(testing||!veilbar::windows11())return;
                bool previous=glass.enabled;
                glass.enabled=!previous;glassPace();
                if(glass.enabled==previous||!LoginLink::glassEnabled(glass.enabled)){
                    glass.enabled=previous;glassPace();
                    describe(wnd,L"无法更改任务栏主题，已保留原有设置。");
                }
                return;
            }
            case StartupSettings:
                if(!testing&&(INT_PTR)ShellExecuteW(wnd,L"open",L"ms-settings:startupapps",nullptr,nullptr,SW_SHOWNORMAL)<=32)
                    describe(wnd,L"请从 Windows 设置 → 应用 → 启动，检查 Aether Veil。");
                return;
            case AutoStart:{
                if(testing)return;
                const auto old=login.status();
                if(old==LoginLink::Status::other){
                    describe(wnd,L"启动文件夹中已有同名快捷方式，已保留原文件。");return;
                }
                if(old==LoginLink::Status::enabled&&LoginLink::disabledByWindows()){act(StartupSettings);return;}
                const bool enable=old!=LoginLink::Status::enabled;
                if(enable&&model.applied&&!login.save(model)){
                    describe(wnd,L"无法保存当前壁纸设置，未更改启动项。");return;
                }
                if(!login.set(enable,true))describe(wnd,L"无法更改启动项，请检查当前用户的启动文件夹。");
                else if(enable&&LoginLink::disabledByWindows())act(StartupSettings);
                else if(enable&&!model.applied)
                    describe(wnd,L"已启用登录后自动启动。应用壁纸后，下次登录将直接恢复它。");
                return;
            }
            case Dim:model.dim=!model.dim;break;
            case More:{POINT p;GetCursorPos(&p);menu(p);return;}
            case Tab3:case Tab2:model.tab=id==Tab2;model.offset=0;break;
            case Chime:
                if(!model.frozen&&model.style<AVSpatialCount){
                    model.rehearsal=monoTime();model.halfHour=(GetKeyState(VK_SHIFT)&0x8000)!=0;
                }
                break;
            case Reset:if(model.style<AVSpatialCount)model.lens[model.style]=Lens();break;
            case Motion:model.toggle();setPace();glassPace();break;
            case Focus:model.focus=!model.focus;resize();break;
            case Prev:case Next:model.select(ag_step(model.style,id==Prev?-1:1));break;
            case Above:case Below:model.scroll(id==Above?-1:1);break;
            case Restore:restore();break;
            case About:describe(wnd,L"Aether Veil   0.7.0\n\n13 款 3D   ·   9 款 2D\nAetherGlass   ·   AetherLang   ·   OpenGL\n\nT 预演整点，Shift + T 预演半点。\n按 F 切换专注预览，Esc 返回。左右键换图，空格暂停。\n启用壁纸或玻璃任务栏后，关闭画廊会保留托盘图标。右键图标可退出并还原。\n\nAether Veil   MIT\nAetherGlass / AetherLang   Apache-2.0");return;
            case Quit:DestroyWindow(wnd);return;
            default:return;
        }
        if((id>=Pick&&id<Pick+AVCount)||(id>=Rate&&id<Rate+4)||id==Dim||id==Prev||id==Next||id==Reset)remember();
        refresh();if(!testing)timer();
    }
    void setPace(){
        if(testing)return;
        KillTimer(wnd,1);
        if(!locked&&wnd&&(model.applied||(!IsIconic(wnd)&&IsWindowVisible(wnd))))SetTimer(wnd,1,model.frozen?1200U:std::max(12U,(unsigned)lround(1000./model.fps)),nullptr);
        last=0;
    }
    void key(WPARAM v){
        switch(v){
            case VK_LEFT:act(Prev);break;
            case VK_RIGHT:act(Next);break;
            case VK_SPACE:act(Motion);break;
            case VK_ESCAPE:if(model.focus)act(Focus);break;
            case 'F':act(Focus);break;
            case 'T':act(Chime);break;
            case 'R':act(Reset);break;
            case 'D':act(Dim);break;
        }
    }
    void wheel(int z,float x,float y){
        if(!model.focus&&!model.compact&&panel.list.contains(x,y)){
            model.scroll(z<0?1:-1);InvalidateRect(wnd,nullptr,FALSE);
        }else if(panel.art.contains(x,y)&&model.style<AVSpatialCount){
            Lens &l=model.lens[model.style];l.zoom=std::clamp(l.zoom*expf(z*.00072f),.52f,2.2f);dirty=true;remember();timer();
        }
    }
    LRESULT onView(HWND me,UINT msg,WPARAM w,LPARAM l){
        switch(msg){
            case WM_ERASEBKGND:return 1;
            case WM_PAINT:ValidateRect(me,nullptr);dirty=true;if(!testing&&model.frozen)timer();return 0;
            case WM_LBUTTONDOWN:
                if(model.style<AVSpatialCount){SetCapture(me);dragging=true;mx=GET_X_LPARAM(l);my=GET_Y_LPARAM(l);}
                return 0;
            case WM_MOUSEMOVE:
                if(dragging&&model.style<AVSpatialCount){
                    Lens &c=model.lens[model.style];
                    c.yaw=remainderf(c.yaw+(GET_X_LPARAM(l)-mx)*.009f/panel.scale,6.2831853f);
                    c.pitch=std::clamp(c.pitch+(GET_Y_LPARAM(l)-my)*.009f/panel.scale,-1.5f,1.5f);
                    mx=GET_X_LPARAM(l);my=GET_Y_LPARAM(l);dirty=true;timer();
                }
                return 0;
            case WM_CAPTURECHANGED:if(dragging)remember();dragging=false;return 0;
            case WM_LBUTTONUP:if(dragging)ReleaseCapture();dragging=false;return 0;
            case WM_LBUTTONDBLCLK:act(model.focus?Focus:Reset);return 0;
            case WM_RBUTTONUP:if(model.focus)act(Focus);else act(More);return 0;
            case WM_KEYDOWN:key(w);return 0;
            case WM_SETCURSOR:SetCursor(LoadCursorW(nullptr,model.style<AVSpatialCount?IDC_HAND:IDC_ARROW));return TRUE;
        }
        return DefWindowProcW(me,msg,w,l);
    }
    LRESULT onHost(HWND me,UINT msg,WPARAM w,LPARAM l){
        if(msg==taskbarReady&&!testing&&wnd){
            inTray=false;tray(true);glass.stop();glassPace();
            if(model.applied)PostMessageW(wnd,repair,0,0);return 0;
        }
        switch(msg){
            case WM_ERASEBKGND:return 1;
            case WM_PAINT:{
                PAINTSTRUCT ps;HDC dc=BeginPaint(me,&ps);
                RECT area;GetClientRect(me,&area);
                if(stage&&area.right>0&&area.bottom>0){
                    HDC back=CreateCompatibleDC(dc);HBITMAP photo=CreateCompatibleBitmap(dc,area.right,area.bottom);
                    HGDIOBJ saved=SelectObject(back,photo);
                    {Graphics g(back);panel.draw(g,model);}
                    BitBlt(dc,0,0,area.right,area.bottom,back,0,0,SRCCOPY);
                    SelectObject(back,saved);DeleteObject(photo);DeleteDC(back);
                }
                EndPaint(me,&ps);return 0;
            }
            case WM_GETMINMAXINFO:{
                float sc=GetDpiForWindow(me)/96.f;
                auto *s=(MINMAXINFO*)l;s->ptMinTrackSize={px(842*sc),px(558*sc)};return 0;
            }
            case WM_DPICHANGED:{
                RECT *r=(RECT*)l;SetWindowPos(me,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);return 0;
            }
            case WM_SIZE:
                if(wnd&&stage&&preview.loaded){
                    setPace();if(w!=SIZE_MINIMIZED){resize();if(model.frozen)timer();}
                }
                return 0;
            case WM_DISPLAYCHANGE:glass.stop();glassPace();resize();if(model.applied)PostMessageW(me,repair,0,0);return 0;
            case WM_SETTINGCHANGE:
                if(wnd&&glass.enabled&&w==SPI_SETHIGHCONTRAST){glass.stop();glassPace();}
                break;
            case repair:if(model.applied){drop();loginTries=48;startWallpaper();}return 0;
            case WM_TIMER:
                if(w==3){KillTimer(wnd,3);startWallpaper();return 0;}
                if(w==4){KillTimer(wnd,4);if(model.applied&&!testing)login.save(model);return 0;}
                if(w==5){glass.tick(model,wallpaper);return 0;}
                if(w==6){KillTimer(wnd,6);tray(true);return 0;}
                if(w==1)timer();
                if(w==2&&!opening.tick()){
                    bool replay=opening.replay;KillTimer(wnd,2);opening.end();if(!replay)showStudio();
                }
                return 0;
            case WM_MOUSEMOVE:{
                int before=model.hover;model.hover=panel.hit(GET_X_LPARAM(l)/panel.scale,GET_Y_LPARAM(l)/panel.scale);
                if(before!=model.hover)InvalidateRect(me,nullptr,FALSE);
                TRACKMOUSEEVENT track={sizeof(track),TME_LEAVE,me,0};TrackMouseEvent(&track);
                SetCursor(LoadCursorW(nullptr,model.hover?IDC_HAND:IDC_ARROW));return 0;
            }
            case WM_MOUSELEAVE:model.hover=0;InvalidateRect(me,nullptr,FALSE);return 0;
            case WM_LBUTTONDOWN:
                pressed=panel.hit(GET_X_LPARAM(l)/panel.scale,GET_Y_LPARAM(l)/panel.scale);
                if(pressed)SetCapture(me);return 0;
            case WM_LBUTTONUP:{
                int id=panel.hit(GET_X_LPARAM(l)/panel.scale,GET_Y_LPARAM(l)/panel.scale);
                bool choose=pressed&&id==pressed;pressed=0;if(GetCapture()==me)ReleaseCapture();if(choose)act(id);return 0;
            }
            case WM_MOUSEWHEEL:{
                POINT p{GET_X_LPARAM(l),GET_Y_LPARAM(l)};ScreenToClient(me,&p);
                wheel(GET_WHEEL_DELTA_WPARAM(w),p.x/panel.scale,p.y/panel.scale);return 0;
            }
            case WM_KEYDOWN:key(w);return 0;
            case WM_POWERBROADCAST:
                if(w==PBT_APMSUSPEND)locked=true;
                if(w==PBT_APMRESUMEAUTOMATIC||w==PBT_APMRESUMESUSPEND)locked=false;
                if(w==PBT_POWERSETTINGCHANGE&&l){
                    auto *st=(POWERBROADCAST_SETTING*)l;
                    if(st->DataLength==sizeof(DWORD)){DWORD n=1;memcpy(&n,st->Data,sizeof(n));locked=n==0;}
                }
                setPace();glassPace();refresh();return TRUE;
            case traySignal:{
                if(l==WM_LBUTTONUP)restore();
                if(l==WM_RBUTTONUP){POINT p;GetCursorPos(&p);menu(p);}return 0;
            }
            case WM_CLOSE:
                if((model.applied||glass.enabled||loginTries)&&inTray){ShowWindow(me,SW_HIDE);setPace();return 0;}
                DestroyWindow(me);return 0;
            case WM_ENDSESSION:
                if(w){glass.stop();if(model.applied&&!testing)login.save(model);}
                return 0;
            case WM_DESTROY:
                if(model.applied&&!testing)login.save(model);
                for(UINT_PTR id=1;id<=6;id++)KillTimer(me,id);
                glass.stop();opening.end();if(energy)UnregisterPowerSettingNotification(energy);
                tray(false);wallpaper.stop();preview.clear();stage=nullptr;PostQuitMessage(0);return 0;
        }
        return DefWindowProcW(me,msg,w,l);
    }
    template<bool primary> static LRESULT CALLBACK handler(HWND w,UINT msg,WPARAM a,LPARAM l){
        if(msg==WM_NCCREATE)SetWindowLongPtrW(w,GWLP_USERDATA,(LONG_PTR)((CREATESTRUCTW*)l)->lpCreateParams);
        auto *s=(Studio*)GetWindowLongPtrW(w,GWLP_USERDATA);
        if(!s)return DefWindowProcW(w,msg,a,l);
        return primary?s->onHost(w,msg,a,l):s->onView(w,msg,a,l);
    }
    bool make(bool test,bool startup=false,bool installed=false){
        testing=test;
        bool lastActive=false;
        if(!test&&login.setup())login.load(model,lastActive);
        if(!panel.ready())return false;
        HINSTANCE instance=GetModuleHandleW(nullptr);
        WNDCLASSW wc{};wc.hInstance=instance;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);
        wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
        wc.lpszClassName=studioClass;wc.lpfnWndProc=handler<true>;
        if(!RegisterClassW(&wc))return false;
        wc.lpszClassName=previewClass;wc.lpfnWndProc=handler<false>;wc.style=CS_OWNDC|CS_DBLCLKS;
        if(!RegisterClassW(&wc))return false;
        wc.lpszClassName=wallpaperClass;wc.lpfnWndProc=passive;wc.style=0;
        if(!RegisterClassW(&wc))return false;
        RECT area={};SystemParametersInfoW(SPI_GETWORKAREA,0,&area,0);
        if(test||area.right-area.left<820||area.bottom-area.top<530)area={0,0,1600,1010};
        float dpi=GetDpiForSystem()/96.f;
        int width=std::min<int>(area.right-area.left-36,px(1176*dpi));
        int height=std::min<int>(area.bottom-area.top-38,px(750*dpi));
        wnd=CreateWindowExW(0,studioClass,L"Aether Veil",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
             (area.right+area.left-width)/2,(area.bottom+area.top-height)/2,width,height,nullptr,nullptr,instance,this);
        if(!wnd)return false;
        BOOL dark=TRUE;DwmSetWindowAttribute(wnd,20,&dark,sizeof(dark));
        COLORREF colour=RGB(14,23,36);DwmSetWindowAttribute(wnd,35,&colour,sizeof(colour));
        stage=CreateWindowExW(0,previewClass,L"量子画布",WS_CHILD|WS_VISIBLE|WS_CLIPSIBLINGS,
                             0,0,640,360,wnd,nullptr,instance,this);
        if(!stage||!preview.init(stage))return false;
        resize();
        if(!test){
            tray(true);
            glass.enabled=LoginLink::glassEnabled()&&veilbar::windows11();
            glassPace();
            static const GUID display={0x6fe69556,0x704a,0x47a0,{0x8f,0x24,0xc2,0x8d,0x93,0x6f,0xda,0x47}};
            energy=RegisterPowerSettingNotification(wnd,&display,DEVICE_NOTIFY_WINDOW_HANDLE);
            if((startup||installed)&&lastActive){
                loginTries=48;
                startWallpaper();
            }
            if(!startup||(!lastActive&&!glass.enabled))playIntro(false);
        }
        return true;
    }
    bool capture(const wchar_t *path){
        // Compose just the app's memory surfaces, without reading the display.
        RECT bounds{},child{};GetClientRect(wnd,&bounds);GetClientRect(stage,&child);
        int w=child.right,h=child.bottom;
        Bitmap bitmap(bounds.right,bounds.bottom,PixelFormat32bppARGB);
        {
            Graphics g(&bitmap);panel.draw(g,model);g.ResetTransform();
            if(!drawScene(AVPhase[model.style]+.7,false))return false;
            std::vector<BYTE> img((size_t)w*h*4);
            glReadPixels(0,0,w,h,0x80e1,GL_UNSIGNED_BYTE,img.data());
            if(glGetError()!=GL_NO_ERROR)return false;
            Bitmap result(w,h,-4*w,PixelFormat32bppRGB,img.data()+4*w*(h-1));
            g.DrawImage(&result,px(panel.art.x*panel.scale),px(panel.art.y*panel.scale),w,h);
        }
        const CLSID jpeg={0x557cf401,0x1a04,0x11d3,{0x9a,0x73,0x00,0x00,0xf8,0x1e,0xf3,0x2e}};
        EncoderParameters options{};options.Count=1;ULONG quality=92;
        options.Parameter[0].Guid=EncoderQuality;options.Parameter[0].Type=EncoderParameterValueTypeLong;
        options.Parameter[0].NumberOfValues=1;options.Parameter[0].Value=&quality;
        return bitmap.Save(path,&jpeg,&options)==Ok;
    }
    bool testTaskbar(){
        // An offscreen window owned by this process, never the real shell.
        int x=GetSystemMetrics(SM_XVIRTUALSCREEN)-1600;
        HWND fake=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"Veil geometry test",
            WS_VISIBLE|WS_POPUP,x,0,1280,48,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!fake)return false;
        veilbar::Layout m;
        m.bar=fake;m.pid=GetCurrentProcessId();GetWindowRect(fake,&m.rect);
        m.shape=veilbar::arrange(1280,48,{{388,435},{435,711}},975,true);
        bool ok=false;
        {
            veilbar::Rim rim;
            float q[80]={};
            if(m.shape.parts.size()==2&&rim.open(m)&&rim.matches()&&
               loom_field(3.4,q)==0&&rim.draw(q,wallpaper,false,false,true)){
                constexpr LONG_PTR mask=WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE;
                ok=PtInRegion(rim.applied,420,24)&&!PtInRegion(rim.applied,830,24)&&
                   PtInRegion(rim.applied,1170,24)&&!PtInRegion(rim.applied,600,0)&&
                   (GetWindowLongPtrW(rim.layer,GWL_EXSTYLE)&mask)==mask&&
                   SendMessageW(rim.layer,WM_NCHITTEST,0,0)==HTTRANSPARENT&&
                   SendMessageW(rim.layer,WM_MOUSEACTIVATE,0,0)==MA_NOACTIVATE;
            }
        }
        HRGN saved=CreateRectRgn(0,0,0,0);
        ok=ok&&saved&&!GetPropW(fake,veilbar::Rim::marker)&&
           (GetWindowRgn(fake,saved)==ERROR||PtInRegion(saved,830,24));
        HRGN foreign=CreateRectRgn(10,0,1240,48);
        if(foreign&&SetWindowRgn(fake,foreign,FALSE)){
            veilbar::Rim check;check.layout=m;
            ok=ok&&!check.clip()&&GetWindowRgn(fake,saved)==SIMPLEREGION&&
               !PtInRegion(saved,5,16)&&PtInRegion(saved,830,24);
        }else{if(foreign)DeleteObject(foreign);ok=false;}
        if(saved)DeleteObject(saved);
        DestroyWindow(fake);return ok;
    }
    int testUI(FILE *log){
        if(!LoginLink::check()){fprintf(log,"FAIL startup link or profile\n");return 45;}
        fprintf(log,"PASS startup shortcut on/off, migration, ownership and wallpaper restore (private directory)\n");
        if(!testTaskbar()){fprintf(log,"FAIL glass taskbar geometry, presentation or teardown\n");return 46;}
        fprintf(log,"PASS glass taskbar shapes, hit test, restore and foreign region protection (isolated window)\n");
        void *launch=ag_open(nullptr,0.0);
        std::vector<uint32_t> rgba(384*384);
        if(!launch||!ag_notice(launch,"AG1:216:1",0.0))return 34;
        size_t prior=0;
        for(double t:{.21,1.1,1.66}){
            if(ag_tick(launch,rgba.data(),384,t)!=1)return 35;
            size_t sum=0;for(auto v:rgba)sum+=v>>24;
            if(!sum||sum==prior)return 36;
            prior=sum;fprintf(log,"splash %.2f alpha mass %zu\n",t,sum);
        }
        if(ag_tick(launch,rgba.data(),384,2.1)!=2)return 37;
        ag_close(launch);
        if(!capture(L"Windows-3D.jpg"))return 21;
        fprintf(log,"gallery %d x %d items=%d\n",px(panel.W),px(panel.H),(int)panel.hits.size());
        if(panel.hit(126,163)!=Pick+12)return 22;
        act(Tab2);act(Pick+13);if(!capture(L"Windows-2D.jpg"))return 23;
        if(panel.hit(126,163)!=Pick+13)return 24;
        act(Prev);if(model.style!=21)return 25;
        act(Next);if(model.style!=13)return 26;
        act(Fold);act(Focus);act(Focus);act(Fold);act(Dim);act(Motion);
        double stamp=model.phase();if(stamp!=model.phase())return 27;
        act(Motion);act(Tab3);act(Pick+12);act(Reset);
        if(!drawScene(model.phase(),true))return 28;
        // Verify a passive child behind a surrogate ShellView owned by this
        // test. Explorer and the real wallpaper are never touched in this mode.
        HWND fake=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_NOREDIRECTIONBITMAP,L"STATIC",L"Hidden desktop host",WS_POPUP|WS_VISIBLE,GetSystemMetrics(SM_XVIRTUALSCREEN)-900,0,768,432,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        HWND icons=CreateWindowExW(WS_EX_LAYERED,L"STATIC",L"Icons",WS_CHILD|WS_VISIBLE,0,0,768,432,fake,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(icons)SetLayeredWindowAttributes(icons,0,1,LWA_ALPHA);
        if(!fake||!icons||!wallpaper.start({fake,icons},0,0,768,432))return 29;
        auto child=wallpaper.window;
        if(!wallpaper.draw(model,0)){
            fprintf(log,"host stage %s code %lu\n",wallpaper.stage,wallpaper.lastError);
            return 30;
        }
        if(GetWindow(icons,GW_HWNDNEXT)!=child||
           SendMessageW(child,WM_NCHITTEST,0,0)!=HTTRANSPARENT||SendMessageW(child,WM_MOUSEACTIVATE,0,0)!=MA_NOACTIVATE)return 30;
        wallpaper.stop();if(IsWindow(child)||!IsWindow(icons))return 31;
        DestroyWindow(fake);
        fprintf(log,"PASS controls, groups, crop, pause, focus, backdrop attachment, mouse passthrough, teardown (isolated host)\n");
        return 0;
    }
};
static int run(bool diagnostic,bool startup,bool installed){
    if(diagnostic){
        FILE *f=nullptr;if(_wfopen_s(&f,L"veil-check.log",L"wb")||!f)return 1;
        int rc=verifyGL(f);
        if(!rc){
            Studio studio;
            if(!studio.make(true)){fprintf(f,"Host init %s, %lu\n",studio.preview.problem.c_str(),GetLastError());rc=20;}
            else rc=studio.testUI(f);
            if(studio.wnd)DestroyWindow(studio.wnd);
        }
        fprintf(f,"result=%d\n",rc);fclose(f);return rc;
    }
    if(auto existing=FindWindowW(studioClass,nullptr)){
        if(!startup){ShowWindow(existing,SW_RESTORE);SetForegroundWindow(existing);}
        return 0;
    }
    if(startup){
        // At sign-in the GPU and Explorer can be initializing concurrently.
        // A late taskbar should neither lose the wallpaper nor create two UIs.
        for(int i=0;i<60&&(!GetShellWindow()||!FindWindowW(L"Shell_TrayWnd",nullptr));i++)Sleep(250);
        if(FindWindowW(studioClass,nullptr))return 0;
    }
    veilbar::Rim::recover();
    Studio studio;
    if(!studio.make(false,startup,installed)){
        describe(nullptr,L"无法启动原生预览。请检查显卡是否支持 OpenGL 3.3。\n"+wide(studio.preview.problem.c_str()));return 2;
    }
    MSG msg;
    while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
    return (int)msg.wParam;
}
int WINAPI wWinMain(HINSTANCE,HINSTANCE,PWSTR args,int){
    HRESULT init=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    (void)args;int count=0;LPWSTR *argv=CommandLineToArgvW(GetCommandLineW(),&count);
    auto requested=[&](const wchar_t *name){return argv&&count==2&&wcscmp(argv[1],name)==0;};
    bool enable=requested(L"--setup-startup"),disable=requested(L"--setup-no-startup");
    bool remove=requested(L"--remove-startup"),diagnostic=requested(L"--self-check");
    bool startup=requested(L"--startup"),installed=requested(L"--installed");
    if(argv)LocalFree(argv);
    int result=1;
    if(enable||disable||remove){
        // Called by the per-user installer. No window, GPU or interactive
        // session is required to manage a shortcut owned by this account.
        LoginLink login;
        if(remove&&!FindWindowW(studioClass,nullptr))veilbar::Rim::recover();
        if(login.setup()){
            auto state=login.status();
            if(!enable&&(state==LoginLink::Status::other||(remove&&state==LoginLink::Status::previous)))result=0;
            else if(login.set(enable,!remove))result=enable&&LoginLink::disabledByWindows()?3:0;
        }
    }else{
        GdiplusStartupInput input;ULONG_PTR token=0;
        if(GdiplusStartup(&token,&input,nullptr)==Ok){
            result=run(diagnostic,startup,installed);
            GdiplusShutdown(token);
        }
    }
    if(SUCCEEDED(init))CoUninitialize();return result;
}
