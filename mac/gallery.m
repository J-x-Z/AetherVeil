// SPDX-License-Identifier: MIT
#import "gallery.h"
#import <QuartzCore/QuartzCore.h>
static NSColor *tone(unsigned x){
    return [NSColor colorWithSRGBRed:((x>>16)&255)/255. green:((x>>8)&255)/255. blue:(x&255)/255. alpha:1];
}
static NSColor *accent(NSInteger k) {
    unsigned x=0; NSScanner *s=[NSScanner scannerWithString:[AVAccent[k] substringFromIndex:1]];
    [s scanHexInt:&x];return tone(x);
}
static NSTextField *caption(NSView *view,NSRect frame,NSString *text,CGFloat size,NSFontWeight weight,unsigned color) {
    NSTextField *l=[NSTextField labelWithString:text];l.frame=frame;
    l.font=[NSFont systemFontOfSize:size weight:weight];l.textColor=tone(color);
    l.lineBreakMode=NSLineBreakByTruncatingTail;[view addSubview:l];return l;
}
#include "../shared/glass.h"
#import "Splash.h"
@interface AVFlipped:NSView @end
@implementation AVFlipped
- (BOOL)isFlipped{return YES;}
@end
@interface AGSheet:AVFlipped
@property(nonatomic,strong) NSImage *light;
@property(nonatomic) double born,latest;
- (void)move:(double)t impulse:(double)phase;
@end
@implementation AGSheet
- (BOOL)isOpaque{return YES;}
- (void)move:(double)t impulse:(double)phase{
    if(_light&&t-_latest<.124)return;
    _latest=t;if(!_born)_born=t;
    int w=520,h=322;
    NSMutableData *bits=[NSMutableData dataWithLength:w*h*4];
    if(!agFill(bits.mutableBytes,w,h,fmod(t-_born,90000.),phase))return;
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGDataProviderRef src=CGDataProviderCreateWithCFData((__bridge CFDataRef)bits);
    CGImageRef im=CGImageCreate(w,h,8,32,w*4,cs,kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little,src,NULL,true,kCGRenderingIntentDefault);
    _light=[[NSImage alloc]initWithCGImage:im size:NSMakeSize(w,h)];
    CGImageRelease(im);CGDataProviderRelease(src);CGColorSpaceRelease(cs);self.needsDisplay=YES;
}
- (void)drawRect:(NSRect)r {
    (void)r;
    if(!_light){[tone(0x11182a)setFill];NSRectFill(self.bounds);return;}
    [_light drawInRect:self.bounds fromRect:NSZeroRect operation:NSCompositingOperationCopy fraction:1 respectFlipped:YES hints:@{NSImageHintInterpolation:@(NSImageInterpolationHigh)}];
}
@end
static AVFlipped *sheet(NSView *parent,CGFloat radius,CGFloat alpha) {
    AVFlipped *panel=[AVFlipped new];panel.wantsLayer=YES;
    panel.layer.cornerRadius=radius;panel.layer.cornerCurve=kCACornerCurveContinuous;
    panel.layer.masksToBounds=YES;
    panel.layer.borderColor=[NSColor colorWithWhite:1 alpha:.16].CGColor;
    panel.layer.borderWidth=1;
    panel.layer.backgroundColor=[tone(0x263046)colorWithAlphaComponent:alpha].CGColor;
    [parent addSubview:panel];return panel;
}
static NSImage *symbol(NSString *name,CGFloat pt,NSColor *color){
    NSImage *img=[NSImage imageWithSystemSymbolName:name accessibilityDescription:nil];
    NSImageSymbolConfiguration *cfg=[NSImageSymbolConfiguration configurationWithPointSize:pt weight:NSFontWeightMedium];
    return [img imageWithSymbolConfiguration:[cfg configurationByApplyingConfiguration:[NSImageSymbolConfiguration configurationWithPaletteColors:@[color]]]];
}
@interface AGButton:NSButton
@property(nonatomic,strong) NSString *glyph;
@property(nonatomic) CGFloat diameter;
@property(nonatomic) BOOL tinted,above;
@property(nonatomic,strong) NSTrackingArea *hover;
@end
@implementation AGButton
- (BOOL)isFlipped{return YES;}
- (void)updateTrackingAreas{
    [super updateTrackingAreas];if(_hover)[self removeTrackingArea:_hover];
    _hover=[[NSTrackingArea alloc]initWithRect:NSZeroRect options:NSTrackingActiveInActiveApp|NSTrackingInVisibleRect|NSTrackingMouseEnteredAndExited owner:self userInfo:nil];
    [self addTrackingArea:_hover];
}
- (void)mouseEntered:(NSEvent *)e{(void)e;_above=YES;self.needsDisplay=YES;}
- (void)mouseExited:(NSEvent *)e{(void)e;_above=NO;self.needsDisplay=YES;}
- (void)plate{
    NSRect b=NSInsetRect(self.bounds,.75,.75);
    if(_tinted||_above||self.highlighted){
        CGFloat a=self.highlighted?.24:_tinted?.16:.09;
        NSBezierPath *path=[NSBezierPath bezierPathWithRoundedRect:b xRadius:MIN(13.,NSHeight(b)*.42) yRadius:MIN(13.,NSHeight(b)*.42)];
        [[tone(0xb9d7ff)colorWithAlphaComponent:a]setFill];[path fill];
        [[NSColor colorWithWhite:1 alpha:_tinted?.21:.08]setStroke];path.lineWidth=.9;[path stroke];
    }
}
- (void)drawRect:(NSRect)r{
    (void)r;[self plate];
    NSImage *img=symbol(_glyph,_diameter,_tinted?tone(0xbadcff):tone(0xdce7f7));
    if(!img)return;
    NSRect b=self.bounds;NSSize s=img.size;
    NSRect dst=NSMakeRect(round(NSMidX(b)-.5*s.width),round(NSMidY(b)-.5*s.height),s.width,s.height);
    [img drawInRect:dst fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:self.enabled?1:.34 respectFlipped:YES hints:nil];
}
@end
@interface AVTile:AGButton
@property(nonatomic,strong)NSImage *poster;
@property(nonatomic)BOOL selected;
@end
@implementation AVTile
- (void)drawRect:(NSRect)r{
    (void)r;self.tinted=_selected;[self plate];
    NSRect b=self.bounds;CGFloat mid=NSMidY(b), d=MIN(47.,NSHeight(b)-12.);
    NSRect thumb=NSMakeRect(9,mid-d*.5,d,d);
    NSBezierPath *clip=[NSBezierPath bezierPathWithRoundedRect:thumb xRadius:12 yRadius:12];
    [NSGraphicsContext saveGraphicsState];[clip addClip];[tone(0x060816)setFill];NSRectFill(thumb);
    NSSize sz=_poster.size;
    if(sz.height>0){
        CGFloat z=d/sz.height;
        [_poster drawInRect:NSMakeRect(NSMidX(thumb)-sz.width*z*.5,NSMinY(thumb),sz.width*z,d) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:self.highlighted?.60:1 respectFlipped:YES hints:nil];
    }
    [NSGraphicsContext restoreGraphicsState];
    [[NSColor colorWithWhite:1 alpha:.18]setStroke];clip.lineWidth=.8;[clip stroke];
    NSInteger k=self.tag;CGFloat x=NSMaxX(thumb)+13;
    [AVName[k]drawAtPoint:NSMakePoint(x,mid-18) withAttributes:@{NSFontAttributeName:[NSFont systemFontOfSize:14 weight:NSFontWeightMedium],NSForegroundColorAttributeName:tone(0xf0f4fe)}];
    [AVEnglish[k]drawAtPoint:NSMakePoint(x,mid+3) withAttributes:@{NSFontAttributeName:[NSFont systemFontOfSize:11.5 weight:NSFontWeightRegular],NSForegroundColorAttributeName:_selected?tone(0xc5dbf5):tone(0xa3b2c9)}];
    if(_selected){
        NSImage *tick=symbol(@"checkmark",12,tone(0xafd6ff));NSSize n=tick.size;
        [tick drawInRect:NSMakeRect(NSWidth(b)-n.width-12,mid-n.height*.5,n.width,n.height) fromRect:NSZeroRect operation:NSCompositingOperationSourceOver fraction:1 respectFlipped:YES hints:nil];
    }
}
@end
// Only the preview receives gestures. The desktop remains mouse-transparent.
@interface AVStage:NSView
@property(nonatomic,strong) AVDesktop *desk;
@property(nonatomic,strong) AVCanvas *canvas;
@property(nonatomic,strong) CAMetalLayer *metal;
@property(nonatomic) BOOL dirty,retry;
@property(nonatomic) double rehearsal;
@property(nonatomic) BOOL halfHour;
@property(nonatomic) NSUInteger frames;
- (void)setup:(AVDesktop *)d;
- (void)paint;
@end
@implementation AVStage
- (void)setup:(AVDesktop *)d {
    _desk=d;
    _metal=[CAMetalLayer layer];_metal.device=d.studio.device;
    _metal.pixelFormat=MTLPixelFormatBGRA8Unorm_sRGB;
    _metal.opaque=YES;_metal.framebufferOnly=YES;_metal.allowsNextDrawableTimeout=YES;
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    _metal.colorspace=cs;CGColorSpaceRelease(cs);
    _metal.cornerRadius=23;_metal.masksToBounds=YES;
    self.layer=_metal;self.wantsLayer=YES;
    self.toolTip=@"拖动旋转 · 滚轮缩放 · 双击复位";
    [self setAccessibilityElement:YES];[self setAccessibilityRole:NSAccessibilityImageRole];
    [self setAccessibilityLabel:@"壁纸实时预览"];_dirty=YES;
}
- (void)resetCursorRects{
    if(_desk.spatial)[self addCursorRect:self.bounds cursor:NSCursor.openHandCursor];
}
- (void)paint {
    if(!self.window.isVisible || !(self.window.occlusionState&NSWindowOcclusionStateVisible) || !_desk.studio || !_metal.device)return;
    CGFloat sc=MIN(2.,self.window.backingScaleFactor);
    CGSize size=CGSizeMake(round(NSWidth(self.bounds)*sc), round(NSHeight(self.bounds)*sc));
    if(!_canvas||!CGSizeEqualToSize(_metal.drawableSize,size)){
        _canvas=[[AVCanvas alloc] initWithStudio:_desk.studio width:size.width height:size.height];
        _metal.contentsScale=sc;_metal.drawableSize=size;_dirty=YES;
    }
    if(!_dirty&&_desk.frozen)return;
    Inputs u;
    if(![_desk capture:&u])return;
    if(_desk.spatial)u.density=.76;
    if(_rehearsal>0){
        double age=CACurrentMediaTime()-_rehearsal;
        if(!_desk.spatial||_desk.frozen||age>=(_halfHour?10.:16.))_rehearsal=0;
        else u.chime=loom_chime((_halfHour?1800.:0.)+age);
    }
    if(!_canvas)return;
    if([_canvas draw:_metal inputs:u]){_dirty=NO;_frames++;}
    else if(_desk.frozen&&!_retry){
        _retry=YES;
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,80*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
            self->_retry=NO;
            if(self->_dirty&&self->_desk.frozen)[self paint];
        });
    }
}
- (BOOL)acceptsFirstMouse:(NSEvent *)event{(void)event;return YES;}
- (void)mouseDown:(NSEvent *)event{
    if(!_desk.spatial)return;
    if(event.clickCount==2){[_desk resetCamera];_dirty=YES;[self paint];}
    else [NSCursor.closedHandCursor set];
}
- (void)mouseDragged:(NSEvent *)event{
    if(!_desk.spatial)return;
    [_desk setYaw:_desk.yaw+event.deltaX*.009 pitch:_desk.pitch+event.deltaY*.009 zoom:_desk.zoom];_dirty=YES;if(_desk.frozen)[self paint];
}
- (void)mouseUp:(NSEvent *)event{
    (void)event;if(_desk.spatial){[_desk commitCamera];[NSCursor.openHandCursor set];}
}
- (void)scrollWheel:(NSEvent *)event{
    if(!_desk.spatial)return;
    double factor=event.hasPreciseScrollingDeltas?.004:.064;
    [_desk setYaw:_desk.yaw pitch:_desk.pitch zoom:_desk.zoom*exp(event.scrollingDeltaY*factor)];
    [_desk commitCamera];_dirty=YES;if(_desk.frozen)[self paint];
}
- (void)magnifyWithEvent:(NSEvent *)event{
    if(!_desk.spatial)return;
    [_desk setYaw:_desk.yaw pitch:_desk.pitch zoom:_desk.zoom*(1.+event.magnification)];
    [_desk commitCamera];_dirty=YES;if(_desk.frozen)[self paint];
}
@end

@interface AVGallery () <NSWindowDelegate>
@end
@implementation AVGallery {
    AVDesktop *_desk;
    AVStage *_stage;
    AGSheet *_root;
    AVFlipped *_side,*_canvas,*_transport,*_document;
    NSScrollView *_list;
    NSButton *_emblem;
    NSPanel *_splash;
    void *_opening;
    NSTimer *_onset;
    BOOL _introSeen,_replay;
    NSView *_bar,*_rule;
    NSMutableArray<AVTile *> *_tiles;
    NSSegmentedControl *_group,*_rates;
    NSTextField *_title,*_english,*_hint,*_status,*_tip,*_count,*_animation,*_label,*_now;
    AGButton *_dim,*_hide,*_reset,*_clock,*_options,*_fold,*_gallery,*_full,*_next,*_previous;
    NSSwitch *_freeze;
    NSTimer *_timer;
    NSInteger _seenStyle,_seenTab;
    BOOL _collapsed,_focus;
    double _impulse;
}
- (instancetype)initWithDesktop:(AVDesktop *)d {
    if((self=[super init])){
        _desk=d;_seenStyle=-1;_seenTab=-1;
        [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(mode:) name:AVDesktopModeChanged object:d];
    }
    return self;
}
- (AGButton *)button:(NSView *)container icon:(NSString *)glyph label:(NSString *)name action:(SEL)action size:(CGFloat)size{
    AGButton *b=[[AGButton alloc]initWithFrame:NSZeroRect];b.bordered=NO;b.title=@"";b.diameter=size;
    b.glyph=glyph;b.target=self;b.action=action;b.toolTip=name;
    [b setAccessibilityLabel:name];[container addSubview:b];return b;
}
- (void)makeWindow {
    NSRect screen=(NSScreen.mainScreen?:NSScreen.screens.firstObject).visibleFrame;
    CGFloat W=MIN(1180.,MAX(820.,screen.size.width-54.));
    CGFloat H=MIN(730.,MAX(500.,MIN(screen.size.height-72.,W*.656)));
    _window=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,W,H) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable|NSWindowStyleMaskFullSizeContentView backing:NSBackingStoreBuffered defer:NO];
    _window.releasedWhenClosed=NO;_window.restorable=NO;
    _window.title=@"Aether Veil";_window.titleVisibility=NSWindowTitleHidden;
    _window.titlebarAppearsTransparent=YES;_window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    _window.backgroundColor=tone(0x101421);_window.minSize=NSMakeSize(818,505);
    _window.movableByWindowBackground=YES;
    _window.collectionBehavior=NSWindowCollectionBehaviorMoveToActiveSpace|NSWindowCollectionBehaviorFullScreenPrimary;
    _root=[[AGSheet alloc]initWithFrame:NSMakeRect(0,0,W,H)];
    _root.wantsLayer=YES;_root.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    _window.contentView=_root;
    [_root move:CACurrentMediaTime() impulse:0];
    _emblem=[[NSButton alloc]initWithFrame:NSMakeRect(16,40,44,44)];
    _emblem.bordered=NO;_emblem.title=@"";_emblem.imagePosition=NSImageOnly;
    _emblem.imageScaling=NSImageScaleProportionallyDown;_emblem.target=self;_emblem.action=@selector(replay:);
    _emblem.image=[[NSImage alloc]initWithContentsOfFile:[NSBundle.mainBundle pathForResource:@"veil_mark" ofType:@"png"]];
    _emblem.toolTip=@"重播启动动画";[_emblem setAccessibilityLabel:_emblem.toolTip];[_root addSubview:_emblem];
    _bar=[NSView new];_bar.wantsLayer=YES;_bar.layer.cornerRadius=1.5;_bar.layer.backgroundColor=tone(0x9dcfff).CGColor;[_root addSubview:_bar];
    _gallery=[self button:_root icon:@"square.grid.2x2" label:@"切换壁纸列表" action:@selector(collapse:) size:16];
    _hide=[self button:_root icon:@"eye" label:@"隐藏壁纸" action:@selector(hide:) size:17];
    _dim=[self button:_root icon:@"moon" label:@"低亮度" action:@selector(darken:) size:16];
    _options=[self button:_root icon:@"gearshape" label:@"导出与设置" action:@selector(options:) size:17];
    _side=sheet(_root,26,.39);
    caption(_side,NSMakeRect(20,21,165,26),[NSString stringWithUTF8String:ag_brand()],19,NSFontWeightSemibold,0xf3f7ff);
    _fold=[self button:_side icon:@"sidebar.left" label:@"收起壁纸列表" action:@selector(collapse:) size:14];
    _group=[NSSegmentedControl segmentedControlWithLabels:@[@"3D",@"2D"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(category:)];
    _group.segmentStyle=NSSegmentStyleRounded;_group.controlSize=NSControlSizeLarge;
    [_group setWidth:97 forSegment:0];[_group setWidth:97 forSegment:1];
    _group.frame=NSMakeRect(17,58,209,35);[_side addSubview:_group];_group.selectedSegment=_desk.spatial?0:1;
    caption(_side,NSMakeRect(21,109,92,20),@"壁纸",12,NSFontWeightMedium,0xb4c2d8);
    _count=caption(_side,NSMakeRect(138,109,78,20),@"",12,NSFontWeightMedium,0xb4c2d8);_count.alignment=NSTextAlignmentRight;
    _list=[NSScrollView new];_list.drawsBackground=NO;_list.borderType=NSNoBorder;
    _list.hasVerticalScroller=YES;_list.autohidesScrollers=YES;_list.scrollerStyle=NSScrollerStyleOverlay;
    _list.horizontalScrollElasticity=NSScrollElasticityNone;
    _document=[AVFlipped new];_list.documentView=_document;[_side addSubview:_list];
    _tiles=[NSMutableArray new];
    for(int i=0;i<AVCount;i++){
        AVTile *v=[[AVTile alloc]initWithFrame:NSZeroRect];v.tag=i;v.bordered=NO;
        v.title=AVName[i];v.toolTip=AVHint[i];v.target=self;v.action=@selector(pick:);
        v.poster=[[NSImage alloc] initWithContentsOfFile:[NSBundle.mainBundle pathForResource:AVKey[i] ofType:@"png"]];
        [v setAccessibilityLabel:AVName[i]];[v setAccessibilityHelp:AVHint[i]];
        [_tiles addObject:v];[_document addSubview:v];
    }
    _rule=[NSView new];_rule.wantsLayer=YES;_rule.layer.backgroundColor=[NSColor colorWithWhite:1 alpha:.13].CGColor;[_side addSubview:_rule];
    _label=caption(_side,NSZeroRect,@"帧率",12,NSFontWeightMedium,0xb4c2d8);
    _rates=[NSSegmentedControl segmentedControlWithLabels:@[@"15",@"24",@"30",@"60"] trackingMode:NSSegmentSwitchTrackingSelectOne target:self action:@selector(changeRate:)];
    _rates.segmentStyle=NSSegmentStyleRounded;_rates.controlSize=NSControlSizeRegular;
    for(int i=0;i<4;i++)[_rates setWidth:47 forSegment:i];
    [_rates setAccessibilityLabel:@"桌面帧率"];[_side addSubview:_rates];
    _canvas=sheet(_root,26,.35);
    _stage=[[AVStage alloc]initWithFrame:NSZeroRect];[_canvas addSubview:_stage];[_stage setup:_desk];
    _title=caption(_canvas,NSZeroRect,@"",19,NSFontWeightSemibold,0xf2f6ff);
    _english=caption(_canvas,NSZeroRect,@"",14,NSFontWeightMedium,0xcfdcff);
    _animation=caption(_canvas,NSZeroRect,@"动画",12,NSFontWeightRegular,0xc6d3e6);
    _freeze=[NSSwitch new];_freeze.controlSize=NSControlSizeSmall;_freeze.target=self;_freeze.action=@selector(freeze:);
    [_freeze setAccessibilityLabel:@"动画"];[_canvas addSubview:_freeze];
    _full=[self button:_canvas icon:@"viewfinder" label:@"专注预览" action:@selector(focus:) size:16];
    _clock=[self button:_canvas icon:@"clock" label:@"预演整点特效 · 按住 ⇧ 预演半点" action:@selector(rehearse:) size:15];
    _reset=[self button:_canvas icon:@"arrow.counterclockwise" label:@"重置视角" action:@selector(reset:) size:14];
    _hint=caption(_canvas,NSZeroRect,@"",13,NSFontWeightRegular,0xbecce1);
    _transport=sheet(_canvas,22,.61);
    _previous=[self button:_transport icon:@"chevron.left" label:@"上一款" action:@selector(step:) size:12];
    _previous.tag=-1;_previous.frame=NSMakeRect(4,3,37,36);
    _next=[self button:_transport icon:@"chevron.right" label:@"下一款" action:@selector(step:) size:12];
    _next.tag=1;_next.frame=NSMakeRect(117,3,37,36);
    _now=caption(_transport,NSMakeRect(41,11,76,21),@"",14,NSFontWeightMedium,0xe4effe);_now.alignment=NSTextAlignmentCenter;
    _status=caption(_canvas,NSZeroRect,@"",11.5,NSFontWeightMedium,0xa7c4e9);
    _tip=caption(_canvas,NSZeroRect,@"",11.5,NSFontWeightRegular,0xa8b4c7);_tip.alignment=NSTextAlignmentRight;
    _window.delegate=self;[_window center];[self arrange];
}
- (void)rows:(BOOL)move {
    NSInteger tab=_group.selectedSegment, n=tab?AVCount-AVSpatialCount:AVSpatialCount;
    CGFloat extent=NSHeight(_list.contentView.bounds);
    NSInteger visible=MAX(1,MIN(n,(NSInteger)round(extent/61.)));
    CGFloat row=MIN(72.,MAX(48.,extent/visible));
    _document.frame=NSMakeRect(0,0,NSWidth(_list.contentView.bounds),MAX(NSHeight(_list.contentView.bounds),row*n));
    for(AVTile *v in _tiles)v.hidden=(v.tag<AVSpatialCount)!=(tab==0);
    for(int j=0;j<n;j++){
        int k=ag_scene((uint32_t)tab,j);AVTile *v=_tiles[k];
        v.frame=NSMakeRect(0,j*row,NSWidth(_document.frame)-9,row-3);
        v.selected=(v.tag==_desk.style);[v setAccessibilityValue:@(v.selected)];v.needsDisplay=YES;
    }
    if(move){
        AVTile *v=_tiles[_desk.style];
        if(_seenTab!=tab)[_document scrollPoint:NSZeroPoint];
        if(!v.hidden){
            [v scrollRectToVisible:v.bounds];
            CGFloat offset=NSMinY(_list.documentVisibleRect);
            [_document scrollPoint:NSMakePoint(0,round(offset/row)*row)];
        }
        _seenTab=tab;
    }
}
- (void)arrange {
    CGFloat H=NSHeight(_root.bounds),W=NSWidth(_root.bounds),top=32,pad=16,h=H-top-pad;
    _gallery.frame=NSMakeRect(16,104,43,43);_hide.frame=NSMakeRect(16,158,43,43);
    _dim.frame=NSMakeRect(16,H-121,43,43);_options.frame=NSMakeRect(16,H-68,43,43);
    _bar.frame=NSMakeRect(7,118,3,15);
    for(NSView *v in @[_emblem,_bar,_gallery,_hide,_options])v.hidden=_focus;
    _dim.hidden=_focus||!_desk.luminous;_side.hidden=_collapsed||_focus;
    _gallery.tinted=!_collapsed;_bar.hidden=_collapsed||_focus;
    _gallery.needsDisplay=YES;
    _side.frame=NSMakeRect(77,top,241,h);_fold.frame=NSMakeRect(188,14,36,36);
    _list.frame=NSMakeRect(14,133,220,h-237);
    _rule.frame=NSMakeRect(21,h-94,199,1);
    _label.frame=NSMakeRect(20,h-78,199,20);
    _rates.frame=NSMakeRect(17,h-52,210,30);
    CGFloat x=_focus?pad:_collapsed?77:332;
    _canvas.frame=NSMakeRect(x,top,W-x-pad,h);CGFloat w=NSWidth(_canvas.bounds);
    _stage.frame=NSMakeRect(1,1,w-2,h-2);
    _title.frame=NSMakeRect(23,20,50,27);
    _english.frame=NSMakeRect(76,25,w-321,22);
    _hint.frame=NSMakeRect(23,53,w-46,21);
    _full.frame=NSMakeRect(w-56,13,38,38);
    _clock.frame=NSMakeRect(w-245,13,36,38);
    _reset.frame=NSMakeRect(w-203,13,36,38);
    _animation.frame=NSMakeRect(w-151,23,38,22);
    _freeze.frame=NSMakeRect(w-112,21,41,24);
    _transport.frame=NSMakeRect(round((w-158)*.5),h-85,158,42);
    _status.frame=NSMakeRect(23,h-34,w*.56,20);
    _tip.frame=NSMakeRect(w*.56,h-34,w*.44-23,20);
    for(NSView *v in @[_title,_english,_hint,_status,_tip,_animation,_freeze,_transport])v.hidden=_focus;
    _clock.hidden=_reset.hidden=_focus||!_desk.spatial;
    _full.glyph=_focus?@"arrow.down.right.and.arrow.up.left":@"viewfinder";
    _full.toolTip=_focus?@"退出专注预览":@"专注预览";[_full setAccessibilityLabel:_full.toolTip];_full.needsDisplay=YES;
    [self rows:NO];_stage.dirty=YES;
}
- (void)refresh {
    if(!_window)return;
    NSInteger i=_desk.style;BOOL changed=i!=_seenStyle;
    if(changed){_stage.rehearsal=0;_group.selectedSegment=_desk.spatial?0:1;_seenStyle=i;_impulse=CACurrentMediaTime();}
    _count.stringValue=[NSString stringWithFormat:@"%d 款",_group.selectedSegment==0?AVSpatialCount:AVCount-AVSpatialCount];
    [self rows:changed||_seenTab!=_group.selectedSegment];
    _title.stringValue=AVName[i];_english.stringValue=AVEnglish[i];_english.textColor=accent(i);
    _hint.stringValue=AVHint[i];_now.stringValue=AVName[i];
    _tip.stringValue=_desk.spatial?@"拖动旋转  ·  滚轮缩放  ·  双击复位":@"Aether Veil   /   2D";
    _stage.toolTip=_desk.spatial?@"拖动旋转 · 滚轮缩放 · 双击复位":nil;
    NSString *kind=_desk.luminous?@"8 比特 QFT":[NSString stringWithFormat:@"%ld 比特",(long)_desk.wires];
    NSString *state=_desk.hidden?@"桌面已隐藏":_desk.frozen?@"已定格":[NSString stringWithFormat:@"%lu fps",(unsigned long)_desk.effectiveFPS];
    _status.stringValue=_desk.problem?:[NSString stringWithFormat:@"AetherLang   ·   %@   ·   %@",kind,state];
    _dim.hidden=_focus||!_desk.luminous;_clock.hidden=_reset.hidden=_focus||!_desk.spatial;
    _clock.enabled=!_desk.frozen;
    _freeze.state=_desk.frozen?NSControlStateValueOff:NSControlStateValueOn;
    _rates.selectedSegment=[@[@15,@24,@30,@60]indexOfObject:@(_desk.fps)];
    _label.stringValue=_desk.fps==(NSInteger)_desk.effectiveFPS?@"帧率":@"帧率   ·   节能中";
    _dim.toolTip=_desk.dimmed?@"恢复亮度":@"低亮度";_dim.glyph=_desk.dimmed?@"sun.max":@"moon";
    _dim.tinted=_desk.dimmed;_dim.needsDisplay=YES;[_dim setAccessibilityLabel:_dim.toolTip];
    _hide.toolTip=_desk.hidden?@"恢复壁纸":@"隐藏壁纸";_hide.glyph=_desk.hidden?@"eye.slash":@"eye";
    _hide.tinted=_desk.hidden;_hide.needsDisplay=YES;[_hide setAccessibilityLabel:_hide.toolTip];
    [_window invalidateCursorRectsForView:_stage];_stage.dirty=YES;
    [self updatePreview];[_stage paint];
}
- (void)mode:(NSNotification *)n{(void)n;if(_window.isVisible)[self refresh];}
- (void)category:(id)sender{(void)sender;[self refresh];}
- (void)step:(NSButton *)sender{[_desk select:ag_step((int)_desk.style,(int)sender.tag)];[self refresh];}
- (void)pick:(AVTile *)sender{[_desk select:sender.tag];[self refresh];}
- (void)freeze:(id)sender{(void)sender;[_desk toggleFreeze];[self refresh];}
- (void)darken:(id)sender{(void)sender;[_desk toggleDim];[self refresh];}
- (void)rehearse:(id)sender{
    (void)sender;
    if(_desk.frozen||!_desk.spatial)return;
    _stage.halfHour=(NSEvent.modifierFlags&NSEventModifierFlagShift)!=0;
    _stage.rehearsal=CACurrentMediaTime();
    [_stage paint];
}
- (void)reset:(id)sender{(void)sender;[_desk resetCamera];[self refresh];}
- (void)hide:(id)sender{(void)sender;[_desk toggleHidden];[self refresh];}
- (void)changeRate:(NSSegmentedControl *)sender{[_desk changeFPS:[sender labelForSegment:sender.selectedSegment].integerValue];[self refresh];}
- (void)collapse:(id)sender{(void)sender;_collapsed=!_collapsed;[self arrange];[self refresh];}
- (void)focus:(id)sender{(void)sender;_focus=!_focus;[self arrange];[self refresh];}
- (void)options:(NSButton *)sender {
    [_actions popUpMenuPositioningItem:nil atLocation:NSMakePoint(2,NSHeight(sender.bounds)) inView:sender];
}
- (void)tick {
    double t=CACurrentMediaTime();[_stage paint];
    if(!_focus)[_root move:t impulse:exp(-1.8*(t-_impulse))];
}
- (void)updatePreview {
    BOOL active=!_desk.frozen && _window.isVisible && (_window.occlusionState&NSWindowOcclusionStateVisible);
    NSTimeInterval interval=1./MIN(24UL,_desk.effectiveFPS);
    if(!active||fabs(_timer.timeInterval-interval)>.0001){[_timer invalidate];_timer=nil;}
    if(!active||_timer)return;
    __weak AVGallery *owner=self;
    _timer=[NSTimer timerWithTimeInterval:interval repeats:YES block:^(NSTimer *t){
        (void)t;@autoreleasepool {[owner tick];}
    }];
    _timer.tolerance=interval*.06;
    [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
}
- (void)windowDidResize:(NSNotification *)n {
    (void)n;[self arrange];if(_desk.frozen)[_stage paint];
}
- (void)windowDidChangeOcclusionState:(NSNotification *)n {
    (void)n;_stage.dirty=YES;[self updatePreview];if(_desk.frozen)[_stage paint];
}
- (void)windowDidChangeBackingProperties:(NSNotification *)n {
    (void)n;_stage.dirty=YES;if(_desk.frozen)[_stage paint];
}
- (void)endOpening {
    [_onset invalidate];_onset=nil;
    if(_opening){ag_close(_opening);_opening=NULL;}
    [_splash orderOut:nil];_splash=nil;
}
- (void)openingFrame {
    if(!_opening)return;
    AGArtwork *view=(AGArtwork *)_splash.contentView;
    int rc=ag_tick(_opening,view.pixels.mutableBytes,(unsigned)view.edge,AGNow());
    if(rc==1){
        view.caption=ag_caption(_opening);_splash.alphaValue=ag_alpha(_opening);
        [view setNeedsDisplay:YES];if(!_splash.visible)[_splash orderFrontRegardless];
    }else if(rc!=0){
        BOOL show=!_replay;[self endOpening];if(show)[self present];
    }
}
- (void)beginOpening:(BOOL)again {
    if(_opening)return;
    _replay=again;_opening=ag_open(NULL,AGNow());
    BOOL still=NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion&&!again;
    if(!_opening||ag_notice(_opening,still?"AG1:206:1":"AG1:216:1",AGNow())!=1){
        [self endOpening];if(!again)[self present];return;
    }
    _splash=AGNewPanel(_window.screen?:NSScreen.mainScreen);_splash.releasedWhenClosed=NO;
    __weak AVGallery *owner=self;
    _onset=[NSTimer timerWithTimeInterval:1./45. repeats:YES block:^(NSTimer *timer){
        (void)timer;@autoreleasepool{[owner openingFrame];}
    }];
    [NSRunLoop.mainRunLoop addTimer:_onset forMode:NSRunLoopCommonModes];[self openingFrame];
}
- (void)replay:(id)sender {(void)sender;[self beginOpening:YES];}
- (void)show {
    if(!_window)[self makeWindow];
    if(!_introSeen){_introSeen=YES;[self beginOpening:NO];return;}
    if(!_opening)[self present];
}
- (void)present {
    if(@available(macOS 14,*))[NSApp activate];
    else [NSApp activateIgnoringOtherApps:YES];
    if(_window.miniaturized)[_window deminiaturize:nil];
    [_window makeKeyAndOrderFront:nil];
    [self refresh];
}
- (void)windowWillClose:(NSNotification *)n {
    (void)n;[self endOpening];[_timer invalidate];_timer=nil;_stage.canvas=nil;
}
- (void)close {[self endOpening];[_window close];}
@end
