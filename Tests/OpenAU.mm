#import <AudioToolbox/AudioToolbox.h>
#import <Cocoa/Cocoa.h>
#import <AudioUnit/AudioUnit.h>
#import <AudioUnit/AUCocoaUIView.h>
#include <vector>
#include <cstdio>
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
int main(){@autoreleasepool{
 [NSApplication sharedApplication];[NSApp finishLaunching];
 AudioComponentDescription desc={'aumu','TgCj','TwGe',0,0};
 auto component=AudioComponentFindNext(nullptr,&desc);
 if(!component)return 1;
 AudioUnit au=nullptr;
 if(AudioComponentInstanceNew(component,&au)||!au)return 2;
 if(AudioUnitInitialize(au))return 3;
 UInt32 size=0;
 if(AudioUnitGetPropertyInfo(au,kAudioUnitProperty_CocoaUI,kAudioUnitScope_Global,0,&size,nullptr)||size<sizeof(AudioUnitCocoaViewInfo))return 4;
 std::vector<char> bytes(size);
 auto* info=(AudioUnitCocoaViewInfo*)bytes.data();
 if(AudioUnitGetProperty(au,kAudioUnitProperty_CocoaUI,kAudioUnitScope_Global,0,info,&size))return 5;
 NSBundle* bundle=[NSBundle bundleWithURL:(__bridge NSURL*)info->mCocoaAUViewBundleLocation];
 Class cls=[bundle classNamed:(__bridge NSString*)info->mCocoaAUViewClass[0]];
 if(!cls)cls=NSClassFromString((__bridge NSString*)info->mCocoaAUViewClass[0]);
 id<AUCocoaUIBase> provider=[[cls alloc] init];
 for(int i=0;i<2;i++){@autoreleasepool{
   NSView *view=[provider uiViewForAudioUnit:au withSize:NSMakeSize(1220,850)];
   if(!view)return 6;
   NSWindow *win=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,1220,850) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
   [win setReleasedWhenClosed:NO];[win setContentView:view];[win makeKeyAndOrderFront:nil];pump(4);
   [win setContentView:nil];[win close];pump(.25);
   printf("Editor cycle %d completed\n",i+1);
 }}
 pump(.5);AudioUnitUninitialize(au);AudioComponentInstanceDispose(au);pump(.5);
 return 0;
}}
