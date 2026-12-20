// SPDX-License-Identifier: MIT
#pragma once
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#import <Foundation/Foundation.h>
#include "catalog.h"
#include <math.h>
#include "../shared/chime.h"
extern int32_t desktop_field(double,int32_t,int32_t *,float *,float *);
extern int32_t desktop_level(int32_t *);
extern int32_t loom_seal(double,float *);
extern int32_t loom_field(double,float *);
enum {AVFloats=80};
typedef struct {
    float q[80];
    float width,height,style,dim;
    float yaw,pitch,zoom,exposure;
    float gain,density,fit,chime;
} Inputs;
typedef struct {unsigned submitted,completed,errors,skipped;} RenderStats;
static inline BOOL still(Inputs *u,int k,double t) {
    if(!u||k<0||k>=AVCount||!isfinite(t))return NO;
    *u=(Inputs){.style=k,.zoom=1,.exposure=AVLight[k],.fit=AVFit[k],.density=1};
    if(k>=AVLumenCount){
        int32_t cursor=-1;float cache[32]={0};
        return desktop_field(t,14,&cursor,cache,u->q)==2;
    }
    return (k<AVSpatialCount?loom_field(t,u->q):loom_seal(t,u->q))==0;
}
@interface AVStudio : NSObject
@property(nonatomic,readonly) id<MTLDevice> device;
- (instancetype)initWithError:(NSError **)error;
@end
@interface AVCanvas : NSObject
@property(readonly) RenderStats stats;
@property(readonly) double lastGPUms;
- (instancetype)initWithStudio:(AVStudio *)s width:(NSUInteger)w height:(NSUInteger)h;
- (BOOL)draw:(CAMetalLayer *)layer inputs:(Inputs)u;
- (NSData *)readback:(Inputs)u;
- (NSData *)png:(Inputs)u;
@end
