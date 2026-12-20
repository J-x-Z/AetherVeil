// SPDX-License-Identifier: MIT
#pragma once
#import <ServiceManagement/ServiceManagement.h>
// No registration at launch. Only a direct action in the menu can toggle it.
@protocol AVLoginProvider <NSObject>
@property(readonly) SMAppServiceStatus status;
- (BOOL)registerAndReturnError:(NSError **)error;
- (BOOL)unregisterAndReturnError:(NSError **)error;
@end
static inline NSControlStateValue loginState(SMAppServiceStatus s){
    switch(s){
        case SMAppServiceStatusRequiresApproval:return NSControlStateValueMixed;
        case SMAppServiceStatusEnabled:return NSControlStateValueOn;
        default:return NSControlStateValueOff;
    }
}
static inline BOOL toggleLoginItem(id<AVLoginProvider> service,NSError **error,BOOL *pending){
    *pending=NO;
    if(loginState(service.status)!=NSControlStateValueOff) return [service unregisterAndReturnError:error];
    BOOL ok=[service registerAndReturnError:error];
    *pending=ok && service.status==SMAppServiceStatusRequiresApproval;
    return ok;
}
