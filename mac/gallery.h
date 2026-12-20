// SPDX-License-Identifier: MIT
#pragma once
#import "desktop.h"
@interface AVGallery : NSObject
- (instancetype)initWithDesktop:(AVDesktop *)desktop;
- (void)show;
- (void)refresh;
- (void)close;
@property(nonatomic,readonly) NSWindow *window;
@property(nonatomic,weak) NSMenu *actions;
@end
