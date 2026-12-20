#import <AppKit/AppKit.h>
#import "render.h"
static NSColor *rgb(unsigned x){return [NSColor colorWithSRGBRed:((x>>16)&255)/255. green:((x>>8)&255)/255. blue:(x&255)/255. alpha:1];}
static void label(NSString *s,CGFloat x,CGFloat y,NSFont *font,NSColor *color,CGFloat k){
    [s drawAtPoint:NSMakePoint(x,y) withAttributes:@{NSFontAttributeName:font,NSForegroundColorAttributeName:color,NSKernAttributeName:@(k)}];
}
int main(int argc,const char **argv){@autoreleasepool{
    if(argc!=2)return 64;
    int W=1920,H=1230;
    NSBitmapImageRep *rep=[[NSBitmapImageRep alloc] initWithBitmapDataPlanes:nil pixelsWide:W pixelsHigh:H bitsPerSample:8 samplesPerPixel:4 hasAlpha:YES isPlanar:NO colorSpaceName:NSCalibratedRGBColorSpace bytesPerRow:0 bitsPerPixel:0];
    NSGraphicsContext *ctx=[NSGraphicsContext graphicsContextWithBitmapImageRep:rep];
    [NSGraphicsContext saveGraphicsState];[NSGraphicsContext setCurrentContext:ctx];ctx.imageInterpolation=NSImageInterpolationHigh;
    [rgb(0x0a0b11)setFill];NSRectFill(NSMakeRect(0,0,W,H));
    NSColor *white=rgb(0xECEBF0),*gray=rgb(0x9C9BB0);
    label(@"星织",48,H-89,[NSFont systemFontOfSize:43 weight:NSFontWeightMedium],white,5);
    label(@"AETHER VEIL   /   3D",179,H-76,[NSFont systemFontOfSize:22 weight:NSFontWeightLight],white,3.2);
    label(@"AetherLang    ·    8-qubit QFT    /    Metal",1482,H-75,[NSFont systemFontOfSize:19 weight:NSFontWeightRegular],gray,.54);
    [rgb(0x25262E)setFill];NSRectFill(NSMakeRect(48,H-113,W-96,1));
    NSError *err=nil;
    AVStudio *s=[[AVStudio alloc] initWithError:&err];if(!s){NSLog(@"%@",err);return 2;}
    AVCanvas *canvas=[[AVCanvas alloc] initWithStudio:s width:1056 height:672];
    for(int i=0;i<12;i++){@autoreleasepool{
        Inputs u;if(!still(&u,i,AVPhase[i]))return 3;
        u.density=1.35;
        NSData *png=[canvas png:u];if(!png)return 4;
        NSImage *img=[[NSImage alloc] initWithData:png];
        int x=48+i%4*460,y=H-144-i/4*357-280;
        [img drawInRect:NSMakeRect(x,y,440,280)];
        NSString *number=[NSString stringWithFormat:@"%02d",i+1];
        label(number,x,y-38,[NSFont monospacedDigitSystemFontOfSize:16 weight:NSFontWeightLight],gray,1.2);
        label(AVName[i],x+41,y-41,[NSFont systemFontOfSize:21 weight:NSFontWeightMedium],white,1.);
        label(AVEnglish[i],x+103,y-39,[NSFont systemFontOfSize:18 weight:NSFontWeightRegular],gray,.35);
    }}
    [NSGraphicsContext restoreGraphicsState];
    return [[rep representationUsingType:NSBitmapImageFileTypePNG properties:@{}] writeToFile:@(argv[1]) atomically:YES]?0:7;
}}
