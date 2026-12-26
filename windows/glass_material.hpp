// SPDX-License-Identifier: MIT
#pragma once
// Coordinates are physical pixels relative to the Windows taskbar. No HWNDs
// or icon bitmaps enter the material. The shell continues to draw its controls.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace veilbar {
struct Span {
    int l,r;
    bool operator==(const Span &b)const{return l==b.l&&r==b.r;}
};
struct Islands {
    int w=0,h=0,margin=0;
    std::vector<Span> parts;
    bool operator==(const Islands &b)const{
        return w==b.w&&h==b.h&&margin==b.margin&&parts==b.parts;
    }
};
inline int lipWidth(int h){return std::max(3,(h*11+24)/48);}
inline Islands arrange(int w,int h,std::vector<Span> buttons,int tray,bool primary){
    Islands shape;
    // Require a measured app group and, on the main display, a known tray.
    if(h<28||h>192||w<6*h||w>8192||buttons.empty()||buttons.size()>256||
       (primary&&(tray<w/3||tray>=w)))return shape;
    for(auto &b:buttons)if(b.l<0||b.r>w||b.r<=b.l)return shape;
    if(tray>0&&tray<w){
        if(std::none_of(buttons.begin(),buttons.end(),[tray](Span b){return b.l<tray;}))return {};
        buttons.push_back({tray,w});
    }
    std::sort(buttons.begin(),buttons.end(),[](Span a,Span b){return a.l<b.l;});
    int lip=lipWidth(h),pad=std::max(2,(h+8)/16);
    shape.w=w;shape.h=h;shape.margin=pad;
    for(auto b:buttons){
        Span block={std::max(pad,b.l-lip),std::min(w-pad,b.r+lip)};
        if(block.r-block.l<h-2*pad){
            int extra=h-2*pad-(block.r-block.l);
            block.l=std::clamp(block.l-extra/2,pad,w-h+pad);
            block.r=block.l+h-2*pad;
        }
        if(!shape.parts.empty()&&block.l-shape.parts.back().r<std::max(5,h/6))
            shape.parts.back().r=std::max(block.r,shape.parts.back().r);
        else shape.parts.push_back(block);
    }
    // A left-hand widget can legitimately have a third island. A badly
    // fragmented result usually means UI Automation missed a parent.
    if(shape.parts.size()>3)return {};
    for(auto &b:buttons){
        int mid=(b.l+b.r)/2;
        if(mid<pad||mid>=w-pad)continue;
        bool covered=false;
        for(auto s:shape.parts)if(mid>=s.l&&mid<s.r)covered=true;
        if(!covered)return {};
    }
    return shape;
}
// Windows sometimes sizes the hidden task switcher to the whole monitor.
// This is a placeholder, not a change to the actual buttons. Prefer the last
// verified layout. On first reveal use the main Start group as a size hint
// until the secondary tray and task list expose their automation peers.
inline Islands anchors(int w,int h,int start,int startWidth,int end,int tray,bool primary,
                       const Islands *prior,const Islands *main){
    if(w<168||w>8192||h<28||h>192||w<6*h)return {};
    bool known=prior&&prior->w==w&&prior->h==h&&!prior->parts.empty();
    bool usable=start>=0&&startWidth>0&&startWidth<=2*h&&end>start&&end<w;
    if(!usable){
        if(known)return *prior;
        if(primary||!main||main->parts.empty()||main->h<28)return {};
        Span largest{};
        for(auto p:main->parts){
            if(p.r>=main->w-main->margin)continue;
            if(p.r-p.l>largest.r-largest.l)largest=p;
        }
        if(largest.r<=largest.l)return {};
        int width=(largest.r-largest.l-2*lipWidth(main->h))*h/main->h;
        if(width<1||width>w-h)return {};
        start=largest.l>main->w/6?(w-width+1)/2:0;end=start+width;
    }else{
        if(known){
            for(auto part:prior->parts){
                if(std::abs(part.l-std::max(prior->margin,start-lipWidth(h)))<=1&&part.r>=end&&
                   (tray<=0||std::abs(prior->parts.back().l-tray+lipWidth(h))<=1))return *prior;
            }
        }
        if(start>w/6&&start<w/2)end=std::max(end,w-start+(startWidth&1));
    }
    if(!primary&&tray<0)tray=w-(8*h+2)/5;
    if(tray<=end)return known?*prior:Islands{};
    return arrange(w,h,{{start,end}},tray,primary);
}
struct FilmColor {
    float r,g,b;
    FilmColor operator+(FilmColor x)const{return {r+x.r,g+x.g,b+x.b};}
    FilmColor operator*(float v)const{return {r*v,g*v,b*v};}
};
inline float sat(float f){return std::clamp(f,0.f,1.f);}
inline float sq(float a){return a*a;}
inline float ease(float x){x=sat(x);return x*x*(3-2*x);}
inline FilmColor mix(FilmColor a,FilmColor b,float v){return a*(1-v)+b*v;}
inline uint32_t ink(FilmColor c,float a){
    unsigned t=unsigned(sat(a)*255+.5f);
    auto ch=[t](float n){return unsigned(sat(n/255)*t+.5f);};
    return (t<<24)|(ch(c.r)<<16)|(ch(c.g)<<8)|ch(c.b);
}
// A translucent film only. The system's XAML brush handles the optical
// background, and the shell's controls above the brush are untouched.
inline void drawFilm(uint32_t *dst,int w,int h,int offset,int width,const float* q,bool motion,bool dim){
    const FilmColor ice{54,198,255},violet{149,115,255},rose{253,116,187},warm{255,188,123};
    const float r=.5f*h,dp=21.f/r;
    for(int x=0;x<w;x++){
        float dx=x+.5f-std::clamp(x+.5f,r,w-r);
        float a=(x+offset)*1.10f/h,c=cosf(a),s=sinf(a);
        float c2=c*c-s*s,s2=2*c*s;
        float p=s*q[10]-c*q[11],v=c*q[8]+s*q[9],z=s2*q[6]-c2*q[7];
        float y1=.39f*p+.11f*z-.14f;
        float y2=.38f*v-.15f*(s2*q[12]+c2*q[13])+.11f;
        float y3=.24f*(s*q[2]+c*q[3])+.21f*z;
        FilmColor a1=mix(ice,violet,sat(.5f+.54f*(c*q[6]+s*q[7])));
        FilmColor a2=mix(rose,warm,sat(.46f+.54f*(s*q[4]+c*q[5])));
        FilmColor a3=mix(violet,rose,sat(.5f-.46f*v));
        float bin=31*sat((x+offset+.5f)/width);
        int k=int(bin);
        float energy=q[32+k]*(1.f-bin+k)+q[32+std::min(k+1,31)]*(bin-k);
        float drive=motion?(dim?.56f:1.f)*(.83f+.17f*energy/(.029f+energy)):0.f;
        for(int y=0;y<h;y++){
            const float dy=y+.5f-r;
            float d=(r-sqrtf(dx*dx+dy*dy))*dp;
            uint32_t &pixel=dst[y*w+x];
            pixel=0;
            if(d<-.8f)continue;
            const float nx=dx/r,ny=dy/r;
            float glint=sq(sat(-.68f*nx-.76f*ny))+.54f*sq(sat(.82f*nx+.54f*ny));
            float lens=.026f*sat(.35f-.65f*ny)+(.023f+.122f*glint)*ease(1-d/3.6f);
            float shadow=.047f*ease(1-std::abs(d-3.f)/3.6f)*sat(.64f+ny);
            auto wave=[](float dist){return sq(sat(1-sq(dist)));};
            float fade=drive*ease((d-3.8f)/4.1f);
            float b1=(.093f*wave((ny-y1)*1.74f)+.040f*wave((ny-y1)*4.5f))*fade;
            float b2=(.084f*wave((ny-y2)*1.82f)+.033f*wave((ny-y2)*4.0f))*fade;
            float b3=.054f*wave((ny-y3)*2.15f)*fade;
            float sum=lens+shadow+b1+b2+b3;
            if(sum<.001f)continue;
            FilmColor radiance=FilmColor{229,241,255}*lens+FilmColor{12,16,31}*shadow+a1*b1+a2*b2+a3*b3;
            pixel=ink(radiance*(1/sum),std::min(.195f,sum)*ease(d+.48f));
        }
    }
}

// The companion receives tightly packed premultiplied tiles. Pixel data is
// always generated in Veil. The system backdrop never leaves the compositor.
struct Geometry {
    int w,h,pad,count;
    Span parts[3];
    int height()const{return h-pad*2;}
    bool valid()const{
        if(w<168||w>8192||h<28||h>192||h*6>w||pad<1||pad>h/5||count<1||count>3)return false;
        for(int i=0;i<count;i++){
            auto p=parts[i];
            if(p.l<pad||p.l>=w||p.r<=p.l||p.r>w-pad||p.r-p.l<height()||(i>0&&parts[i-1].r>=p.l))return false;
        }
        return true;
    }
    bool operator==(const Geometry &b)const{
        if(w!=b.w||h!=b.h||pad!=b.pad||count!=b.count||!valid())return false;
        for(int i=0;i<count;i++)if(!(parts[i]==b.parts[i]))return false;
        return true;
    }
    int pixels()const{
        int total=0;
        for(int i=0;i<count;i++)total+=(parts[i].r-parts[i].l)*height();
        return total;
    }
};
inline Geometry geometry(const Islands &shape){
    if(shape.parts.size()>3)return {};
    Geometry g{shape.w,shape.h,shape.margin,int(shape.parts.size()),{}};
    std::copy(shape.parts.begin(),shape.parts.end(),g.parts);
    return g.valid()?g:Geometry{};
}
inline void paint(const Geometry &g,uint32_t *pixels,const float *q,bool motion,bool dim){
    for(int i=0;i<g.count;i++){
        auto part=g.parts[i];
        int width=part.r-part.l;
        drawFilm(pixels,width,g.height(),part.l,g.w,q,motion,dim);
        pixels+=width*g.height();
    }
}
} // namespace veilbar
