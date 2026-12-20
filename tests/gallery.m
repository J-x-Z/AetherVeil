// SPDX-License-Identifier: MIT
// Local AppKit smoke test for our own gallery, using an isolated preferences suite.
#import "gallery.h"
#import "menu.h"
#define CHECK(x) do{if(!(x)){fprintf(stderr,"FAIL at %d: %s\n",__LINE__,#x);exit(2);}}while(0)
static void pulse(double sec){
    NSDate *end=[NSDate dateWithTimeIntervalSinceNow:sec];
    while(end.timeIntervalSinceNow>0)@autoreleasepool{
        NSEvent *e=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:end inMode:NSDefaultRunLoopMode dequeue:YES];
        if(e)[NSApp sendEvent:e];[NSApp updateWindows];
    }
}
static void action(NSControl *control){
    CHECK(control && control.enabled && !control.hidden);
    CHECK([control sendAction:control.action to:control.target]);
}
// AppKit caches labels and controls. Read a private Metal target at the
// frozen phase to include the preview in the same diagnostic image.
static void snapshot(AVGallery *g,AVDesktop *d,NSString *path){
    NSWindow *w=g.window;
    NSView *stage=[g valueForKey:@"stage"];
    Inputs frozen;CHECK([d capture:&frozen]);if(d.spatial)frozen.density=.76;
    AVCanvas *target=[stage valueForKey:@"canvas"];
    NSImageView *surface=[[NSImageView alloc]initWithFrame:stage.frame];
    surface.image=[[NSImage alloc]initWithData:[target png:frozen]];CHECK(surface.image);
    surface.imageScaling=NSImageScaleAxesIndependently;
    [stage.superview addSubview:surface positioned:NSWindowAbove relativeTo:stage];
    NSView *v=w.contentView;
    NSBitmapImageRep *buf=[v bitmapImageRepForCachingDisplayInRect:v.bounds];
    [v cacheDisplayInRect:v.bounds toBitmapImageRep:buf];
    [surface removeFromSuperview];
    CHECK([[buf representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:path atomically:YES]);
}
int main(int argc, const char **argv) { @autoreleasepool {
    CHECK(argc==2);setbuf(stdout,NULL);
    [NSApplication sharedApplication];[NSApp setActivationPolicy:NSApplicationActivationPolicyAccessory];[NSApp finishLaunching];
    NSString *domain=[@"local.aetherveil.tests." stringByAppendingString:NSUUID.UUID.UUIDString];
    NSUserDefaults *prefs=[[NSUserDefaults alloc] initWithSuiteName:domain];
    [prefs setObject:@"ink" forKey:@"art"];[prefs setInteger:7 forKey:@"qubits"];
    AVDesktop *d=[[AVDesktop alloc] initWithPreferences:prefs];CHECK(d.style==AVLumenCount+1 && d.wires==7);
    [d start];CHECK(!d.problem && d.passive);
    if(!d.frozen)[d toggleFreeze];
    AVMenu *menu=[[AVMenu alloc] initWithDesktop:d];[menu show];
    AVGallery *g=[menu valueForKey:@"gallery"];
    NSArray<NSButton *> *tiles=[g valueForKey:@"tiles"];
    NSSegmentedControl *group=[g valueForKey:@"group"];
    NSView *stage=[g valueForKey:@"stage"];
    CHECK(tiles.count==AVCount && group.selectedSegment==1);
    CHECK([g valueForKey:@"onset"]!=nil);
    pulse(2.36);CHECK([g valueForKey:@"onset"]==nil);
    CHECK(g.window.visible && d.passive);
    [d toggleHidden]; [g refresh];
    for(int tab=0;tab<2;tab++){
        NSInteger prev=d.style;
        group.selectedSegment=tab;action(group);CHECK(prev==d.style);
        int visible=0;
        for(int i=0;i<AVCount;i++){@autoreleasepool{
            NSButton *v=tiles[i];
            CHECK(v.tag==i && v.hidden==((i<AVSpatialCount)!=(!tab)));
            if(v.hidden)continue;
            ++visible;CHECK([[v valueForKey:@"poster"] isValid]);
            CHECK(NSContainsRect(v.superview.bounds,v.frame));
            unsigned long before=[[stage valueForKey:@"frames"] unsignedLongValue];
            action(v);pulse(.045);
            // A frozen preview retries a drawable timeout after 80 ms. Allow
            // AppKit to finish a space transition or a pending Metal present.
            for(int wait=0;wait<24&&[[stage valueForKey:@"frames"]unsignedLongValue]==before;wait++)pulse(.05);
            if([[stage valueForKey:@"frames"]unsignedLongValue]==before)fprintf(stderr,"scene=%d visible=%ld size=%s\n",i,(long)g.window.occlusionState,NSStringFromRect(stage.bounds).UTF8String);
            CHECK([[prefs stringForKey:@"art"] isEqual:AVKey[i]] && d.style==i && !d.hidden && d.passive);
            Inputs f;CHECK([d capture:&f] && (int)f.style==i);
            CHECK([[stage valueForKey:@"frames"] unsignedLongValue]>before);
            CHECK([[v valueForKey:@"selected"] boolValue]);
            if(i==AVDefault || i==AVSpatialCount){
                snapshot(g,d,[@(argv[1]) stringByAppendingPathComponent:tab?@"classic.png":@"gallery.png"]);
            }
            printf("%s ",AVKey[i].UTF8String);
        }}
        CHECK(visible==(tab?AVCount-AVSpatialCount:AVSpatialCount));
    }
    puts("\nPASS all visible tiles, applied wallpaper, preview and preferences");
    NSMenuItem *rose=[menu valueForKey:@"art"][0];
    CHECK([NSApp sendAction:rose.action to:rose.target from:rose]);pulse(.07);
    CHECK(d.style==0 && group.selectedSegment==0);
    action([g valueForKey:@"previous"]);CHECK(d.style==AVDefault);
    action([g valueForKey:@"next"]);CHECK(d.style==0);
    NSRect full=stage.frame;
    action([g valueForKey:@"full"]);CHECK([stage frame].size.width>full.size.width);
    action([g valueForKey:@"full"]);CHECK(NSEqualRects(stage.frame,full));
    action([g valueForKey:@"fold"]);CHECK([stage frame].size.width>full.size.width);
    action([g valueForKey:@"gallery"]);CHECK(NSEqualRects(stage.frame,full));
    NSSegmentedControl *rates=[g valueForKey:@"rates"];
    rates.selectedSegment=2;action(rates);CHECK(d.fps==30);
    [g.window setContentSize:NSMakeSize(830,520)];pulse(.12);
    action([g valueForKey:@"previous"]);CHECK(d.style==AVDefault);
    snapshot(g,d,[@(argv[1]) stringByAppendingPathComponent:@"small.png"]);
    action([g valueForKey:@"next"]);
    [d setYaw:.62 pitch:-.24 zoom:1.324];[d commitCamera];action(tiles[1]);
    CHECK(d.yaw==0&&d.pitch==0&&d.zoom==1);action(tiles[0]);
    CHECK(fabs(d.yaw-.62)<1e-5 && fabs(d.pitch+.24)<1e-5 && fabs(d.zoom-1.324)<1e-5);
    action([g valueForKey:@"reset"]);CHECK(d.yaw==0&&d.pitch==0&&d.zoom==1);
    action([g valueForKey:@"dim"]);Inputs dim;CHECK([d capture:&dim]&&dim.dim==1);
    action([g valueForKey:@"dim"]);CHECK(!d.dimmed);
    action([g valueForKey:@"hide"]);CHECK(d.hidden&&!d.visible&&!d.running);action([g valueForKey:@"hide"]);
    double held=d.phase;pulse(.085);CHECK(d.phase==held);
    action([g valueForKey:@"freeze"]);pulse(.18);CHECK(!d.frozen&&d.phase>held && d.phase<held+1.);
    action([g valueForKey:@"freeze"]);CHECK(d.frozen&&!d.running&&![g valueForKey:@"timer"]);
    CHECK(!d.stats.errors&&d.passive);
    printf("PASS menu selection, independent camera, dimming, hide, pause, resume. preview=%lu desktop=%u errors=%u\n",[[stage valueForKey:@"frames"] unsignedLongValue],d.stats.completed,d.stats.errors);
    [g close];pulse(.08);CHECK(!g.window.isVisible&&![g valueForKey:@"timer"]&&![stage valueForKey:@"canvas"]);
    [menu show];pulse(.1);CHECK(g.window.isVisible && [stage valueForKey:@"canvas"]);
    [menu remove];[d stop];
    Inputs u;CHECK([d capture:&u]);u.density=sqrt(3840.*2160./2000000.);
    AVCanvas *c=[[AVCanvas alloc] initWithStudio:d.studio width:3840 height:2160];
    CHECK([[c png:u]writeToFile:[@(argv[1]) stringByAppendingPathComponent:@"export.png"] atomically:YES]);
    [prefs removePersistentDomainForName:domain];
    puts("PASS close/reopen and PNG export");return 0;
}}
