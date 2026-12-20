#import <AudioToolbox/AudioToolbox.h>
#import <Cocoa/Cocoa.h>
#import <AudioUnit/AudioUnit.h>
#import <AudioUnit/AUCocoaUIView.h>
#include <vector>
#include <cstdio>
#include <cmath>
#include <initializer_list>
static void pump(double seconds){
 NSDate *until=[NSDate dateWithTimeIntervalSinceNow:seconds];
 while([until timeIntervalSinceNow]>0) {
   @autoreleasepool {
    NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.02] inMode:NSDefaultRunLoopMode dequeue:YES];
    if(event)[NSApp sendEvent:event];
    [NSApp updateWindows];
   }
 }
}
#include "CheckView.h"
int main(){@autoreleasepool{
 [NSApplication sharedApplication];[NSApp finishLaunching];
 AudioComponentDescription desc={'aumu','TgCj','TwGe',0,0};
 auto component=AudioComponentFindNext(nullptr,&desc);
 if(!component)return 1;
 AudioUnit au=nullptr;
 if(AudioComponentInstanceNew(component,&au)||!au)return 2;
 if(AudioUnitInitialize(au))return 3;
 // Exercise real AU class-info state round-trip into an independent instance.
 CFPropertyListRef state=nullptr;UInt32 stateSize=sizeof(state);
 if(AudioUnitGetProperty(au,kAudioUnitProperty_ClassInfo,kAudioUnitScope_Global,0,&state,&stateSize)||!state)return 8;
 AudioUnit second=nullptr;
 if(AudioComponentInstanceNew(component,&second)||!second){CFRelease(state);return 9;}
 if(AudioUnitInitialize(second)){CFRelease(state);AudioComponentInstanceDispose(second);return 10;}
 OSStatus restored=AudioUnitSetProperty(second,kAudioUnitProperty_ClassInfo,kAudioUnitScope_Global,0,&state,sizeof(state));
 CFRelease(state);
 if(restored){AudioUnitUninitialize(second);AudioComponentInstanceDispose(second);return 11;}
 CFPropertyListRef secondState=nullptr;stateSize=sizeof(secondState);
 OSStatus recalled=AudioUnitGetProperty(second,kAudioUnitProperty_ClassInfo,kAudioUnitScope_Global,0,&secondState,&stateSize);
 if(secondState)CFRelease(secondState);
 AudioUnitUninitialize(second);AudioComponentInstanceDispose(second);
 if(recalled||!secondState)return 12;
 printf("AU class-info round trip completed\n");
 UInt32 size=0;
 if(AudioUnitGetPropertyInfo(au,kAudioUnitProperty_CocoaUI,kAudioUnitScope_Global,0,&size,nullptr)||size<sizeof(AudioUnitCocoaViewInfo))return 4;
 std::vector<char> bytes(size);
 auto* info=(AudioUnitCocoaViewInfo*)bytes.data();
 if(AudioUnitGetProperty(au,kAudioUnitProperty_CocoaUI,kAudioUnitScope_Global,0,info,&size))return 5;
 NSBundle* bundle=[NSBundle bundleWithURL:(__bridge NSURL*)info->mCocoaAUViewBundleLocation];
 Class cls=[bundle classNamed:(__bridge NSString*)info->mCocoaAUViewClass[0]];
 if(!cls)cls=NSClassFromString((__bridge NSString*)info->mCocoaAUViewClass[0]);
 id<AUCocoaUIBase> provider=[[cls alloc] init];
 int failure=0;
 for(int i=0;i<2&&!failure;i++){@autoreleasepool{
   NSView *view=[provider uiViewForAudioUnit:au withSize:NSMakeSize(1220,872)];
   if(!view){failure=6;break;}
   NSWindow *win=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,1220,872) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
   [win setReleasedWhenClosed:NO];[win setContentView:view];[win makeKeyAndOrderFront:nil];pump(.5);
   if(!checkView(view,i))failure=13;
   if(!failure){
   // Exercise Cocoa host resize requests at 75%, 125% and 100%.
   // This is a programmatic smoke test, not a physical corner-drag acceptance test.
   [view setAutoresizingMask:NSViewWidthSizable|NSViewHeightSizable];
   for(NSSize target : {NSMakeSize(915,654),NSMakeSize(1525,1090),NSMakeSize(1220,872)}){
     [win setContentSize:target];[view setFrameSize:target];pump(.4);
     if(std::abs(view.frame.size.width-target.width)>2||std::abs(view.frame.size.height-target.height)>2){failure=7;break;}
   }
   if(!failure)printf("Editor resize smoke %d completed\n",i+1);
   }
   [win setContentView:nil];[win close];pump(.25);
   if(!failure)printf("Editor cycle %d completed\n",i+1);
 }}
 pump(.5);AudioUnitUninitialize(au);AudioComponentInstanceDispose(au);pump(.5);
 return failure;
}}

