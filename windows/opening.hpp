// SPDX-License-Identifier: MIT
// Uses AetherGlass opening.aeth, pixels.aeth and launch.aeth on the native
// clock. The splash has no input, shadow, frame or persisted system setting.
#pragma once
#include "desktop.hpp"
struct Opening {
    Pixels pixels;
    HWND splash=nullptr;void *state=nullptr;
    bool replay=false;
    void end(){
        if(splash)DestroyWindow(splash);splash=nullptr;
        if(state)ag_close(state);state=nullptr;pixels.clear();
    }
    ~Opening(){end();}
    bool begin(HWND owner,bool again){
        end();replay=again;
        MONITORINFO info={};info.cbSize=sizeof(info);
        if(!GetMonitorInfoW(MonitorFromWindow(owner,MONITOR_DEFAULTTONEAREST),&info))return false;
        RECT r=info.rcWork;
        int side=(int)std::min<LONG>({1120,r.right-r.left,r.bottom-r.top,(LONG)GetDpiForWindow(owner)*560/96});
        if(side<128||!pixels.allocate(side,side,true))return false;
        splash=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_TOPMOST,
            wallpaperClass,L"Aether Veil",WS_POPUP,(r.right+r.left-side)/2,(r.bottom+r.top-side)/2,
            side,side,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        if(!splash)return false;
        BOOL motion=TRUE;SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION,0,&motion,0);
        state=ag_open(nullptr,monoTime());
        return state&&ag_notice(state,motion||replay?"AG1:216:1":"AG1:206:1",monoTime())==1;
    }
    bool tick(){
        if(!state)return false;
        int edge=pixels.w;
        int mode=ag_tick(state,pixels.bits,(unsigned)edge,monoTime());
        if(mode!=1)return mode==0;
        double opacity=ag_caption(state);
        if(opacity>0){
            Bitmap bitmap(edge,edge,4*edge,PixelFormat32bppPARGB,(BYTE*)pixels.bits);
            Graphics g(&bitmap);g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
            float s=edge/560.f;DWORD alpha=((DWORD)(opacity*255))<<24;
            auto line=[&](const wstring &title,float y,float size,bool bold){
                Box b={0,(y-21)*s,(float)edge,42*s};
                b.y+=s;Panel::label(g,title,b,size*s,((alpha>>1)&0xff000000)|0x080f20,1,bold,L"Segoe UI");
                b.y-=s;Panel::label(g,title,b,size*s,alpha|0xffffff,1,bold,L"Segoe UI");
            };
            line(wide(ag_brand()),378.56f,24.5f,true);line(L"powered by AetherLang",412.16f,11.5f,false);
        }
        BLENDFUNCTION mix={AC_SRC_OVER,0,(BYTE)lround(255*ag_alpha(state)),AC_SRC_ALPHA};
        SIZE size={edge,edge};POINT from={0,0};
        if(!UpdateLayeredWindow(splash,nullptr,nullptr,&size,pixels.dc,&from,0,&mix,ULW_ALPHA))return false;
        if(!IsWindowVisible(splash))ShowWindow(splash,SW_SHOWNOACTIVATE);
        return true;
    }
};
