// SPDX-License-Identifier: MIT
#import "menu.h"
#include "../shared/glass.h"
#import "gallery.h"
#import "login.h"
#import <UniformTypeIdentifiers/UniformTypeIdentifiers.h>

static void attention(void) {
    if(@available(macOS 14,*)) [NSApp activate];
    else [NSApp activateIgnoringOtherApps:YES];
}
static void inform(NSString *title,NSString *message) {
    attention(); NSAlert *a=[NSAlert new]; a.messageText=title;
    a.informativeText=message; [a addButtonWithTitle:@"好"]; [a runModal];
}
static NSURL *resource(NSString *name,NSString *ext){return [NSBundle.mainBundle URLForResource:name withExtension:ext];}
static NSString *labelAt(NSInteger i) {return [NSString stringWithFormat:@"%@    %@",AVName[i],AVEnglish[i]];}

@implementation AVMenu {
    AVDesktop *_desk;
    AVGallery *_gallery;
    NSMenuItem *_summary,*_freeze,*_hidden,*_login,*_rate,*_qubits,*_displays,*_export,*_next,*_spatial,*_classic,*_darken,*_reset;
    NSArray<NSMenuItem *> *_art;
    BOOL _saving;
}
- (NSMenuItem *)add:(NSMenu *)menu title:(NSString *)title action:(SEL)action key:(NSString *)key {
    NSMenuItem *m=[menu addItemWithTitle:title action:action keyEquivalent:key];
    if(action) m.target=self;
    return m;
}
- (NSMenuItem *)group:(NSMenu *)menu title:(NSString *)title {
    NSMenuItem *m=[self add:menu title:title action:NULL key:@""];
    m.submenu=[[NSMenu alloc] initWithTitle:title];
    return m;
}
- (instancetype)initWithDesktop:(AVDesktop *)d {
    self=[super init]; if(!self) return nil;
    _desk=d;
    _gallery=[[AVGallery alloc] initWithDesktop:d];
    _item=[NSStatusBar.systemStatusBar statusItemWithLength:NSVariableStatusItemLength];
    NSImage *mark=[[NSImage alloc]initWithContentsOfURL:resource(@"veil_mark",@"png")];
    mark.size=NSMakeSize(20,20);mark.accessibilityDescription=@"Aether Veil 量子壁纸";
    if(mark) _item.button.image=mark; else _item.button.title=@"AV";
    _item.button.toolTip=@"Aether Veil · 量子壁纸";
    NSMenu *m=[[NSMenu alloc] initWithTitle:@"Aether Veil"];
    m.delegate=self;
    [self add:m title:@"打开壁纸画廊…" action:@selector(gallery:) key:@"g"];
    _summary=[self add:m title:d.summary action:NULL key:@""];
    [m addItem:NSMenuItem.separatorItem];
    NSMutableArray *choices=[NSMutableArray new];
    _spatial=[self group:m title:@"3D  ·  13 款"];
    _classic=[self group:m title:@"2D  ·  9 款"];
    for(int i=0;i<AVCount;i++) {
        NSMenu *list=i<AVSpatialCount?_spatial.submenu:_classic.submenu;
        NSMenuItem *it=[self add:list title:labelAt(i) action:@selector(choose:) key:i>=AVLumenCount?@(i+1-AVLumenCount).stringValue:@""];
        it.tag=i; it.toolTip=AVHint[i];
        NSURL *url=resource(AVKey[i],@"png");
        if(url) {NSImage *img=[[NSImage alloc] initWithContentsOfURL:url];img.size=NSMakeSize(48,27);it.image=img;}
        [choices addObject:it];
        if(i==AVDefault){[list removeItem:it];[list insertItem:it atIndex:0];}
    }
    _art=[choices copy];
    _next=[self add:m title:@"下一款" action:@selector(next:) key:@"n"];
    [m addItem:NSMenuItem.separatorItem];
    _freeze=[self add:m title:@"定格这一帧" action:@selector(freeze:) key:@"p"];
    _darken=[self add:m title:@"低亮度" action:@selector(darken:) key:@"d"];
    _reset=[self add:m title:@"重置 3D 视角" action:@selector(resetCamera:) key:@"r"];
    _hidden=[self add:m title:@"暂时隐藏壁纸" action:@selector(hide:) key:@"h"];
    _export=[self group:m title:@"导出壁纸"];
    NSArray *formats=@[@"手机竖屏    1440 × 3120",@"桌面横屏    3840 × 2160",@"平板方形    2560 × 2560",@"主显示器原尺寸"];
    for(int i=0;i<(int)formats.count;i++) [self add:_export.submenu title:formats[i] action:@selector(exportPNG:) key:@""].tag=i;
    NSMenu *options=[self group:m title:@"运行设置"].submenu;
    _qubits=[self group:options title:@"模拟比特数"];
    for(int i=4;i<=14;i++) [self add:_qubits.submenu title:@(i).stringValue action:@selector(wires:) key:@""].tag=i;
    _rate=[self group:options title:@"目标帧率"];
    for(NSNumber *v in @[@15,@24,@30,@60]) [self add:_rate.submenu title:[v.stringValue stringByAppendingString:@" fps"] action:@selector(rate:) key:@""].tag=v.integerValue;
    _rate.toolTip=@"低电量模式或高温时自动限制到 15 fps";
    _displays=[self add:options title:@"所有显示器" action:@selector(displays:) key:@""];
    [self add:options title:@"重建桌面窗口" action:@selector(rebuild:) key:@""];
    [options addItem:NSMenuItem.separatorItem];
    _login=[self add:options title:@"登录时启动" action:@selector(login:) key:@""];
    [self add:options title:@"系统的登录项设置…" action:@selector(loginSettings:) key:@""];
    [m addItem:NSMenuItem.separatorItem];
    [self add:m title:@"关于 Aether Veil" action:@selector(about:) key:@""];
    [self add:m title:@"退出 Aether Veil" action:@selector(quit:) key:@"q"];
    // Standard shortcuts for the gallery without global event monitors.
    if(!NSApp.mainMenu){
        NSMenu *bar=[NSMenu new];
        NSMenuItem *top=[bar addItemWithTitle:@"Aether Veil" action:NULL keyEquivalent:@""];
        NSMenu *commands=[[NSMenu alloc] initWithTitle:@"Aether Veil"];top.submenu=commands;
        [self add:commands title:@"打开壁纸画廊…" action:@selector(gallery:) key:@"g"];
        [self add:commands title:@"下一款" action:@selector(next:) key:@"n"];
        [self add:commands title:@"定格 / 继续" action:@selector(freeze:) key:@"p"];
        [self add:commands title:@"隐藏 / 恢复" action:@selector(hide:) key:@"h"];
        for(int i=AVLumenCount;i<AVCount;i++) [self add:commands title:labelAt(i) action:@selector(choose:) key:@(i+1-AVLumenCount).stringValue].tag=i;
        [commands addItemWithTitle:@"关闭画廊" action:@selector(performClose:) keyEquivalent:@"w"];
        [self add:commands title:@"退出 Aether Veil" action:@selector(quit:) key:@"q"];
        NSApp.mainMenu=bar;
    }
    _item.menu=m;_gallery.actions=m;
    [self menuNeedsUpdate:m];
    return self;
}
- (void)menuNeedsUpdate:(NSMenu *)m {
    (void)m;
    _summary.title=_desk.summary;
    _item.button.toolTip=[NSString stringWithFormat:@"Aether Veil · %@ · %@",AVName[_desk.style],_desk.summary];
    for(NSMenuItem *it in _art) it.state=it.tag==_desk.style?NSControlStateValueOn:NSControlStateValueOff;
    _darken.state=_desk.dimmed;
    _darken.hidden=!_desk.luminous;_reset.hidden=!_desk.spatial;
    _spatial.title=_desk.spatial?[NSString stringWithFormat:@"3D    %@",AVName[_desk.style]]:@"3D  ·  13 款";
    _classic.title=_desk.spatial?@"2D  ·  9 款":[NSString stringWithFormat:@"2D    %@",AVName[_desk.style]];
    _qubits.title=[NSString stringWithFormat:@"模拟比特数   %ld",(long)_desk.wires];
    _qubits.hidden=_desk.luminous;
    _rate.title=[NSString stringWithFormat:@"目标帧率   %ld fps",(long)_desk.fps];
    for(NSMenuItem *it in _qubits.submenu.itemArray)it.state=it.tag==_desk.wires;
    for(NSMenuItem *it in _rate.submenu.itemArray)it.state=it.tag==_desk.fps;
    _displays.state=_desk.allDisplays;
    _freeze.title=_desk.frozen?@"继续实时模拟":@"定格这一帧";
    _hidden.title=_desk.hidden?@"恢复量子壁纸":@"暂时隐藏壁纸";
    _export.title=_saving?@"正在导出…":@"导出壁纸";
    SMAppServiceStatus status=SMAppService.mainAppService.status;
    _login.state=loginState(status);
    [_gallery refresh];
    _login.toolTip=@"仅由你启用；如系统要求，请在登录项设置中允许。";
    _login.title=status==SMAppServiceStatusRequiresApproval?@"登录时启动（待允许，点此取消）":
                 status==SMAppServiceStatusNotFound?@"登录时启动…":@"登录时启动";
}
- (void)show {
    [_gallery show];
}
- (void)gallery:(id)s {(void)s;[self show];}
- (void)remove { [_gallery close];if(_item){[NSStatusBar.systemStatusBar removeStatusItem:_item]; _item=nil;} }
- (void)choose:(NSMenuItem *)s {[_desk select:s.tag];[_gallery refresh];}
- (void)next:(id)s {(void)s; [_desk select:ag_step((int)_desk.style,1)];[_gallery refresh];}
- (void)freeze:(id)s {(void)s; [_desk toggleFreeze];[_gallery refresh];}
- (void)darken:(id)s {(void)s;if(_desk.luminous)[_desk toggleDim];[_gallery refresh];}
- (void)resetCamera:(id)s {(void)s;[_desk resetCamera];[_gallery refresh];}
- (void)hide:(id)s {(void)s; [_desk toggleHidden];[_gallery refresh];}
- (void)rate:(NSMenuItem *)s {[_desk changeFPS:s.tag];[_gallery refresh];}
- (void)wires:(NSMenuItem *)s {[_desk changeWires:s.tag];[_gallery refresh];}
- (void)displays:(id)s {(void)s; [_desk toggleAllDisplays];[_gallery refresh];}
- (void)rebuild:(id)s {(void)s; [_desk rebuild];[_gallery refresh];}
- (void)quit:(id)s {(void)s; [NSApp terminate:nil];}
- (void)loginSettings:(id)s {(void)s; [SMAppService openSystemSettingsLoginItems];}
- (void)loginGuide:(NSString *)reason {
    attention();NSAlert *a=[NSAlert new];a.messageText=@"在系统设置中管理登录启动";
    a.informativeText=[NSString stringWithFormat:@"%@\n\n打开「通用 → 登录项与扩展」，在「登录时打开」里点 ＋，按 ⇧⌘G 并输入以下路径，选取 App 后点「添加」。如果已在列表里，无需重复添加。要取消，选中它点 −。\n\n%@",reason,NSBundle.mainBundle.bundlePath];
    [a addButtonWithTitle:@"打开登录项设置"];[a addButtonWithTitle:@"在访达中显示 App"];[a addButtonWithTitle:@"取消"];
    NSModalResponse response=[a runModal];
    if(response==NSAlertFirstButtonReturn)[SMAppService openSystemSettingsLoginItems];
    if(response==NSAlertSecondButtonReturn)[self reveal:NSBundle.mainBundle.bundleURL];
}
- (void)login:(id)s {
    (void)s;
    SMAppService *app=SMAppService.mainAppService;
    if(app.status==SMAppServiceStatusNotFound){
        // A local ad-hoc bundle can have no discoverable service yet. Offer
        // registration on explicit request, never infer success from attempts.
        attention();NSAlert *a=[NSAlert new];a.messageText=@"登录时启动 Aether Veil？";
        a.informativeText=@"系统当前没有找到此 App 的登录服务。可以先尝试向系统注册，或在登录项设置里手动添加。若已经手动添加，请只在系统设置中管理。";
        [a addButtonWithTitle:@"尝试启用"];[a addButtonWithTitle:@"手动管理…"];[a addButtonWithTitle:@"取消"];
        NSModalResponse answer=[a runModal];
        if(answer==NSAlertSecondButtonReturn){[self loginGuide:@"系统未找到登录服务。请按下面的步骤检查现有登录项。" ];return;}
        if(answer!=NSAlertFirstButtonReturn || app.status!=SMAppServiceStatusNotFound)return;
    }
    BOOL enabling=loginState(app.status)==NSControlStateValueOff;
    BOOL pending=NO;NSError *e=nil;
    BOOL ok=toggleLoginItem((id<AVLoginProvider>)app,&e,&pending);
    if(!ok) [self loginGuide:e.localizedDescription?:@"系统没有接受更改，请手动检查登录项。"];
    else if(pending) [SMAppService openSystemSettingsLoginItems];
    else if(enabling && app.status!=SMAppServiceStatusEnabled)
        [self loginGuide:@"注册请求已发送，但尚未确认启用。请先检查列表。"];
    [self menuNeedsUpdate:_item.menu];
}
- (void)about:(id)s {
    (void)s;
    inform(@"Aether Veil  0.6.0",@"3D · 13 款    /    2D · 9 款\n\n新作由本机 AetherLang 8 比特量子模拟驱动，使用 256 点量子傅立叶变换和 Metal 实时绘制。\n\n在画廊拖动预览可旋转，滚轮缩放，双击复位。每款单独保存视角。关闭画廊后，可从菜单栏 V 形图标切换，退出后恢复原桌面。\n\nAether Veil · J-x-Z · MIT\nAetherLang · AetherGlass · Apache-2.0");
}
- (NSURL *)destination:(NSString *)filename type:(UTType *)type {
    attention();
    NSSavePanel *panel=NSSavePanel.savePanel;
    panel.allowedContentTypes=@[type]; panel.canCreateDirectories=YES;
    panel.nameFieldStringValue=filename;
    return [panel runModal]==NSModalResponseOK?panel.URL:nil;
}
- (void)reveal:(NSURL *)url {[NSWorkspace.sharedWorkspace activateFileViewerSelectingURLs:@[url]];}
- (void)exportPNG:(NSMenuItem *)s {
    if(_saving)return;
    NSUInteger w=0,h=0;
    switch(s.tag) {
        case 0:w=1440;h=3120;break;
        case 1:w=3840;h=2160;break;
        case 2:w=2560;h=2560;break;
        case 3:{NSScreen *main=NSScreen.screens.firstObject;w=llround(main.frame.size.width*main.backingScaleFactor);h=llround(main.frame.size.height*main.backingScaleFactor);break;}
        default:return;
    }
    Inputs u;
    AVStudio *studio=_desk.studio;
    if(!studio || ![_desk capture:&u] || !w || !h || w>8192 || h>8192 || w*h>34600000){inform(@"无法导出",@"请检查渲染器或选择较小的尺寸。");return;}
    if(_desk.spatial)u.density=MIN(2.5,MAX(1.,sqrt(w*h/2000000.)));
    NSString *file=[NSString stringWithFormat:@"%@-%lux%lu.png",AVName[(int)u.style],(unsigned long)w,(unsigned long)h];
    NSURL *url=[self destination:file type:UTTypePNG]; if(!url)return;
    _saving=YES;
    dispatch_async(dispatch_get_global_queue(QOS_CLASS_USER_INITIATED,0),^{ @autoreleasepool {
        AVCanvas *canvas=[[AVCanvas alloc] initWithStudio:studio width:w height:h];
        NSData *image=[canvas png:u]; NSError *error=nil;
        BOOL ok=image && [image writeToURL:url options:NSDataWritingAtomic error:&error];
        dispatch_async(dispatch_get_main_queue(),^{
            self->_saving=NO;
            if(ok) [self reveal:url];
            else inform(@"导出失败",error.localizedDescription?:@"无法生成壁纸，请尝试较小的尺寸。");
        });
    }});
}
@end
