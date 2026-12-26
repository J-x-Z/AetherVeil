// SPDX-License-Identifier: MIT
// Optional Windows 11 taskbar material. This XAML Diagnostics component
// touches only the passive background behind Explorer's buttons and tray.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#undef GetCurrentTime
#include <unknwn.h>
#include <ocidl.h>
#include <xamlom.h>
#include "glass_channel.hpp"
#include <chrono>
#include <thread>
#include <atomic>
#include <windows.ui.xaml.hosting.desktopwindowxamlsource.h>
#include <string>
#include <winrt/Windows.UI.Xaml.Automation.h>
#include <winrt/Windows.UI.Xaml.Automation.Peers.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.UI.h>
#include <winrt/Windows.UI.Core.h>
#include <winrt/Windows.UI.Xaml.h>
#include <winrt/Windows.UI.Xaml.Controls.h>
#include <winrt/Windows.UI.Xaml.Shapes.h>
#include <winrt/Windows.UI.Xaml.Media.h>
#include <winrt/Windows.UI.Xaml.Media.Imaging.h>
#include <winrt/Windows.UI.Xaml.Hosting.h>
#include <winrt/Windows.Storage.Streams.h>
namespace veilbar {
namespace X=winrt::Windows::UI::Xaml;
namespace C=X::Controls;
namespace M=X::Media;
namespace S=X::Shapes;
namespace H=X::Hosting;
namespace W=winrt::Windows;
using W::UI::Color;
using M::VisualTreeHelper;
using W::Foundation::IInspectable;

struct Surface:std::enable_shared_from_this<Surface> {
    std::shared_ptr<Channel> channel;
    int index;
    C::Grid grid{nullptr};
    S::Rectangle fill{nullptr},line{nullptr};
    C::Canvas art{nullptr};
    X::DispatcherTimer clock{nullptr};
    winrt::event_token tick{};
    bool hadFill=false,hadStroke=false,replaced=false,inserted=false;
    double oldFill=1,oldStroke=1;
    float zoom=1;
    Geometry area{};
    LONG serial=0;
    bool light=false,slow=false;
    std::vector<M::Imaging::WriteableBitmap> tiles;
    std::vector<uint32_t> pixels;
    Surface(std::shared_ptr<Channel> p,S::Rectangle r,int i):channel(std::move(p)),index(i),fill(r){}
    static bool localOpacity(S::Rectangle const& el){
        auto value=el.ReadLocalValue(X::UIElement::OpacityProperty());
        if(value==X::DependencyProperty::UnsetValue())return false;
        if(!value||!value.try_as<W::Foundation::IReference<double>>())throw winrt::hresult_error(E_UNEXPECTED);
        return true;
    }
    static void restoreOne(S::Rectangle const &r,bool local,double original){
        if(!r||r.Opacity()!=0)return;
        if(local)r.Opacity(original);
        else r.ClearValue(X::UIElement::OpacityProperty());
    }
    void undo()noexcept {
        try{if(clock){clock.Stop();if(tick.value)clock.Tick(tick);clock=nullptr;}}catch(...){}
        try{if(replaced)restoreOne(fill,hadFill,oldFill);}catch(...){}
        try{if(replaced)restoreOne(line,hadStroke,oldStroke);}catch(...){}
        try{
            if(inserted){
                auto children=grid.Children();uint32_t pos=0;
                if(children.IndexOf(art,pos))children.RemoveAt(pos);
                inserted=false;
            }
        }catch(...){}
        InterlockedAnd(&channel->data->active,~(1L<<index));
    }
    void pane(C::Canvas const& canvas,Span part){
        int l=part.l,w=part.r-part.l,h=area.height(),pad=area.pad;
        C::Grid pane;
        pane.Width(w/zoom);pane.Height(h/zoom);
        double radius=h/(2.*zoom);
        pane.CornerRadius({radius,radius,radius,radius});
        pane.IsHitTestVisible(false);
        C::Canvas::SetLeft(pane,l/zoom);C::Canvas::SetTop(pane,pad/zoom);
        M::AcrylicBrush glass;
        glass.BackgroundSource(M::AcrylicBackgroundSource::HostBackdrop);
        glass.TintColor(light?Color{255,225,235,251}:Color{255,19,25,43});
        glass.TintOpacity(light?.27:.19);
        glass.TintLuminosityOpacity(light?.28:.23);
        glass.FallbackColor(light?Color{204,211,224,240}:Color{178,27,35,53});
        glass.Opacity(light?.83:.74);
        pane.Background(glass);
        M::Imaging::WriteableBitmap bitmap(w,h);
        C::Image film;
        film.IsHitTestVisible(false);
        film.Stretch(M::Stretch::Fill);film.Source(bitmap);
        X::Automation::AutomationProperties::SetAccessibilityView(film,X::Automation::Peers::AccessibilityView::Raw);
        pane.Children().Append(film);
        canvas.Children().Append(pane);
        tiles.push_back(bitmap);
    }
    void update(){
        auto &s=*channel->data;
        if(s.serial==serial)return;
        Geometry next{};
        bool day=false;
        {
            FrameGuard lock(&s);
            if(!lock)return;
            next=s.views[index].area;
            int off=s.views[index].offset;
            if(!next.valid()||off<0||off>maxPixels-next.pixels())throw winrt::hresult_error(E_BOUNDS);
            pixels.assign(s.pixels+off,s.pixels+off+next.pixels());
            day=s.light!=0;serial=s.serial;
        }
        bool rebuild=!(area==next)||day!=light;
        C::Canvas replacement{nullptr};
        if(rebuild){
            if(std::abs(grid.ActualWidth()*zoom-next.w)>1||std::abs(grid.ActualHeight()*zoom-next.h)>1)
                throw winrt::hresult_error(E_BOUNDS);
            area=next;light=day;
            replacement=C::Canvas{};
            replacement.IsHitTestVisible(false);replacement.AllowDrop(false);
            tiles.clear();
            for(int i=0;i<area.count;i++)pane(replacement,area.parts[i]);
        }
        size_t offset=0;
        for(int i=0;i<area.count;i++){
            auto &tile=tiles[i];
            auto buffer=tile.PixelBuffer();
            size_t size=size_t(area.parts[i].r-area.parts[i].l)*area.height();
            if(buffer.Length()!=size*4||offset+size>pixels.size())throw winrt::hresult_error(E_BOUNDS);
            memcpy(buffer.data(),pixels.data()+offset,size*4);
            tile.Invalidate();offset+=size;
        }
        if(rebuild){
            auto children=grid.Children();uint32_t pos=0;
            if(inserted){
                if(!children.IndexOf(art,pos))throw winrt::hresult_error(E_CHANGED_STATE);
                children.SetAt(pos,replacement);
            }else children.Append(replacement);
            art=std::move(replacement);inserted=true;
        }
    }
    void step()noexcept{
        try{
            if(channel->done()||!fill.IsLoaded()||!grid.IsLoaded()||
               std::abs(grid.ActualWidth()*zoom-area.w)>1||std::abs(grid.ActualHeight()*zoom-area.h)>1){
                if(!channel->done())channel->data->issue=E_CHANGED_STATE;
                undo();return;
            }
            if(bool(channel->data->asleep)!=slow){
                slow=!slow;clock.Interval(std::chrono::milliseconds(slow?180:45));
            }
            update();
        }catch(...){channel->data->issue=winrt::to_hresult().value;undo();}
    }
    void apply(){
        if(channel->done()||!fill.IsLoaded())throw winrt::hresult_error(E_CHANGED_STATE);
        grid=VisualTreeHelper::GetParent(fill).try_as<C::Grid>();
        if(!grid||grid.Children().Size()>12)throw winrt::hresult_error(E_NOINTERFACE);
        for(auto const& child:grid.Children()){
            if(auto rectangle=child.try_as<S::Rectangle>()){
                if(rectangle.Name()==L"BackgroundStroke")line=rectangle;
            }
        }
        zoom=float(fill.XamlRoot().RasterizationScale());
        if(!(zoom>=.8f&&zoom<=4)||std::abs(fill.ActualWidth()-grid.ActualWidth())>2)
            throw winrt::hresult_error(E_BOUNDS);
        oldFill=fill.Opacity();
        if(oldFill<=0)throw winrt::hresult_error(E_CHANGED_STATE);
        hadFill=localOpacity(fill);
        if(line){oldStroke=line.Opacity();hadStroke=localOpacity(line);}
        update();
        if(!inserted||channel->done())throw winrt::hresult_error(E_PENDING);
        clock=X::DispatcherTimer{};clock.Interval(std::chrono::milliseconds(45));
        tick=clock.Tick([self=shared_from_this()](auto const&,auto const&)noexcept{self->step();});
        clock.Start();
        replaced=true;fill.Opacity(0);if(line)line.Opacity(0);
        InterlockedOr(&channel->data->active,1L<<index);
    }
};

using winrt::com_ptr;
struct Observer:winrt::implements<Observer,IVisualTreeServiceCallback2>{
    com_ptr<IXamlDiagnostics> diagnostics;
    std::shared_ptr<Channel> channel;
    volatile LONG selected=0;
    std::atomic<void*> roots[maxBars]{};
    int count=0;
    Observer(com_ptr<IXamlDiagnostics> const& d,std::shared_ptr<Channel> const& p):diagnostics(d),channel(p),count(std::clamp(p->data->count,1,maxBars)){}
    HRESULT STDMETHODCALLTYPE OnElementStateChanged(InstanceHandle,VisualElementState,LPCWSTR)noexcept override{return S_OK;}
    // A taskbar and its XAML source are linked by their actual HWND. Comparing
    // only dimensions would confuse two monitors at the same resolution.
    void observeHost(IInspectable const& o){
        auto host=o.try_as<H::DesktopWindowXamlSource>();
        auto native=o.try_as<IDesktopWindowXamlSourceNative>();
        HWND child{};
        if(!host||!native||FAILED(native->get_WindowHandle(&child))||!child)return;
        HWND bar=GetAncestor(child,GA_ROOT);
        if(!bar||ownerOf(bar)!=GetCurrentProcessId())return;
        auto content=host.Content();if(!content)return;
        for(int i=0;i<count;i++){
            if(channel->data->views[i].identity==uint64_t(bar))
                roots[i].store(content.as<::IUnknown>().get());
        }
    }
    HRESULT STDMETHODCALLTYPE OnVisualTreeChange(ParentChildRelation,VisualElement el,VisualMutationType change)noexcept override{
        if(change!=VisualMutationType::Add||selected==((1L<<count)-1))return S_OK;
        bool host=el.Type&&wcsstr(el.Type,L"DesktopWindowXamlSource");
        if(!host&&(!el.Name||wcscmp(el.Name,L"BackgroundFill")))return S_OK;
        if(channel->done())return S_OK;
        try{
            IInspectable o{nullptr};
            if(FAILED(diagnostics->GetIInspectableFromHandle(el.Handle,reinterpret_cast<::IInspectable**>(winrt::put_abi(o))))||!o)return S_OK;
            if(host){observeHost(o);return S_OK;}
            auto rect=o.try_as<S::Rectangle>();
            if(!rect||!rect.Dispatcher().HasThreadAccess())return S_OK;
            auto parent=VisualTreeHelper::GetParent(rect);
            bool background=false,frame=false;
            int index=-1;
            for(int i=0;i<24&&parent;i++,parent=VisualTreeHelper::GetParent(parent)){
                auto name=winrt::get_class_name(parent);
                if(name==L"Taskbar.TaskbarBackground")background=true;
                if(name==L"Taskbar.TaskbarFrame")frame=true;
                void* id=parent.as<::IUnknown>().get();
                for(int j=0;j<count;j++)if(roots[j].load()==id)index=j;
            }
            if(!background||!frame)return S_OK;
            if(index<0&&count==1&&!FindWindowExW(nullptr,nullptr,L"Shell_SecondaryTrayWnd",nullptr))index=0;
            if(index<0)return S_OK;
            if(InterlockedOr(&selected,1L<<index)&(1L<<index))return S_OK;
            auto target=std::make_shared<Surface>(channel,rect,index);
            rect.Dispatcher().RunAsync(W::UI::Core::CoreDispatcherPriority::Normal,[target]()noexcept{
                try{target->apply();}
                catch(...){target->channel->data->issue=winrt::to_hresult().value;target->undo();}
            });
        }catch(...){if(!host)channel->data->issue=winrt::to_hresult().value;}
        return S_OK;
    }
};
struct Material:winrt::implements<Material,IObjectWithSite> {
    com_ptr<::IUnknown> source;
    HRESULT STDMETHODCALLTYPE SetSite(::IUnknown* site)noexcept override{
        if(!site){source=nullptr;return S_OK;}
        try{
            wchar_t self[MAX_PATH]{},os[MAX_PATH]{};
            if(!GetModuleFileNameW(nullptr,self,MAX_PATH)||!GetWindowsDirectoryW(os,MAX_PATH)||
               _wcsicmp(self,(std::wstring(os)+L"\\explorer.exe").c_str()))return E_ACCESSDENIED;
            auto channel=std::make_shared<Channel>();
            if(!channel->connect(false))return E_ACCESSDENIED;
            source.copy_from(site);
            auto tree=source.as<IVisualTreeService>();
            auto observer=winrt::make_self<Observer>(source.as<IXamlDiagnostics>(),channel);
            // Advise may synchronously visit the initial tree. Never make the
            // shell UI wait for it. Unsubscribe as soon as the brush is found.
            std::thread([channel,tree,observer]()noexcept{
                HRESULT init=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
                if(FAILED(init)){channel->data->issue=init;return;}
                HRESULT result=tree->AdviseVisualTreeChange(observer.get());
                if(SUCCEEDED(result)){
                    LONG all=(1L<<observer->count)-1;
                    for(int i=0;i<80&&!channel->done()&&observer->selected!=all&&!channel->data->issue;i++)Sleep(40);
                    result=tree->UnadviseVisualTreeChange(observer.get());
                    if(SUCCEEDED(result)&&!(observer->selected&1))result=E_NOINTERFACE;
                }
                if(FAILED(result))channel->data->issue=result;
                CoUninitialize();
            }).detach();
            return S_OK;
        }catch(...){return winrt::to_hresult().value;}
    }
    HRESULT STDMETHODCALLTYPE GetSite(REFIID iid,void** p)noexcept override{
        if(!p)return E_POINTER;
        *p=nullptr;
        return source?source->QueryInterface(iid,p):E_FAIL;
    }
};
struct Factory:winrt::implements<Factory,IClassFactory> {
    HRESULT STDMETHODCALLTYPE CreateInstance(::IUnknown *outer,REFIID iid,void **p)noexcept override{
        if(!p)return E_POINTER;*p=nullptr;if(outer)return CLASS_E_NOAGGREGATION;
        try{return winrt::make_self<Material>()->QueryInterface(iid,p);}catch(...){return winrt::to_hresult().value;}
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL)noexcept override{return S_OK;}
};
}
STDAPI DllGetClassObject(REFCLSID id,REFIID iid,void **p){
    if(!p)return E_POINTER;*p=nullptr;if(id!=veilbar::glassClass)return CLASS_E_CLASSNOTAVAILABLE;
    try{return winrt::make_self<veilbar::Factory>()->QueryInterface(iid,p);}catch(...){return winrt::to_hresult().value;}
}
STDAPI DllCanUnloadNow(){
    return winrt::get_module_lock()?S_FALSE:S_OK;
}
