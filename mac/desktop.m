// SPDX-License-Identifier: MIT
#import "desktop.h"
#import <QuartzCore/QuartzCore.h>

NSNotificationName const AVDesktopModeChanged=@"AVDesktopModeChanged";
@interface AVWindow : NSWindow @end
@implementation AVWindow
- (BOOL)canBecomeKeyWindow {return NO;}
- (BOOL)canBecomeMainWindow {return NO;}
@end

@interface AVSurface : NSObject
@property(nonatomic,strong) AVWindow *window;
@property(nonatomic,strong) CAMetalLayer *layer;
@property(nonatomic,strong) AVCanvas *canvas;
@property(nonatomic) BOOL dirty;
@property(nonatomic) unsigned miss;
- (instancetype)initWithScreen:(NSScreen *)screen level:(NSInteger)level studio:(AVStudio *)studio;
@end
@implementation AVSurface
- (instancetype)initWithScreen:(NSScreen *)screen level:(NSInteger)level studio:(AVStudio *)studio {
    self=[super init]; if(!self) return nil;
    NSRect r=screen.frame;
    if(NSIsEmptyRect(r)) return nil;
    _window=[[AVWindow alloc] initWithContentRect:r styleMask:NSWindowStyleMaskBorderless backing:NSBackingStoreBuffered defer:NO];
    _window.releasedWhenClosed=NO;
    _window.restorable=NO; _window.canHide=NO; _window.excludedFromWindowsMenu=YES;
    _window.opaque=YES; _window.hasShadow=NO; _window.ignoresMouseEvents=YES;
    _window.backgroundColor=[NSColor colorWithSRGBRed:.016 green:.016 blue:.025 alpha:1];
    _window.collectionBehavior=NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle | NSWindowCollectionBehaviorFullScreenNone | NSWindowCollectionBehaviorCanJoinAllSpaces;
    _window.animationBehavior=NSWindowAnimationBehaviorNone;
    _window.level=level; [_window setFrame:r display:NO];
    if(_window.level!=level || !NSEqualRects(_window.frame,r) || !_window.ignoresMouseEvents) {[_window close];return nil;}
    double scale=screen.backingScaleFactor;
    double width=r.size.width*scale,height=r.size.height*scale;
    if(!(width>=1 && height>=1 && width<=65536 && height<=65536)) {[_window close];return nil;}
    // Keep the whole aspect ratio on extremely large/virtual displays.
    double cap=MIN(1.,MIN(8192./MAX(width,height),sqrt(4500000./(width*height))));
    NSUInteger w=MAX(1LL,llround(width*cap)),h=MAX(1LL,llround(height*cap));
    _canvas=[[AVCanvas alloc] initWithStudio:studio width:w height:h];
    if(!_canvas) {[_window close];return nil;}
    _layer=[CAMetalLayer layer]; _layer.device=studio.device; _layer.opaque=YES;
    _layer.pixelFormat=MTLPixelFormatBGRA8Unorm_sRGB;
    _layer.framebufferOnly=YES; _layer.contentsScale=scale; _layer.allowsNextDrawableTimeout=YES;
    CGColorSpaceRef space=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    _layer.colorspace=space; CGColorSpaceRelease(space);
    _window.contentView.layer=_layer; _window.contentView.wantsLayer=YES;
    _layer.drawableSize=CGSizeMake(w,h);
    _dirty=YES;
    return self;
}
@end

static BOOL exposed(AVSurface *s) {
    return s.window.visible && (s.window.occlusionState&NSWindowOcclusionStateVisible)!=0;
}
static BOOL validFPS(NSInteger fps){return fps==15 || fps==24 || fps==30 || fps==60;}
static double phaseNow(void){return CACurrentMediaTime();}

@implementation AVDesktop {
    NSMutableArray<AVSurface *> *_surfaces;
    NSTimer *_timer;
    int32_t _cursor;
    float _cache[32];
    double _held,_anchor,_origin;
    BOOL _sleep,_displaySleep,_away,_changing,_started,_fatal,_retryScheduled,_automaticFreeze;
    NSUInteger _generation;
}
- (instancetype)initWithPreferences:(NSUserDefaults *)prefs {
    self=[super init]; if(!self) return nil;
    _preferences=prefs;
    _surfaces=[NSMutableArray new];
    _cursor=-1;
    _style=AVDefault;
    NSString *key=[prefs stringForKey:@"art"];
    for(int i=0;i<AVCount;i++) if([key isEqual:AVKey[i]]) _style=i;
    _wires=[prefs integerForKey:@"qubits"];
    if(_wires<4 || _wires>14) _wires=14;
    _fps=[prefs integerForKey:@"frameRate"];
    if(!validFPS(_fps)) _fps=24;
    _anchor=phaseNow();_origin=self.luminous?AVPhase[_style]:fmod(NSDate.date.timeIntervalSince1970,2048.);
    _dimmed=[prefs boolForKey:@"spatialDim"];
    [self loadCamera];
    _allDisplays=![prefs boolForKey:@"primaryOnly"];
    return self;
}
- (void)start {
    if(_started)return;
    _started=YES;
    if(NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion && !_frozen){
        _held=self.phase;_frozen=YES;_automaticFreeze=YES;
    }
    NSNotificationCenter *nc=NSNotificationCenter.defaultCenter;
    [nc addObserver:self selector:@selector(reconfigure:) name:NSApplicationDidChangeScreenParametersNotification object:nil];
    [nc addObserver:self selector:@selector(power:) name:NSProcessInfoPowerStateDidChangeNotification object:nil];
    [nc addObserver:self selector:@selector(power:) name:NSProcessInfoThermalStateDidChangeNotification object:nil];
    NSNotificationCenter *wc=NSWorkspace.sharedWorkspace.notificationCenter;
    for(NSString *name in @[NSWorkspaceWillSleepNotification,NSWorkspaceDidWakeNotification,
        NSWorkspaceScreensDidSleepNotification,NSWorkspaceScreensDidWakeNotification,
        NSWorkspaceSessionDidResignActiveNotification,NSWorkspaceSessionDidBecomeActiveNotification,
        NSWorkspaceActiveSpaceDidChangeNotification,NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification]) {
        [wc addObserver:self selector:@selector(workspace:) name:name object:nil];
    }
    [self rebuild];
}
- (void)stopTimer {[_timer invalidate]; _timer=nil;}
- (void)closeSurfaces {
    [self stopTimer];
    for(AVSurface *s in _surfaces) {
        [NSNotificationCenter.defaultCenter removeObserver:self name:NSWindowDidChangeOcclusionStateNotification object:s.window];
        [s.window orderOut:nil]; [s.window close];
    }
    [_surfaces removeAllObjects];
}
- (void)stop {
    ++_generation; _started=NO;
    [NSNotificationCenter.defaultCenter removeObserver:self];
    [NSWorkspace.sharedWorkspace.notificationCenter removeObserver:self];
    [self closeSurfaces];
}
- (void)rebuild {
    if(!_started || _changing) return;
    _changing=YES; ++_generation;
    [self closeSurfaces];
    _cursor=-1; _problem=nil; _fatal=NO;
    int32_t level=0;
    if(!_studio) {
        NSError *err=nil;
        _studio=[[AVStudio alloc] initWithError:&err];
        if(!_studio) {_problem=@"Metal 初始化失败";NSLog(@"Aether Veil: %@",err);}
    }
    if(desktop_level(&level)!=0 || level>=CGWindowLevelForKey(kCGDesktopIconWindowLevelKey) || level<=CGWindowLevelForKey(kCGDesktopWindowLevelKey) || level>=CGWindowLevelForKey(kCGNormalWindowLevelKey)) {
        _problem=@"无法安全取得桌面层级";
    }
    if(!_problem) {
        NSMutableSet *frames=[NSMutableSet new];
        for(NSScreen *screen in NSScreen.screens) {
            NSValue *rect=[NSValue valueWithRect:screen.frame];
            if([frames containsObject:rect]) continue;
            [frames addObject:rect];
            AVSurface *s=[[AVSurface alloc] initWithScreen:screen level:level studio:_studio];
            if(s) {
                [_surfaces addObject:s];
                [NSNotificationCenter.defaultCenter addObserver:self selector:@selector(visibility:) name:NSWindowDidChangeOcclusionStateNotification object:s.window];
                if(!_hidden) [s.window orderBack:nil];
            } else {_problem=@"有显示器未能建立桌面窗口";}
            if(!_allDisplays) break;
        }
        if(!_surfaces.count && !_problem) _problem=@"等待显示器";
    }
    _changing=NO; [self reconcile];
}
- (void)reconfigure:(NSNotification *)note {
    (void)note;
    if(!NSThread.isMainThread){dispatch_async(dispatch_get_main_queue(),^{[self reconfigure:nil];});return;}
    if(!_started) return;
    NSUInteger epoch=++_generation;
    dispatch_after(dispatch_time(DISPATCH_TIME_NOW,200*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
        if(self->_started && self->_generation==epoch) [self rebuild];
    });
}
- (void)workspace:(NSNotification *)note {
    if(!NSThread.isMainThread){dispatch_async(dispatch_get_main_queue(),^{[self workspace:note];});return;}
    NSString *n=note.name;
    if([n isEqual:NSWorkspaceWillSleepNotification]) _sleep=YES;
    if([n isEqual:NSWorkspaceDidWakeNotification]) _sleep=NO;
    if([n isEqual:NSWorkspaceScreensDidSleepNotification]) _displaySleep=YES;
    if([n isEqual:NSWorkspaceScreensDidWakeNotification]) _displaySleep=NO;
    if([n isEqual:NSWorkspaceSessionDidResignActiveNotification]) _away=YES;
    if([n isEqual:NSWorkspaceSessionDidBecomeActiveNotification]) _away=NO;
    if([n isEqual:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification]){
        if(NSWorkspace.sharedWorkspace.accessibilityDisplayShouldReduceMotion){
            if(!_frozen){_held=self.phase;_frozen=YES;_automaticFreeze=YES;}
        } else if(_automaticFreeze){_origin=_held;_anchor=phaseNow();_frozen=NO;_automaticFreeze=NO;}
    }
    [self invalidateArt];
    if([n isEqual:NSWorkspaceAccessibilityDisplayOptionsDidChangeNotification])
        [NSNotificationCenter.defaultCenter postNotificationName:AVDesktopModeChanged object:self];
}
- (void)power:(NSNotification *)note {
    (void)note;
    if(!NSThread.isMainThread){dispatch_async(dispatch_get_main_queue(),^{[self power:nil];});return;}
    [self stopTimer]; [self reconcile];
    [NSNotificationCenter.defaultCenter postNotificationName:AVDesktopModeChanged object:self];
}
- (void)visibility:(NSNotification *)note {
    for(AVSurface *s in _surfaces) if(s.window==note.object) s.dirty=YES;
    [self reconcile];
}
- (void)invalidateArt {
    for(AVSurface *s in _surfaces) s.dirty=YES;
    [self reconcile];
}
- (NSUInteger)effectiveFPS {
    NSProcessInfo *pi=NSProcessInfo.processInfo;
    return (pi.lowPowerModeEnabled || pi.thermalState>=NSProcessInfoThermalStateSerious)?15:_fps;
}
- (NSUInteger)screens {return _surfaces.count;}
- (NSUInteger)visible {
    if(!_started || _sleep || _displaySleep || _away || _hidden || _changing || _fatal) return 0;
    NSUInteger n=0; for(AVSurface *s in _surfaces) n+=exposed(s); return n;
}
- (BOOL)running {return _timer.valid;}
- (BOOL)spatial {return _style<AVSpatialCount;}
- (BOOL)luminous {return _style<AVLumenCount;}
- (double)phase {
    return _frozen?_held:fmod(_origin+fmax(0.,phaseNow()-_anchor),self.luminous?120.:2048.);
}
- (NSString *)cameraKey {return [@"camera." stringByAppendingString:AVKey[_style]];}
- (void)loadCamera {
    _zoom=1.;_pitch=0;_yaw=0;
    if(!self.spatial)return;
    NSArray *c=[_preferences arrayForKey:self.cameraKey];
    if(c.count==3 && [c[0] isKindOfClass:NSNumber.class]&&[c[1] isKindOfClass:NSNumber.class]&&[c[2] isKindOfClass:NSNumber.class]){
        double yaw=[c[0] doubleValue],pitch=[c[1] doubleValue],zoom=[c[2] doubleValue];
        if(fabs(yaw)<=3.15 && fabs(pitch)<=1.5 && zoom>=.52 && zoom<=2.2){_yaw=yaw;_pitch=pitch;_zoom=zoom;}
    }
}
- (void)setYaw:(double)yaw pitch:(double)pitch zoom:(double)zoom {
    if(!self.spatial||!isfinite(yaw)||!isfinite(pitch)||!isfinite(zoom))return;
    _yaw=remainder(yaw,2.*M_PI);_pitch=fmax(-1.34,fmin(1.34,pitch));_zoom=fmax(.52,fmin(2.2,zoom));
    [self invalidateArt];
}
- (void)commitCamera {
    if(self.spatial)[_preferences setObject:@[@(_yaw),@(_pitch),@(_zoom)] forKey:self.cameraKey];
}
- (void)resetCamera {[self setYaw:0 pitch:0 zoom:1];[self commitCamera];}
- (void)toggleDim {
    _dimmed=!_dimmed;[_preferences setBool:_dimmed forKey:@"spatialDim"];[self invalidateArt];
}
- (BOOL)capture:(Inputs *)out {
    if(!out||_style<0||_style>=AVCount)return NO;
    if(self.luminous){
        if(!still(out,(int)_style,self.phase))return NO;
        if(self.spatial&&!_frozen)out->chime=loom_chime(avLocalHour());
        out->yaw=_yaw;out->pitch=_pitch;out->zoom=_zoom;out->dim=_dimmed?1:0;
        return YES;
    }
    *out=(Inputs){.style=(float)_style,.zoom=1,.density=1};
    return desktop_field(self.phase,(int32_t)_wires,&_cursor,_cache,out->q)>=0;
}
- (void)draw {
    if(!self.visible) {[self stopTimer]; return;}
    if(_frozen) {
        BOOL need=NO;
        for(AVSurface *s in _surfaces) if(s.dirty && exposed(s)) need=YES;
        if(!need) return;
    }
    // One field for all visible displays. No sampling for a covered desktop.
    Inputs u;
    if(![self capture:&u]){ _problem=@"量子场采样失败";_fatal=YES;[self closeSurfaces];return; }
    _samples++;
    if(self.spatial && self.effectiveFPS<=15)u.density=.61;
    BOOL failed=NO;
    for(AVSurface *s in _surfaces) {
        if(!exposed(s) || (_frozen && !s.dirty)) continue;
        if(s.canvas.stats.errors>=3 || s.miss>=8){failed=YES;break;}
        if([s.canvas draw:s.layer inputs:u]) {s.dirty=NO; s.miss=0;}
        else {
            // A full in-flight queue is backpressure, not a bad display.
            // A frozen window still needs a retry if its final frame was skipped.
            if(s.canvas.stats.submitted<=s.canvas.stats.completed+s.canvas.stats.errors)s.miss+=1;
            if(_frozen && !_retryScheduled){
                _retryScheduled=YES;
                dispatch_after(dispatch_time(DISPATCH_TIME_NOW,100*NSEC_PER_MSEC),dispatch_get_main_queue(),^{
                    self->_retryScheduled=NO;
                    if(self->_started && self->_frozen && self.visible)[self draw];
                });
            }
        }
    }
    if(failed) {_problem=@"渲染中断，请重建桌面";_fatal=YES;[self closeSurfaces];}
}
- (void)reconcile {
    if(_changing) return;
    if(!self.visible) {[self stopTimer]; return;}
    if(_frozen){[self stopTimer]; [self draw];return;}
    if(!_timer) {
        __weak AVDesktop *owner=self;
        _timer=[NSTimer timerWithTimeInterval:1./self.effectiveFPS repeats:YES block:^(NSTimer *t){
            (void)t; @autoreleasepool {[owner draw];}
        }];
        _timer.tolerance=.06/self.effectiveFPS;
        [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
        [self draw];
    }
}
- (void)select:(NSInteger)i {
    if(i<0 || i>=AVCount) return;
    if(i!=_style){
        _style=i;_anchor=phaseNow();
        _origin=self.luminous?AVPhase[i]:fmod(NSDate.date.timeIntervalSince1970,2048.);
        _held=_origin;_cursor=-1;[self loadCamera];
    }
    [_preferences setObject:AVKey[i] forKey:@"art"];
    if(_hidden) [self toggleHidden];else [self invalidateArt];
}
- (void)changeWires:(NSInteger)n {
    if(n<4 || n>14 || n==_wires) return;
    _wires=n; [_preferences setInteger:n forKey:@"qubits"]; _cursor=-1; [self invalidateArt];
}
- (void)changeFPS:(NSInteger)n {
    if(!validFPS(n) || n==_fps) return;
    _fps=n; [_preferences setInteger:n forKey:@"frameRate"]; [self stopTimer]; [self reconcile];
}
- (void)toggleFreeze {
    _automaticFreeze=NO;
    if(!_frozen)_held=self.phase;else {_origin=_held;_anchor=phaseNow();}
    _frozen=!_frozen; [self invalidateArt];
}
- (void)toggleHidden {
    _hidden=!_hidden; _changing=YES;
    for(AVSurface *s in _surfaces) {
        if(_hidden) [s.window orderOut:nil]; else [s.window orderBack:nil];
    }
    _changing=NO; [self invalidateArt];
}
- (void)toggleAllDisplays {
    _allDisplays=!_allDisplays; [_preferences setBool:!_allDisplays forKey:@"primaryOnly"]; [self rebuild];
}
- (NSString *)summary {
    if(_problem)return _problem;
    if(_hidden)return @"已隐藏 · 桌面已让出";
    if(_frozen)return _automaticFreeze?@"已定格 · 减少动态效果":@"已定格 · 不再刷新";
    if(!self.visible)return @"桌面不可见 · 休眠中";
    return [NSString stringWithFormat:@"%ld 比特 · %lu fps · %lu/%lu 屏可见",(long)(self.luminous?8:_wires),(unsigned long)self.effectiveFPS,(unsigned long)self.visible,(unsigned long)self.screens];
}
- (RenderStats)stats {
    RenderStats t={0};
    for(AVSurface *s in _surfaces) {
        RenderStats st=s.canvas.stats;
        t.submitted+=st.submitted;t.completed+=st.completed;t.errors+=st.errors;t.skipped+=st.skipped;
    }
    return t;
}
- (BOOL)passive {
    int32_t level=0;
    if(desktop_level(&level)!=0 || !_surfaces.count) return NO;
    for(AVSurface *s in _surfaces) {
        AVWindow *w=s.window;
        if(!w.ignoresMouseEvents || w.canBecomeMainWindow || w.canBecomeKeyWindow || w.isMainWindow || w.isKeyWindow || w.level!=level || !(w.collectionBehavior&NSWindowCollectionBehaviorCanJoinAllSpaces)) return NO;
    }
    return YES;
}
@end
