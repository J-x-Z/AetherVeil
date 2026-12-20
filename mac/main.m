// SPDX-License-Identifier: MIT
#import "menu.h"
#import <ServiceManagement/ServiceManagement.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>

// Launch Services reuses one process. Also avoid duplicate rendering when
// launched from a shell or a second copy of the bundle. No process scans.
static int acquire(void) {
    NSURL *base=[NSFileManager.defaultManager URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject;
    NSURL *dir=[base URLByAppendingPathComponent:@"local.aetherveil.wallpaper" isDirectory:YES];
    if(!dir || ![NSFileManager.defaultManager createDirectoryAtURL:dir withIntermediateDirectories:YES attributes:@{NSFilePosixPermissions:@0700} error:nil])return -1;
    NSURL *file=[dir URLByAppendingPathComponent:@"instance.lock"];
    int fd=open(file.fileSystemRepresentation,O_CLOEXEC|O_NOFOLLOW|O_RDWR|O_CREAT,0600);
    if(fd<0)return -1;
    struct stat st;
    if(fstat(fd,&st)!=0 || !S_ISREG(st.st_mode) || st.st_uid!=getuid()){close(fd);return -1;}
    if(flock(fd,LOCK_NB|LOCK_EX)!=0){int e=errno;close(fd);return e==EWOULDBLOCK?-2:-1;}
    return fd;
}
@interface AVApp : NSObject <NSApplicationDelegate> @end
@implementation AVApp {
    AVDesktop *_desk;
    AVMenu *_menu;
}
- (void)applicationDidFinishLaunching:(NSNotification *)note {
    _desk=[[AVDesktop alloc] initWithPreferences:NSUserDefaults.standardUserDefaults];
    [_desk start];
    _menu=[[AVMenu alloc] initWithDesktop:_desk];
    if(!_menu.item){[_desk stop];[NSApp terminate:nil];return;}
    else if(_desk.problem)_menu.item.button.toolTip=_desk.problem;
    if([NSProcessInfo.processInfo.arguments containsObject:@"--self-check"]) {
        // Local diagnostics only: own windows and counters. Never register or
        // unregister a login item and never ask for system permissions.
        dispatch_after(dispatch_time(DISPATCH_TIME_NOW,2*NSEC_PER_SEC),dispatch_get_main_queue(),^{
            AVDesktop *d=self->_desk; RenderStats stats=d.stats;
            BOOL success=self->_menu.item.button && d.passive && d.screens>0 && !d.problem && !stats.errors && (!d.visible || stats.completed>0);
            printf("%s bundle=%s login_status=%ld screens=%lu passive=%d visible=%lu submitted=%u completed=%u errors=%u samples=%u style=%s\n",success?"PASS":"FAIL",NSBundle.mainBundle.bundleIdentifier.UTF8String,(long)SMAppService.mainAppService.status,(unsigned long)d.screens,d.passive,(unsigned long)d.visible,stats.submitted,stats.completed,stats.errors,d.samples,AVKey[d.style].UTF8String);
            [d stop];[self->_menu remove];fflush(stdout);exit(success?0:2);
        });
        return;
    }
    // A manual Finder launch should also reveal the controls after a quit.
    // Respect login launches, session restore and the explicit background flag.
    NSArray<NSString *> *args=NSProcessInfo.processInfo.arguments;
    NSAppleEventDescriptor *event=NSAppleEventManager.sharedAppleEventManager.currentAppleEvent;
    BOOL login=[event paramDescriptorForKeyword:keyAELaunchedAsLogInItem]!=nil ||
        [event paramDescriptorForKeyword:keyAEPropData].enumCodeValue==keyAELaunchedAsLogInItem ||
        [event attributeDescriptorForKeyword:keyAEPropData].enumCodeValue==keyAELaunchedAsLogInItem;
    NSNumber *normal=note.userInfo[NSApplicationLaunchIsDefaultLaunchKey];
    BOOL foreground=normal ? normal.boolValue : SMAppService.mainAppService.status!=SMAppServiceStatusEnabled;
    if([args containsObject:@"--gallery"] || (foreground && !login && ![args containsObject:@"--quiet"])){
        dispatch_async(dispatch_get_main_queue(),^{ [self->_menu show]; });
    }
}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication *)app {(void)app;return NO;}
- (BOOL)applicationShouldHandleReopen:(NSApplication *)app hasVisibleWindows:(BOOL)flag {
    (void)app;(void)flag;
    dispatch_async(dispatch_get_main_queue(),^{[self->_menu show];});return NO;
}
- (void)applicationWillTerminate:(NSNotification *)note {
    (void)note; [_desk stop]; [_menu remove];
}
@end
int main(void) {
    @autoreleasepool {
        int lock=acquire();
        if(lock==-2) {fprintf(stderr,"Aether Veil is already running.\n");return 0;}
        if(lock<0) {fprintf(stderr,"Aether Veil cannot obtain its per-user instance lock.\n");return 1;}
        [NSApplication sharedApplication];
        __attribute__((objc_precise_lifetime)) AVApp *delegate=[AVApp new];
        NSApp.delegate=delegate;
        [NSApp run]; close(lock);
    }
    return 0;
}
