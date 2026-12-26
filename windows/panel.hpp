// SPDX-License-Identifier: MIT
#pragma once
#include "context.hpp"
#include <windowsx.h>
#include <dwmapi.h>
#include <objidl.h>
#include <gdiplus.h>
#include <shlwapi.h>
#include <shellapi.h>
#include <cwchar>
using std::wstring;
using namespace Gdiplus;
static wstring wide(const char *v){
    int n=MultiByteToWideChar(CP_UTF8,0,v,-1,nullptr,0);if(n<1)return {};
    wstring dst(n,0);MultiByteToWideChar(CP_UTF8,0,v,-1,&dst[0],n);dst.resize(n-1);return dst;
}
static bool loadResource(int id,const BYTE *&p,DWORD &n){
    auto entry=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
    if(!entry)return false;
    n=SizeofResource(nullptr,entry);p=(const BYTE*)LockResource(LoadResource(nullptr,entry));return p&&n>0;
}
struct Artwork {
    IStream *stream=nullptr;
    Image *image=nullptr;
    bool load(int id){
        const BYTE *p;DWORD n;
        if(!loadResource(id,p,n))return false;
        stream=SHCreateMemStream(p,n);if(!stream)return false;
        image=Image::FromStream(stream,FALSE);
        return image&&image->GetLastStatus()==Ok&&image->GetWidth()>0;
    }
    ~Artwork(){delete image;if(stream)stream->Release();}
};
struct Box {
    float x,y,w,h;
    bool contains(float a,float b) const{return a>=x&&a<x+w&&b>=y&&b<y+h;}
    RectF bounds() const{return RectF(x,y,w,h);}
};
static void contour(GraphicsPath &p,Box b,float r){
    float d=std::min(std::min(b.w,b.h),r*2);
    p.AddArc(b.x,b.y,d,d,180.f,90.f);p.AddArc(b.x+b.w-d,b.y,d,d,270.f,90.f);
    p.AddArc(b.x+b.w-d,b.y+b.h-d,d,d,0.f,90.f);p.AddArc(b.x,b.y+b.h-d,d,d,90.f,90.f);
    p.CloseFigure();
}
enum Command { CNone,Files,Hide,Dim,More,Fold,Tab3,Tab2,Reset,Motion,Focus,Prev,Next,Wallpaper,Above,Below,
               Restore,Quit,About,Replay,Chime,AutoStart,StartupSettings,GlassBar,Rate=40,Pick=100 };
struct Hot {int id;Box bounds;};
static constexpr int rates[]={15,24,30,60};
struct Lens {float yaw=0,pitch=0,zoom=1;};
struct Model {
    int displays=0,style=AVDefault,tab=0,offset=0,fps=24,hover=CNone,capacity=7;
    bool dim=false,frozen=false,focus=false,compact=false,applied=false,visible=true;
    Lens lens[AVSpatialCount]{};
    Lens camera() const{return style<AVSpatialCount?lens[style]:Lens();}
    double rehearsal=-1.;bool halfHour=false;
    double origin=AVPhase[AVDefault],start=monoTime();
    double phase()const{return origin+(frozen?0.:monoTime()-start);}
    void toggle(){rehearsal=-1.;origin=phase();start=monoTime();frozen=!frozen;}
    int row() const{return style<AVSpatialCount?(style+1)%AVSpatialCount:style-AVSpatialCount;}
    int count()const{return tab?AVCount-AVSpatialCount:AVSpatialCount;}
    void scroll(int amount){offset=std::clamp(offset+amount,0,std::max(0,count()-capacity));}
    void reveal(){if(row()<offset)offset=row();if(row()>=offset+capacity)offset=row()-capacity+1;scroll(0);}
    void select(int k){
        if(k<0||k>=AVCount)return;
        if(k!=style){rehearsal=-1.;style=k;origin=AVPhase[k];start=monoTime();}
        int t=k>=AVSpatialCount;if(t!=tab){tab=t;offset=0;}reveal();
    }
};
struct Panel {
    Artwork tiles[AVCount],emblem;
    std::vector<uint32_t> sky=std::vector<uint32_t>(520*322);
    double epoch=monoTime(),latest=-1;
    std::vector<Hot> hits;
    Box art{},list{};
    float scale=1,W=1160,H=710;
    bool ready(){
        if(!emblem.load(10))return false;
        for(int k=0;k<AVCount;k++)if(!tiles[k].load(100+k))return false;
        return true;
    }
    void layout(Model &m,int w,int h,float dpi){
        scale=std::max(.5f,std::min({dpi,w/820.f,h/510.f}));
        W=w/scale;H=h/scale;
        float x=m.focus?15:m.compact?78:331;
        art=m.focus?Box{16,16,W-32,H-32}:Box{x+1,95,W-x-18,H-201};
        list={92,139,211,H-272};
        int cap=std::min(13,std::max(3,(int)lroundf(list.h/61.f)));
        if(m.capacity!=cap){m.capacity=cap;m.reveal();}
    }
    int hit(float x,float y)const{for(auto it=hits.rbegin();it!=hits.rend();it++)if(it->bounds.contains(x,y))return it->id;return CNone;}
    static void plate(Graphics &g,Box b,float r,ARGB fill,ARGB edge=0){
        GraphicsPath p;contour(p,b,r);SolidBrush f(fill);g.FillPath(&f,&p);
        if(edge){Pen pen(edge,1.f);g.DrawPath(&pen,&p);}
    }
    static void label(Graphics &g,const wstring &s,Box b,float size,ARGB c=0xffecf3ff,int align=0,bool strong=false,const wchar_t*family=L"Microsoft YaHei UI"){
        Font f(family,size,strong?FontStyleBold:FontStyleRegular,UnitPixel);SolidBrush ink(c);
        StringFormat sf;sf.SetFormatFlags(StringFormatFlagsNoWrap);sf.SetTrimming(StringTrimmingEllipsisCharacter);
        sf.SetAlignment(align==1?StringAlignmentCenter:align==2?StringAlignmentFar:StringAlignmentNear);
        sf.SetLineAlignment(StringAlignmentCenter);g.DrawString(s.c_str(),-1,&f,b.bounds(),&sf,&ink);
    }
    static void icon(Graphics &g,Box b,const wchar_t *s,float size,ARGB c=0xffdce9fc){
        label(g,s,b,size,c,1,false,L"Segoe MDL2 Assets");
    }
    void action(Graphics &g,Model &m,Box b,int id,const wchar_t *glyph,bool active=false,float size=17){
        hits.push_back({id,b});
        if(active||m.hover==id)plate(g,b,12,m.hover==id?0x40b6d7ff:0x2ab6d7ff,0x35ffffff);
        icon(g,b,glyph,size,active?0xffacd8ff:0xffe0e9f9);
    }
    void segment(Graphics &g,Model &m,Box b,int id,const wchar_t*text,bool selected){
        hits.push_back({id,b});
        if(selected||m.hover==id)plate(g,b,9,selected?0xff396fae:0x23acccf9,selected?0x366abcff:0u);
        label(g,text,b,13,selected?0xffffffff:0xffbecde4,1,selected,L"Segoe UI");
    }
    void tile(Graphics &g,Model &m,int k,Box b){
        bool chosen=k==m.style;int id=Pick+k;hits.push_back({id,b});
        if(chosen||m.hover==id)plate(g,b,13,chosen?0x35aacfff:0x1fbadcff,chosen?0x4cdaf0ff:0x18ffffff);
        float d=std::min(47.f,b.h-12.f);Box picture={b.x+9,b.y+(b.h-d)/2,d,d};
        GraphicsPath clip;contour(clip,picture,11);auto saved=g.Save();g.SetClip(&clip);
        Image *image=tiles[k].image;float aspect=(float)image->GetWidth()/image->GetHeight();
        g.DrawImage(image,RectF(picture.x-d*(aspect-1.f)/2.f,picture.y,d*aspect,d));g.Restore(saved);
        Pen rim(0x30ffffff,1);g.DrawPath(&rim,&clip);
        float y=b.y+b.h*.5f;
        label(g,wide(AVName[k]),{b.x+68,y-21,90,24},14);
        label(g,wide(AVEnglish[k]),{b.x+68,y,113,21},12,chosen?0xffc9e2fa:0xffa2b5cf,0,false,L"Segoe UI");
        if(chosen)icon(g,{b.x+b.w-37,y-16,31,32},L"\uE73E",13,0xffaadcff);
    }
    void draw(Graphics &g,Model &m){
        g.ScaleTransform(scale,scale);g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);g.SetInterpolationMode(InterpolationModeHighQualityBilinear);
        hits.clear();
        double t=monoTime()-epoch;
        if(latest<0||(!m.frozen&&t-latest>=.135)){
            agFill(sky.data(),520,322,fmod(t,90000.),exp(-1.8*(monoTime()-m.start)));latest=t;
        }
        Bitmap strip(520,322,520*4,PixelFormat32bppPARGB,(BYTE*)sky.data());
        g.DrawImage(&strip,RectF(-1,-1,W+2,H+2));
        if(m.focus)return;
        hits.push_back({Replay,{15,24,45,45}});g.DrawImage(emblem.image,RectF(15,24,45,45));
        action(g,m,{16,93,43,43},Files,L"\uE80A",!m.compact);
        if(!m.compact)plate(g,{7,107,3,15},2,0xff9dcfff);
        action(g,m,{16,147,43,43},Hide,m.applied?L"\uE7F4":L"\uE7F8",m.applied);
        action(g,m,{16,H-119,43,43},Dim,m.dim?L"\uE706":L"\uE708",m.dim);
        action(g,m,{16,H-66,43,43},More,L"\uE713");
        if(!m.compact){
            plate(g,{77,16,240,H-32},26,0x63232e46,0x42d5e6fb);
            label(g,wide(ag_brand()),{95,29,163,38},19,0xfff0f6ff,0,true,L"Segoe UI");
            action(g,m,{265,30,35,35},Fold,L"\uE89F",false,15);
            plate(g,{94,72,206,35},10,0x26081019,0x1bffffff);
            segment(g,m,{96,74,101,31},Tab3,L"3D",!m.tab);
            segment(g,m,{197,74,101,31},Tab2,L"2D",m.tab==1);
            label(g,L"壁纸",{96,110,60,29},12,0xffb3c4db);
            label(g,std::to_wstring(m.count())+L" 款",{172,110,60,29},12,0xffb3c4db,2);
            action(g,m,{239,109,29,29},Above,L"\uE70E",false,11);
            action(g,m,{271,109,29,29},Below,L"\uE70D",false,11);
            float row=std::min(72.f,list.h/m.capacity);
            for(int i=0;i<m.capacity&&m.offset+i<m.count();i++)tile(g,m,ag_scene(m.tab,m.offset+i),{list.x,list.y+row*i,list.w,row-3});
            if(m.capacity<m.count())plate(g,{307,list.y+list.h*m.offset/m.count(),3,list.h*m.capacity/m.count()},1.5f,0x559cc5f8);
            plate(g,{96,H-120,201,1},.5f,0x30ffffff);
            label(g,L"帧率",{96,H-111,75,31},12,0xffb3c4db);
            label(g,L"FPS",{216,H-111,83,31},11,0xffadbed7,2,false,L"Segoe UI");
            plate(g,{93,H-77,208,35},10,0x32142038,0x1bffffff);
            for(int i=0;i<4;i++)segment(g,m,{95+51.f*i,H-75,51,31},Rate+i,std::to_wstring(rates[i]).c_str(),m.fps==rates[i]);
        }
        float x=art.x-1,w=art.w+2,mid=x+w*.5f;
        int k=m.style;ARGB accent=0xff000000|(unsigned)strtoul(AVAccent[k]+1,nullptr,16);
        plate(g,{x,16,w,H-32},26,0xdc090e1d,0x44d7e6fa);
        label(g,wide(AVName[k]),{x+21,27,60,33},19,0xfff2f6ff,0,true);
        label(g,wide(AVEnglish[k]),{x+77,28,w-338,33},15,accent,0,false,L"Segoe UI");
        label(g,wide(AVHint[k]),{x+21,57,w-42,30},13,0xffb4c4dc);
        if(k<AVSpatialCount&&!m.frozen)action(g,m,{x+w-249,26,37,37},Chime,L"\uE823",false,16);
        if(k<AVSpatialCount)action(g,m,{x+w-208,26,37,37},Reset,L"\uE72C",false,16);
        label(g,L"动画",{x+w-158,27,41,35},12,0xffc6d3e8);
        hits.push_back({Motion,{x+w-161,26,99,37}});
        plate(g,{x+w-115,34,39,21},11,m.frozen?0xff4a5366:0xff5692ec,0x33ffffff);
        SolidBrush thumb(0xfffdfdff);g.FillEllipse(&thumb,x+w-(m.frozen?112.f:94.f),36.5f,16.f,16.f);
        action(g,m,{x+w-57,26,37,37},Focus,L"\uE740",false,16);
        float by=H-91;
        if(w<625)mid=x+82;
        plate(g,{mid-77,by,154,43},21,0xa6253149,0x47cae1ff);
        action(g,m,{mid-73,by+3,38,37},Prev,L"\uE76B",false,13);
        action(g,m,{mid+35,by+3,38,37},Next,L"\uE76C",false,13);
        label(g,wide(AVName[k]),{mid-36,by,72,43},14,0xffeaf2ff,1);
        hits.push_back({Wallpaper,{x+w-164,by-1,143,44}});
        plate(g,{x+w-164,by-1,143,44},20,m.hover==Wallpaper?0xff427dc7:m.applied?0xff213453:0xff3067a9,0x55c9e9ff);
        label(g,m.applied?L"恢复原桌面":L"应用到桌面",{x+w-164,by-1,143,44},14,0xfff0f6ff,1);
        if(w>=625)label(g,k<AVLumenCount?L"AetherLang   ·   8 比特 QFT":L"AetherLang   ·   14 比特",{x+20,by,215,43},12,0xffa6c7f4);
        label(g,m.applied?L"已应用到 "+std::to_wstring(m.displays)+L" 个显示器":L"仅预览",{x+19,H-48,w*.48f,26},11.5f,0xff99abc6);
        label(g,k<AVSpatialCount?L"拖动旋转  ·  滚轮缩放  ·  双击复位":L"2D",{x+w*.51f,H-48,w*.49f-20,26},11.5f,0xffb5c4dc,2);
    }
};
