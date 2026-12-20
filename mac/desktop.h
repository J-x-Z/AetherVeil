// SPDX-License-Identifier: MIT
#pragma once
#import <AppKit/AppKit.h>
#import "render.h"
extern NSNotificationName const AVDesktopModeChanged;
@interface AVDesktop : NSObject
@property(nonatomic,readonly) AVStudio *studio;
@property(nonatomic,readonly) NSInteger style,wires,fps;
@property(nonatomic,readonly) BOOL frozen,hidden,allDisplays,dimmed,spatial,luminous;
@property(nonatomic,readonly) double yaw,pitch,zoom;
- (void)toggleDim;
- (void)setYaw:(double)yaw pitch:(double)pitch zoom:(double)zoom;
- (void)commitCamera;
- (void)resetCamera;
@property(nonatomic,readonly) NSUInteger effectiveFPS;
@property(nonatomic,readonly) NSString *problem;
@property(nonatomic,readonly) NSString *summary;
@property(nonatomic,readonly) double phase;
@property(nonatomic,readonly) NSUserDefaults *preferences;
- (instancetype)initWithPreferences:(NSUserDefaults *)prefs;
- (void)start;
- (void)stop;
- (void)rebuild;
- (void)select:(NSInteger)style;
- (void)changeWires:(NSInteger)wires;
- (void)changeFPS:(NSInteger)fps;
- (void)toggleFreeze;
- (void)toggleHidden;
- (void)toggleAllDisplays;
- (BOOL)capture:(Inputs *)out;
// Diagnostics read our own counters only; no global window list or inputs.
@property(nonatomic,readonly) NSUInteger screens,visible;
@property(nonatomic,readonly) BOOL running;
@property(nonatomic,readonly) unsigned samples;
@property(nonatomic,readonly) RenderStats stats;
- (BOOL)passive;
@end
