// SPDX-License-Identifier: MIT
// Cross-platform acceptance tests use the same linked AetherLang object as Veil.
#include "../windows/glass_material.hpp"
#include <cassert>
#include <cstdio>
#include <chrono>
extern "C" int32_t loom_field(double,float*);
using namespace veilbar;
static int alpha(uint32_t px){return int(px>>24);}
int main(){
    for(int scale=1;scale<=4;scale++){
        int w=1920*scale,h=48*scale;
        std::vector<Span> controls;
        for(int i=0;i<9;i++)controls.push_back({(690+44*i)*scale,(733+44*i)*scale});
        auto main=arrange(w,h,controls,1584*scale,true);
        assert(main.parts.size()==2&&main.parts[0].l>0&&main.parts[1].r<w);
        assert(arrange(w,h,controls,-1,true).parts.empty());
        assert(arrange(w,h,controls,-1,false).parts.size()==1);
        controls.push_back({12*scale,128*scale});
        auto withWeather=arrange(w,h,controls,1584*scale,true);
        assert(withWeather.parts.size()==3);
        controls.push_back({-1,54});
        assert(arrange(w,h,controls,1584*scale,true).parts.empty());
    }
    assert(arrange(1280,48,{{16,48},{50,980}},988,true).parts.size()==1);
    assert(arrange(1280,48,{},976,true).parts.empty());
    assert(arrange(48,1024,{{4,38}},-1,false).parts.empty());
    assert(arrange(1920,48,{{1860,1910}},1720,true).parts.empty());
    int w=2560,h=72;
    auto a=arrange(w,h,{{850,930},{928,1088},{1088,1490}},2080,true);
    std::vector<uint32_t> pixels(w*h),first(w*h),source(w*h*2);
    for(int y=0;y<2*h;y++)for(int x=0;x<w;x++)source[y*w+x]=0xff203563u+((x*19+y*17)&127);
    Backdrop tex{source.data()+w*(h*2-1),w,h*2,-w};
    float q[80]={};
    Material mat;
    int changes=0,minMargin=999,peak=0,core=0,blue=0,warm=0;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<120;i++){
        assert(loom_field(i,q)==0);
        mat.paint(a,pixels.data(),q,tex,false,false,true);
        if(i==0)first=pixels;
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            auto p=pixels[y*w+x];int opacity=alpha(p);
            for(int k=0;k<3;k++)assert(int((p>>(8*k))&255)<=opacity);
            if((x>1550&&x<2030)||x<804||x>=w-1)assert(p==0);
            if(x>880&&x<1420&&y>=h/3&&y<2*h/3)core=std::max(core,opacity);
            peak=std::max(peak,opacity);
            if(opacity>32)minMargin=std::min({minMargin,y,h-y-1});
            // Vary the complete QFT state with a fixed backdrop. No animated
            // color may reach the bevel, including the curved end caps.
            if(first[y*w+x]!=p){
                float rad=h*.5f-a.margin;
                bool inside=false;
                for(auto s:a.parts){
                    float dx=x+.5f-std::clamp(x+.5f,s.l+rad,s.r-rad);
                    if(dx*dx+sq(y+.5f-h*.5f)<sq(rad*18.f/22.f))inside=true;
                }
                assert(inside);
                if(i==3)changes++;
                if((p&255)>((p>>16)&255)+8)blue++;
                if(((p>>16)&255)>(p&255)+8)warm++;
            }
        }
    }
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/120;
    assert(core<=54&&changes>12000&&minMargin>=3&&peak>100&&blue>20000&&warm>20000);
    assert(loom_field(120.,q)==0);
    mat.paint(a,pixels.data(),q,tex,false,false,true);
    assert(pixels==first);
    mat.paint(a,pixels.data(),q,{},true,true,false);
    auto light=pixels;
    assert(loom_field(40.,q)==0);
    mat.paint(a,pixels.data(),q,{},true,true,false);
    assert(pixels==light&&light!=first);
    printf("PASS grouping, fail-open, four scales, QFT loop, static rim, clear gaps, colored interior, premultiplied alpha, reduced motion. Core opacity <= %.1f%%. %.2f ms/frame including assertions\n",100.*core/255.,ms);
}
