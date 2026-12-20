// AppKit owns window presentation. Aether owns the phase clock, the launch
// policy and the pixels. The panel has no title bar, shadow or hit target.
#import <Cocoa/Cocoa.h>

extern const char *ag_brand(void);
extern void *ag_open(const char *option, double now);
extern void ag_close(void *opening);
extern double ag_caption(void *opening);
extern double ag_alpha(void *opening);
extern double ag_reveal(void *opening);
extern int ag_tick(void *opening, void *pixels, unsigned int edge, double now);
extern int ag_notice(void *opening, const char *title, double now);

static NSTimeInterval AGNow(void) { return NSProcessInfo.processInfo.systemUptime; }

@interface AGArtwork : NSView
@property(nonatomic) NSUInteger edge;
@property(nonatomic) double caption;
@property(nonatomic,strong) NSMutableData *pixels;
@end

@implementation AGArtwork
- (BOOL)isOpaque { return NO; }
- (void)text:(NSString *)s scale:(double)size baseline:(double)y {
    double side = self.bounds.size.height;
    NSFontWeight weight = size > 18 ? NSFontWeightSemibold : NSFontWeightMedium;
    NSFont *font = [NSFont systemFontOfSize:side*size/560 weight:weight];
    NSShadow *shadow = [[NSShadow alloc] init];
    shadow.shadowColor = [NSColor colorWithWhite:0 alpha:.92*self.caption];
    shadow.shadowBlurRadius = 3;
    shadow.shadowOffset = NSMakeSize(0, -1);
    NSDictionary *style = @{NSFontAttributeName:font,
        NSForegroundColorAttributeName:[NSColor colorWithWhite:1 alpha:self.caption],
        NSShadowAttributeName:shadow};
    NSSize bounds = [s sizeWithAttributes:style];
    [s drawAtPoint:NSMakePoint(round((side-bounds.width)*.5), round(side*(1-y)-bounds.height*.5))
          withAttributes:style];
}
- (void)drawRect:(NSRect)rect {
    CGContextRef context = NSGraphicsContext.currentContext.CGContext;
    CGContextClearRect(context,self.bounds);
    CGDataProviderRef provider = CGDataProviderCreateWithData(NULL,self.pixels.bytes,self.pixels.length,NULL);
    CGColorSpaceRef space = CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef image = CGImageCreate(self.edge,self.edge,8,32,4*self.edge,space,
        kCGImageAlphaPremultipliedFirst|kCGBitmapByteOrder32Little,provider,NULL,false,kCGRenderingIntentDefault);
    if (image) {
        CGContextDrawImage(context,self.bounds,image);
        CGImageRelease(image);
    }
    CGColorSpaceRelease(space);
    CGDataProviderRelease(provider);
    if (self.caption > 0) {
        [self text:[NSString stringWithUTF8String:ag_brand()] scale:24.5 baseline:.676];
        [self text:@"powered by Aetherlang" scale:11.5 baseline:.736];
    }
}
@end

static NSPanel *AGNewPanel(NSScreen *screen) {
    NSRect work = screen.visibleFrame;
    CGFloat side = MIN(560,floor(MIN(work.size.width, work.size.height)*.93));
    NSRect bounds = NSMakeRect(NSMidX(work)-side*.5,NSMidY(work)-side*.5,side,side);
    NSPanel *panel = [[NSPanel alloc] initWithContentRect:bounds
                      styleMask:NSWindowStyleMaskBorderless|NSWindowStyleMaskNonactivatingPanel
                      backing:NSBackingStoreBuffered defer:NO screen:nil];
    panel.opaque = NO;
    panel.backgroundColor = NSColor.clearColor;
    panel.hasShadow = NO;
    panel.ignoresMouseEvents = YES;
    panel.hidesOnDeactivate = NO;
    panel.excludedFromWindowsMenu = YES;
    panel.releasedWhenClosed = NO;
    panel.animationBehavior = NSWindowAnimationBehaviorNone;
    panel.level = NSFloatingWindowLevel;
    panel.collectionBehavior = NSWindowCollectionBehaviorTransient |
        NSWindowCollectionBehaviorMoveToActiveSpace | NSWindowCollectionBehaviorFullScreenAuxiliary;
    AGArtwork *art = [[AGArtwork alloc] initWithFrame:NSMakeRect(0,0,side,side)];
    art.edge = MIN(1120,MAX(256,round(side*screen.backingScaleFactor)));
    art.pixels = [NSMutableData dataWithLength:art.edge*art.edge*4];
    panel.contentView = art;
    return panel;
}
