// SPDX-License-Identifier: MIT
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#include <windows.h>
#include <string>
#include <vector>
#include <algorithm>
#include <memory>
#include <chrono>
#include <cmath>
#include "../shared/verify.h"
static double monoTime(){return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();}
struct Surface {
    HWND wnd=nullptr; HDC dc=nullptr; HGLRC rc=nullptr; AVGL gl{};
    bool loaded=false;std::string problem;
    Surface()=default;Surface(const Surface&)=delete;Surface& operator=(const Surface&)=delete;
    void clear(){
        if(rc){
            if(loaded&&wglMakeCurrent(dc,rc))avFree(&gl);
            wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);rc=nullptr;
        }
        if(dc&&wnd)ReleaseDC(wnd,dc);wnd=nullptr;dc=nullptr;loaded=false;
    }
    ~Surface(){clear();}
    bool activate(){return wglGetCurrentContext()==rc||wglMakeCurrent(dc,rc);}
    bool init(HWND w){
        clear();wnd=w;dc=GetDC(w);
        PIXELFORMATDESCRIPTOR p={};p.nSize=sizeof p;p.nVersion=1;
        p.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;p.iPixelType=PFD_TYPE_RGBA;p.cColorBits=32;
        int which=ChoosePixelFormat(dc,&p);
        if(!which||!SetPixelFormat(dc,which,&p)){problem="Pixel format";return false;}
        rc=wglCreateContext(dc);
        if(!rc||!activate()){problem="WGL";return false;}
        // An old-style compatibility context leaves point-sprite coordinates
        // undefined. Request a core context explicitly before drawing particles.
        auto create=reinterpret_cast<HGLRC(WINAPI*)(HDC,HGLRC,const int*)>(wglGetProcAddress("wglCreateContextAttribsARB"));
        const int attr[]={0x2091,3,0x2092,3,0x9126,1,0};
        HGLRC core=(uintptr_t)create>3&&(intptr_t)create!=-1?create(dc,nullptr,attr):nullptr;
        if(!core){problem="OpenGL 3.3 Core";return false;}
        wglMakeCurrent(nullptr,nullptr);wglDeleteContext(rc);rc=core;
        if(!activate()||!avLoadGL()){problem="OpenGL 3.3";return false;}
        loaded=true;
        auto interval=reinterpret_cast<BOOL(WINAPI*)(int)>(wglGetProcAddress("wglSwapIntervalEXT"));
        if((uintptr_t)interval>3&&(intptr_t)interval!=-1)interval(0);
        if(!avStart(&gl)){problem=gl.error;return false;}
        return true;
    }
};
static int verifyGL(FILE *logFile){
    HWND wnd=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,L"STATIC",L"Aether Veil test",WS_POPUP,0,0,1920,1080,nullptr,nullptr,GetModuleHandleW(NULL),nullptr);
    if(!wnd)return 2;
    Surface s;int status=0;
    if(!s.init(wnd)){fprintf(logFile,"init failed %s\n",s.problem.c_str());return 3;}
    fprintf(logFile,"%s / %s / %s\n",glGetString(GL_VERSION),glGetString(GL_VENDOR),glGetString(GL_RENDERER));
    uint32_t badge[128*128];std::vector<uint32_t> field(480*300);
    if(ag_emblem((uint8_t*)badge,128,2.03)!=0||!agFill(field.data(),480,300,2.,.7)||ag_scene(0,0)!=12||ag_step(13,-1)!=21)return 4;
    for(int k=0;k<AVCount;k++){
        AVTest m={};int ok=avCheck(&s.gl,640,360,k,.88f,14,&m);
        fprintf(logFile,"%s %s range %d-%d MAD %.4f core %.3f\n",AVKey[k],ok?"ok":"FAIL",m.lo,m.hi,m.delta,m.core);fflush(logFile);
        if(!ok)status=5;
    }
    {
        std::vector<uint32_t> still(480*270),timed(480*270);
        for(int k=0;k<AVCount;k++){
            for(double seconds:{26.,8.,1805.,16.}){
                s.gl.chime=loom_chime(seconds);
                if(!avDraw(&s.gl,0,480,270,k,.5,14,0,0,1,0,.5f,0))return 40;
                glReadPixels(0,0,480,270,GL_RGBA,GL_UNSIGNED_BYTE,timed.data());
                if(glGetError()!=GL_NO_ERROR)return 41;
                if(seconds==26.){still=timed;continue;}
                int changed=0;
                for(size_t j=0;j<still.size();j++)if(still[j]!=timed[j])changed++;
                if(k<AVSpatialCount&&seconds!=16.){
                    if(changed<500){fprintf(logFile,"chime missing %d %.1f %d\n",k,seconds,changed);return 42;}
                }else if(changed!=0){fprintf(logFile,"chime leak %d %.1f %d\n",k,seconds,changed);return 43;}
            }
        }
        fprintf(logFile,"PASS chimes 13 x hour + half, 9 flat unchanged, no residual after 16s\n");
    }
    for(int k=12;k<=13;k++){
        for(int i=0;i<4;i++)if(!avDraw(&s.gl,0,1920,1080,k,i*.05,14,0,0,1,0,1.f,0))return 6;
        glFinish();double t=monoTime();
        const int n=40;
        for(int i=0;i<n;i++)if(!avDraw(&s.gl,0,1920,1080,k,.25+i*.05,14,0,0,1,0,1.f,0))return 7;
        glFinish();
        fprintf(logFile,"%s 1920x1080 hdr=%d %.3f ms/frame (draw+finish, n=%d)\n",AVKey[k],s.gl.hdr,(monoTime()-t)*1000./n,n);
    }
    s.clear();DestroyWindow(wnd);return status;
}
