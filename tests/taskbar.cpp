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
    // Same-resolution displays, different right-hand contents, then a
    // full-width hidden placeholder on the secondary screen.
    auto main=anchors(1920,48,806,45,1071,1631,true,nullptr,nullptr);
    auto clock=anchors(1920,48,806,45,1071,-1,false,nullptr,&main);
    assert(main.parts.size()==2&&clock.parts.size()==2&&main.parts[0]==clock.parts[0]);
    assert(main.parts[1].l==1620&&clock.parts[1].l==1832);
    assert(anchors(1920,48,0,48,1920,-1,false,&clock,&main)==clock);
    assert(anchors(1920,48,0,48,1920,-1,false,nullptr,&main)==clock);
    assert(anchors(1920,48,0,48,1920,-1,false,nullptr,nullptr).parts.empty());
    auto less=anchors(1920,48,828,45,1049,1631,true,&main,nullptr);
    assert(less.parts[0].l>main.parts[0].l&&less.parts[1]==main.parts[1]);
    int w=2560,h=72;
    auto a=arrange(w,h,{{850,930},{928,1088},{1088,1490}},2080,true);
    Geometry g=geometry(a);
    assert(g.valid()&&g.count==2&&g.pixels()<w*h);
    auto bad=g;bad.count=4;assert(!bad.valid());
    bad=g;bad.parts[1].l=bad.parts[0].r-1;assert(!bad.valid());
    bad=g;bad.parts[0].r=INT32_MIN;assert(!bad.valid());
    bad=g;bad.h=193;assert(!bad.valid());
    bad=g;bad.w=8193;assert(!bad.valid());
    std::vector<uint32_t> pixels(g.pixels()),first,still;
    float q[80]={};
    int changes=0,peak=0,blue=0,warm=0;
    auto start=std::chrono::steady_clock::now();
    for(int i=0;i<120;i++){
        assert(loom_field(i,q)==0);
        paint(g,pixels.data(),q,true,false);
        if(i==0)first=pixels;
        int offset=0;
        for(int k=0;k<g.count;k++){
            int sw=g.parts[k].r-g.parts[k].l,sh=g.height();
            float radius=sh*.5f;
            for(int y=0;y<sh;y++)for(int x=0;x<sw;x++){
                int j=offset+y*sw+x;
                auto p=pixels[j];int opacity=alpha(p);
                for(int bit=0;bit<24;bit+=8)assert(int((p>>bit)&255)<=opacity);
                peak=std::max(peak,opacity);
                float dx=x+.5f-std::clamp(x+.5f,radius,sw-radius);
                float d=(radius-sqrtf(dx*dx+sq(y+.5f-radius)))*21.f/radius;
                if(d<-1)assert(!p);
                if(first[j]!=p){
                    assert(d>3.79f);
                    if(i==3)changes++;
                    if((p&255)>((p>>16)&255)+7)blue++;
                    if(((p>>16)&255)>(p&255)+7)warm++;
                }
            }
            offset+=sw*sh;
        }
        assert(offset==g.pixels());
    }
    double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/120;
    assert(changes>12000&&peak<=50&&peak>=36&&warm>20000&&blue>20000);
    assert(loom_field(120.,q)==0);
    paint(g,pixels.data(),q,true,false);
    assert(pixels==first);
    paint(g,pixels.data(),q,true,true);assert(pixels!=first);
    paint(g,pixels.data(),q,false,false);still=pixels;
    assert(loom_field(40.,q)==0);
    paint(g,pixels.data(),q,false,false);assert(pixels==still&&still!=first);
    printf("PASS grouping, four scales, frame bounds, QFT loop, static bevel, colored interior, premultiplied alpha, dim and reduced motion. %.2f ms/frame with assertions\n",ms);
}
