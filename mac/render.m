// SPDX-License-Identifier: MIT
#import "render.h"
#import <ImageIO/ImageIO.h>
#include <stdatomic.h>
#include <stddef.h>
#include "../classic/assets.h"
#include "../shared/engrave.h"
typedef struct {float lanes[16];float w,h;uint32_t style,pad;} ClassicInputs;
_Static_assert(sizeof(ClassicInputs)==80,"Classic ABI");
_Static_assert(sizeof(Inputs)==368 && offsetof(Inputs,width)==320,"MSL alignment");
static const MTLPixelFormat fmt=MTLPixelFormatBGRA8Unorm_sRGB, hdr=MTLPixelFormatRGBA16Float;
static id<MTLRenderPipelineState> make(id<MTLDevice> d,id<MTLLibrary> lib,NSString *vs,NSString *fs,BOOL blend,MTLPixelFormat f,NSError **err){
    MTLRenderPipelineDescriptor *p=[MTLRenderPipelineDescriptor new];
    p.vertexFunction=[lib newFunctionWithName:vs];p.fragmentFunction=[lib newFunctionWithName:fs];
    if(!p.vertexFunction||!p.fragmentFunction)return nil;
    p.label=fs;
    p.colorAttachments[0].pixelFormat=f;
    if(blend){
        p.inputPrimitiveTopology=[vs isEqualToString:@"nib"]?MTLPrimitiveTopologyClassTriangle:MTLPrimitiveTopologyClassPoint;
        p.colorAttachments[0].blendingEnabled=YES;
        p.colorAttachments[0].sourceRGBBlendFactor=MTLBlendFactorOne;
        p.colorAttachments[0].destinationRGBBlendFactor=MTLBlendFactorOne;
    }
    return [d newRenderPipelineStateWithDescriptor:p error:err];
}
static id<MTLTexture> tex(id<MTLDevice> d,NSUInteger w,NSUInteger h,BOOL shared){
    MTLTextureDescriptor *desc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:shared?fmt:hdr width:w height:h mipmapped:NO];
    desc.storageMode=shared?MTLStorageModeShared:MTLStorageModePrivate;
    desc.usage=MTLTextureUsageRenderTarget|MTLTextureUsageShaderRead;
    return [d newTextureWithDescriptor:desc];
}
@interface AVStudio ()
@property(strong,nonatomic) id<MTLCommandQueue> queue;
@property(strong,nonatomic) id<MTLRenderPipelineState> particles,engraving,reduce,finish,classic,grainFinish;
@property(strong,nonatomic) id<MTLTexture> plate;
@end
@implementation AVStudio
- (instancetype)initWithError:(NSError **)error {
    self=[super init];if(!self)return nil;
    _device=MTLCreateSystemDefaultDevice(); _queue=[_device newCommandQueue]; if(!_queue)return nil;
    NSString *path=[NSBundle.mainBundle pathForResource:@"Lumen" ofType:@"metal"];
    if(!path)path=[[NSProcessInfo.processInfo.arguments[0] stringByDeletingLastPathComponent] stringByAppendingPathComponent:@"Lumen.metal"];
    NSString *src=[NSString stringWithContentsOfFile:path encoding:NSUTF8StringEncoding error:error];
    if(!src)return nil;
    id<MTLLibrary> lib=[_device newLibraryWithSource:src options:nil error:error];if(!lib)return nil;
    _particles=make(_device,lib,@"particle",@"scintilla",YES,hdr,error);if(!_particles)return nil;
    _engraving=make(_device,lib,@"nib",@"etch",YES,hdr,error);if(!_engraving)return nil;
    _reduce=make(_device,lib,@"screen",@"reduceGlow",NO,hdr,error);if(!_reduce)return nil;
    _finish=make(_device,lib,@"screen",@"develop",NO,fmt,error);if(!_finish)return nil;
    id<MTLLibrary> old=[_device newLibraryWithSource:[NSString stringWithUTF8String:program] options:nil error:error];
    if(!old)return nil;
    _classic=make(_device,old,@"fullscreen",@"material",NO,hdr,error);
    _grainFinish=make(_device,old,@"fullscreen",@"finishArt",NO,fmt,error);
    if(!_classic||!_grainFinish)return nil;
    MTLTextureDescriptor *plateDesc=[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatR8Unorm width:128 height:128 mipmapped:NO];
    plateDesc.storageMode=MTLStorageModeShared;plateDesc.usage=MTLTextureUsageShaderRead;
    _plate=[_device newTextureWithDescriptor:plateDesc];if(!_plate)return nil;
    [_plate replaceRegion:MTLRegionMake2D(0,0,128,128) mipmapLevel:0 withBytes:grain bytesPerRow:128];
    return self;
}
@end
@implementation AVCanvas {
    AVStudio *_studio;
    id<MTLTexture> _pyr[6];
    NSUInteger _w,_h;
    AVStroke *_scratch;
    dispatch_semaphore_t _slots;
    unsigned _submitted,_skipped;
    atomic_uint _completed,_errors;
    double _lastGPUms;
}
- (instancetype)initWithStudio:(AVStudio *)s width:(NSUInteger)w height:(NSUInteger)h{
    self=[super init]; if(!self||!s||!w||!h||w>8192||h>8192||w*h>34600000)return nil;
    _w=w;_h=h;_studio=s;_slots=dispatch_semaphore_create(2);
    for(int i=0;i<6;i++){
        _pyr[i]=tex(s.device,w,h,NO);if(!_pyr[i])return nil;
        w=(w+1)/2;h=(h+1)/2;
    }
    return self;
}
- (void)dealloc {free(_scratch);}
- (id<MTLCommandBuffer>)encode:(id<MTLTexture>)out inputs:(Inputs)u {
    if(out.width!=_w||out.height!=_h||out.pixelFormat!=fmt||!(u.style>=0&&u.style<AVCount&&u.style==floorf(u.style))||!(u.zoom>=.3&&u.zoom<=3&&u.density>=.12&&u.density<=4))return nil;
    if(u.style>=AVLumenCount){
        ClassicInputs old={.w=(float)_w,.h=(float)_h,.style=(uint32_t)u.style-AVLumenCount};
        for(int j=0;j<16;j++){if(!isfinite(u.q[j]))return nil;old.lanes[j]=u.q[j];}
        id<MTLCommandBuffer> cmd=[_studio.queue commandBuffer];if(!cmd)return nil;
        for(int j=0;j<2;++j) {
            MTLRenderPassDescriptor *p=[MTLRenderPassDescriptor renderPassDescriptor];
            p.colorAttachments[0].texture=j?out:_pyr[1];
            p.colorAttachments[0].loadAction=MTLLoadActionDontCare;
            p.colorAttachments[0].storeAction=MTLStoreActionStore;
            id<MTLRenderCommandEncoder> e=[cmd renderCommandEncoderWithDescriptor:p];if(!e)return nil;
            [e setRenderPipelineState:j?_studio.grainFinish:_studio.classic];
            [e setFragmentBytes:&old length:sizeof(old) atIndex:0];
            if(j){[e setFragmentTexture:_pyr[1] atIndex:0];[e setFragmentTexture:_studio.plate atIndex:1];}
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
            [e endEncoding];
        }
        return cmd;
    }
    float mass=0;
    for(int k=0;k<80;k++){
        if(!isfinite(u.q[k])||fabsf(u.q[k])>1.000001f)return nil;
        if(k>=32&&k<64){if(u.q[k]<0)return nil;mass+=u.q[k];}
        if(k<16&&k%2==0&&!(fabsf(u.q[k]*u.q[k]+u.q[k+1]*u.q[k+1]-1.f)<1e-4f))return nil;
    }
    if(fabsf(mass-1.f)>1e-5f)return nil;
    u.width=(float)_w;u.height=(float)_h;u.gain=1.f/u.density;
    id<MTLCommandBuffer> buf=[_studio.queue commandBuffer];if(!buf)return nil;
    for(int pass=0;pass<=6;pass++){
        MTLRenderPassDescriptor *p=[MTLRenderPassDescriptor renderPassDescriptor];
        p.colorAttachments[0].texture=pass==6?out:_pyr[pass];
        p.colorAttachments[0].loadAction=pass==0?MTLLoadActionClear:MTLLoadActionDontCare;
        p.colorAttachments[0].storeAction=MTLStoreActionStore;
        id<MTLRenderCommandEncoder> e=[buf renderCommandEncoderWithDescriptor:p];if(!e)return nil;
        if(!pass){
            [e setRenderPipelineState:_studio.particles];
            [e setVertexBytes:&u length:sizeof(u) atIndex:0];
            [e drawPrimitives:MTLPrimitiveTypePoint vertexStart:0 vertexCount:(NSUInteger)llround(AVPoints[(int)u.style]*u.density)];
            if(u.style>=AVSpatialCount){
                if(!_scratch)_scratch=calloc(AVCAP,sizeof(AVStroke));
                if(!_scratch){[e endEncoding];return nil;}
                int lines=engrave(_scratch,(int)u.style,(float)_w,(float)_h,u.q);
                if(lines<=0||lines>=AVCAP){[e endEncoding];return nil;}
                id<MTLBuffer> data=[_studio.device newBufferWithBytes:_scratch length:lines*sizeof(AVStroke) options:MTLResourceStorageModeShared];
                if(!data){[e endEncoding];return nil;}
                [e setRenderPipelineState:_studio.engraving];
                [e setVertexBuffer:data offset:0 atIndex:1];
                [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:lines];
            }
        } else {
            [e setRenderPipelineState:pass==6?_studio.finish:_studio.reduce];
            if(pass==6) {
                [e setFragmentBytes:&u length:sizeof(u) atIndex:0];
                for(int i=0;i<6;i++)[e setFragmentTexture:_pyr[i] atIndex:i];
            } else [e setFragmentTexture:_pyr[pass-1] atIndex:0];
            [e drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
        }
        [e endEncoding];
    }
    return buf;
}
- (double)lastGPUms{return _lastGPUms;}
- (NSData *)readback:(Inputs)u {
    id<MTLTexture> out=tex(_studio.device,_w,_h,YES);
    id<MTLCommandBuffer> b=[self encode:out inputs:u]; if(!b)return nil;
    [b commit];[b waitUntilCompleted];if(b.status!=MTLCommandBufferStatusCompleted){NSLog(@"%@",b.error);return nil;}
    _lastGPUms=(b.GPUEndTime-b.GPUStartTime)*1000;
    NSMutableData *data=[NSMutableData dataWithLength:4*_w*_h];
    [out getBytes:data.mutableBytes bytesPerRow:4*_w fromRegion:MTLRegionMake2D(0,0,_w,_h) mipmapLevel:0];
    return data;
}
- (NSData *)png:(Inputs)u {
    NSData *data=[self readback:u]; if(!data) return nil;
    CGDataProviderRef provider=CGDataProviderCreateWithCFData((__bridge CFDataRef)data);
    CGColorSpaceRef cs=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
    CGImageRef image=CGImageCreate(_w,_h,8,32,_w*4,cs,kCGBitmapByteOrder32Little|kCGImageAlphaNoneSkipFirst,provider,NULL,false,kCGRenderingIntentDefault);
    CGDataProviderRelease(provider); CGColorSpaceRelease(cs);
    if(!image) return nil;
    NSMutableData *out=[NSMutableData data];
    CGImageDestinationRef dest=CGImageDestinationCreateWithData((__bridge CFMutableDataRef)out,CFSTR("public.png"),1,NULL);
    BOOL ok=NO;
    if(dest) {
        CGImageDestinationAddImage(dest,image,NULL);
        ok=CGImageDestinationFinalize(dest);
        CFRelease(dest);
    }
    CGImageRelease(image); return ok?out:nil;
}
- (BOOL)draw:(CAMetalLayer *)layer inputs:(Inputs)u {
    if(dispatch_semaphore_wait(_slots,DISPATCH_TIME_NOW)!=0) { ++_skipped; return NO; }
    id<CAMetalDrawable> d=[layer nextDrawable];
    id<MTLCommandBuffer> buf=d?[self encode:d.texture inputs:u]:nil;
    if(!buf) { dispatch_semaphore_signal(_slots); ++_skipped; return NO; }
    [buf addCompletedHandler:^(id<MTLCommandBuffer> done){
        if(done.status==MTLCommandBufferStatusCompleted) atomic_fetch_add(&self->_completed,1);
        else {atomic_fetch_add(&self->_errors,1); NSLog(@"Metal: %@",done.error);}
        dispatch_semaphore_signal(self->_slots);
    }];
    [buf presentDrawable:d]; [buf commit]; ++_submitted;
    return YES;
}
- (RenderStats)stats {return (RenderStats){_submitted,atomic_load(&_completed),atomic_load(&_errors),_skipped};}
@end
