// SPDX-License-Identifier: MIT
#pragma once
#import "desktop.h"
@interface AVMenu : NSObject <NSMenuDelegate>
@property(nonatomic,readonly) NSStatusItem *item;
- (instancetype)initWithDesktop:(AVDesktop *)desktop;
- (void)show;
- (void)remove;
@end
