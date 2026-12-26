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
inline Islands arrange(int w,int h,std::vector<Span> buttons,int tray,bool primary){
    Islands shape;
    // Require a measured app group and, on the main display, a known tray.
    if(h<28||h>225||w<6*h||w>32768||buttons.empty()||buttons.size()>256||
       (primary&&(tray<w/3||tray>=w)))return shape;
    for(auto &b:buttons)if(b.l<0||b.r>w||b.r<=b.l)return shape;
    if(tray>0&&tray<w){
        if(std::none_of(buttons.begin(),buttons.end(),[tray](Span b){return b.l<tray;}))return {};
        buttons.push_back({tray,w});
    }
    std::sort(buttons.begin(),buttons.end(),[](Span a,Span b){return a.l<b.l;});
    int lip=std::max(3,h/5),pad=std::max(2,h/14);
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
inline float sat(float x){return std::clamp(x,0.f,1.f);}
inline float sq(float x){return x*x;}
inline float smooth(float x){x=sat(x);return x*x*(3.f-2.f*x);}
struct RGB {
    float r,g,b;
    RGB operator+(RGB f)const{return {r+f.r,g+f.g,b+f.b};}
    RGB operator*(float f)const{return {r*f,g*f,b*f};}
};
inline RGB blend(RGB a,RGB b,float t){return a*(1.f-t)+b*t;}
inline RGB rgb(uint32_t p){
    return {float((p>>16)&255),float((p>>8)&255),float(p&255)};
}
inline uint32_t premul(RGB c,float a){
    unsigned alpha=(unsigned)(sat(a)*255+.5f);
    auto chan=[alpha](float v){return unsigned(sat(v/255.f)*alpha+.5f);};
    return (alpha<<24)|(chan(c.r)<<16)|(chan(c.g)<<8)|chan(c.b);
}

// A source row can be bottom-up (Veil's GL surface) or top-down (tests).
struct Backdrop {
    const uint32_t *origin=nullptr;
    int width=0,height=0,stride=0;
};
// Two separable box passes at quarter resolution soften the wallpaper.
// Only a narrow strip of our own frame is sampled, never the Windows screen.
class Frost {
    std::vector<RGB> a,b;
    int w=0,h=0;
    void blur(int radius,int lines,int length,int step,int advance){
        for(int y=0;y<lines;y++){
            const RGB *src=a.data()+y*advance;
            RGB *dst=b.data()+y*advance;
            RGB sum{};
            for(int j=-radius;j<=radius;j++)sum=sum+src[std::max(0,j)*step];
            float inv=1.f/(2*radius+1);
            for(int x=0;x<length;x++){
                dst[x*step]=sum*inv;
                sum=sum+src[std::min(length-1,x+radius+1)*step]+src[std::max(0,x-radius)*step]*-1.f;
            }
        }
        a.swap(b);
    }
public:
    void prepare(Backdrop source,int height){
        w=h=0;
        if(!source.origin||source.width<8||source.height<height)return;
        w=(source.width+3)/4;h=(source.height+3)/4;a.resize(w*h);b.resize(w*h);
        for(int y=0;y<h;y++)for(int x=0;x<w;x++){
            int sx=std::min(4*x+1,source.width-2),sy=std::min(4*y+1,source.height-2);
            auto p=source.origin+sy*source.stride+sx;
            a[y*w+x]=(rgb(p[0])+rgb(p[1])+rgb(p[source.stride])+rgb(p[source.stride+1]))*.25f;
        }
        int radius=std::max(1,height/24);
        for(int pass=0;pass<2;pass++){
            blur(std::min(radius,w-1),h,w,1,w);
            blur(std::min(radius,h-1),w,h,w,1);
        }
    }
    RGB at(float x,float y,RGB base)const{
        if(!w)return base;
        x=std::clamp(x*.25f,0.f,float(w-1));
        y=std::clamp(y*.25f,0.f,float(h-1));
        int i=(int)x,j=(int)y,x1=std::min(w-1,i+1),y1=std::min(h-1,j+1);
        return blend(blend(a[j*w+i],a[j*w+x1],x-i),blend(a[y1*w+i],a[y1*w+x1],x-i),y-j);
    }
};
struct Material {
    Frost frost;
    // The glass rim is static. Three luminous ribbons share a continuous
    // horizontal phase across all islands. Their shape, hue and energy follow
    // the AetherLang coherences and QFT spectrum.
    static float band(float z){float t=sat(1.f-z*z);return t*t;}
    void paint(const Islands &shape,uint32_t *dst,const float *q,Backdrop src,
               bool light,bool dim,bool shimmer){
        int w=shape.w,h=shape.h;
        std::fill_n(dst,w*h,0u);
        frost.prepare(src,h);
        const int top=std::max(0,src.height-h);
        float radius=.5f*h-shape.margin;
        const RGB ice{42,210,255},iris{133,92,255},rose{255,89,184},gold{255,181,81};
        const RGB pearl{246,250,255},edgeHue{166,196,238};
        RGB base=light?RGB{203,219,240}:RGB{33,48,79};
        for(auto s:shape.parts){
            float left=s.l+radius,right=s.r-radius;
            for(int x=std::max(0,s.l-3);x<std::min(w,s.r+3);x++){
                float u=(x+.5f)/w,a=(x+.5f)*1.21f/h;
                float c=cosf(a),sn=sinf(a);
                float c2=c*c-sn*sn,s2=2.f*sn*c;
                float p=sn*q[10]-c*q[11],v=c*q[8]+sn*q[9],z=s2*q[6]-c2*q[7];
                float wave1=.44f*p+.12f*z-.13f;
                float wave2=.39f*v-.17f*(s2*q[12]+c2*q[13])+.12f;
                float wave3=.26f*(sn*q[2]+c*q[3])+.20f*z-.02f;
                RGB first=blend(ice,iris,sat(.5f+.54f*(c*q[6]+sn*q[7])));
                RGB second=blend(rose,gold,sat(.44f+.53f*(sn*q[4]+c*q[5])));
                RGB third=blend(iris,rose,sat(.51f-.48f*v));
                float bin=sat(u)*31;int k=(int)bin;
                float mass=q[32+k]*(1.f-bin+k)+q[32+std::min(k+1,31)]*(bin-k);
                float energy=mass/(.029f+mass);
                float drive=shimmer?(dim?.56f:1.f)*(.82f+.18f*energy):0.f;
                float dx=x+.5f-std::clamp(x+.5f,left,right);
                for(int y=0;y<h;y++){
                    float dy=y+.5f-h*.5f;
                    float distance=radius-sqrtf(dx*dx+dy*dy);
                    if(distance<-.55f){
                        float shadow=sat(1.f+.38f*distance);
                        if(shadow>0)dst[y*w+x]=premul({5,10,29},shadow*.19f);
                        continue;
                    }
                    float d=distance*22.f/radius;
                    float edge=smooth((6.3f-d)*.16f);
                    float rim=sat(1.18f-fabsf(d-.52f));
                    float caustic=sq(sat(1.f-fabsf(d-2.25f)/1.45f));
                    float slope=.5f-.5f*dy/radius;
                    float lens=edge*(.38f+.40f*edge);
                    // Bend the image inward at the bevel and slightly separate
                    // wavelengths. Texture remains stable when motion is off.
                    float sx=x-dx*lens,sy=top+y-dy*lens;
                    RGB bg=frost.at(sx,sy,base);
                    if(edge>.12f){
                        bg.r=frost.at(sx-1.8f*edge,sy+edge,base).r;
                        bg.b=frost.at(sx+1.8f*edge,sy-edge,base).b;
                    }
                    unsigned hash=(x*131u+y*8191u)*2654435761u;
                    float grain=(float((hash^(hash>>15))&255)/255.f-.5f)*5.f;
                    RGB tint=blend(bg,base,(light?.81f:.58f)-.30f*edge);
                    tint=tint+RGB{grain,grain,grain};
                    tint=blend(tint,pearl,.07f+.19f*sq(slope));
                    tint=blend(tint,edgeHue,.12f*edge+.28f*caustic);
                    tint=blend(tint,pearl,rim*(.29f+.37f*slope));
                    float alpha=.044f+.042f*sq(slope)+edge*(.12f+.10f*slope)+
                                rim*(.19f+.18f*slope)+.085f*caustic;
                    if(d>4.f&&drive>0){
                        float y0=dy/radius;
                        float l1=y0-wave1,l2=y0-wave2,l3=y0-wave3;
                        float a1=.105f*band(l1*2.45f)+.096f*band(l1*13.f);
                        float a2=.093f*band(l2*2.8f)+.077f*band(l2*14.f);
                        float a3=.061f*band(l3*2.5f)+.030f*band(l3*10.f);
                        float sum=a1+a2+a3;
                        if(sum>.0001f){
                            RGB ink=(first*a1+second*a2+third*a3)*(1.f/sum);
                            float film=std::min(.21f-alpha,sum*drive*smooth((d-4.f)*.20f));
                            film=std::max(film,0.f);
                            tint=blend(tint,ink,film/(alpha+film));alpha+=film;
                        }
                    }
                    dst[y*w+x]=premul(tint,sat(alpha)*sat(distance+.55f));
                }
            }
        }
    }
};
} // namespace veilbar
