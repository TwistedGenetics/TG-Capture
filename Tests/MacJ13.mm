// Runs the installed J13 AU on a disposable Mac. Usage: macJ13 fixture-folder mac13.js fake_live.py J12Live
//  1. Opens projects saved by J12d, plays them with MIDI and checks that they stop.
//  2. Runs mac13.js in the real editor. A CoreMIDI destination and the AU's own input stand in for a hardware synth.
//     fake_live.py runs the real Live script with a pretend Set. Its MIDI is read from the AU's own virtual port.
// This is not a test with real hardware or in Live.
#import <AudioToolbox/AudioToolbox.h>
#import <AudioUnit/AudioUnit.h>
#import <AudioUnit/AUCocoaUIView.h>
#import <Cocoa/Cocoa.h>
#import <CoreMIDI/CoreMIDI.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <vector>
static void pump(double seconds){
 NSDate *until=[NSDate dateWithTimeIntervalSinceNow:seconds];
 while([until timeIntervalSinceNow]>0) {
   @autoreleasepool {
    NSEvent *event=[NSApp nextEventMatchingMask:NSEventMaskAny untilDate:[NSDate dateWithTimeIntervalSinceNow:0.01] inMode:NSDefaultRunLoopMode dequeue:YES];
    if(event)[NSApp sendEvent:event];
    [NSApp updateWindows];
   }
 }
}
#include "CheckView.h"
static int failures=0;
static void say(bool ok,NSString *text){if(!ok)++failures;printf("%s %s\n",ok?"PASS":"FAIL",text.UTF8String);fflush(stdout);}

// The simulated synth: every note received over CoreMIDI sounds as a sine on the AU's input.
struct Synth {
 std::atomic<int> held[128];std::mutex lock;std::vector<int> notes;
 double phase[128]={},level[128]={};
 Synth(){for(auto& h:held)h=0;}
 void receive(const MIDIPacketList *list){
  const MIDIPacket *p=&list->packet[0];
  for(UInt32 i=0;i<list->numPackets;++i){
   for(int at=0;at+2<int(p->length);at+=3){
    const int kind=p->data[at]&0xf0,note=p->data[at+1]&127,velocity=p->data[at+2];
    if(kind==0x90&&velocity){held[note]=velocity;std::lock_guard<std::mutex> guard(lock);notes.push_back(note);}
    else if(kind==0x80||kind==0x90)held[note]=0;
   }
   p=MIDIPacketNext(p);
  }
 }
 int sounding(){int n=0;for(auto& h:held)n+=h>0;return n;}
};
static Synth synth;
static void midiIn(const MIDIPacketList *list,void *,void *){synth.receive(list);}
static OSStatus input(void *,AudioUnitRenderActionFlags *,const AudioTimeStamp *,UInt32,UInt32 frames,AudioBufferList *io){
 for(UInt32 b=0;b<io->mNumberBuffers;++b)if(io->mBuffers[b].mData)memset(io->mBuffers[b].mData,0,io->mBuffers[b].mDataByteSize);
 for(int n=0;n<128;++n){
  const double target=synth.held[n]/127.*.08;if(target<=0&&synth.level[n]<1e-6)continue;
  const double step=2*M_PI*440*std::pow(2.,(n-69)/12.)/44100;
  for(UInt32 i=0;i<frames;++i){
   synth.level[n]+=(target-synth.level[n])*.002;synth.phase[n]+=step;const float x=float(std::sin(synth.phase[n])*synth.level[n]);
   for(UInt32 b=0;b<io->mNumberBuffers;++b)if(auto *out=static_cast<float*>(io->mBuffers[b].mData))out[i]+=x;
  }
 }
 return noErr;
}
struct Host {
 AudioUnit au=nullptr;std::atomic<bool> running{false};std::atomic<float> peak{0};std::atomic<int> errors{0};std::thread audio;
 bool open(){
  AudioComponentDescription desc={'aumu','TgCj','TwGe',0,0};auto component=AudioComponentFindNext(nullptr,&desc);
  if(!component||AudioComponentInstanceNew(component,&au)||!au)return false;
  AURenderCallbackStruct callback={input,nullptr};
  if(const OSStatus e=AudioUnitSetProperty(au,kAudioUnitProperty_SetRenderCallback,kAudioUnitScope_Input,0,&callback,sizeof(callback)))printf("NOTE the AU input was not connected: %d\n",int(e));
  return AudioUnitInitialize(au)==noErr;
 }
 // Renders in real time, like a host with a 512 sample buffer.
 void start(){
  running=true;audio=std::thread([this]{
   std::vector<float> left(512),right(512);AudioTimeStamp time={};time.mFlags=kAudioTimeStampSampleTimeValid;
   std::vector<char> memory(sizeof(AudioBufferList)+sizeof(AudioBuffer));auto *list=reinterpret_cast<AudioBufferList*>(memory.data());
   auto next=std::chrono::steady_clock::now();
   while(running){
    list->mNumberBuffers=2;list->mBuffers[0]={1,512*sizeof(float),left.data()};list->mBuffers[1]={1,512*sizeof(float),right.data()};
    AudioUnitRenderActionFlags flags=0;
    if(AudioUnitRender(au,&flags,&time,0,512,list))++errors;
    else for(int b=0;b<2;++b)if(const auto *x=static_cast<const float*>(list->mBuffers[b].mData)){float top=peak;for(int i=0;i<512;++i)top=std::max(top,std::abs(x[i]));peak=top;}
    time.mSampleTime+=512;next+=std::chrono::microseconds(11610);std::this_thread::sleep_until(next);
   }
  });
 }
 void stop(){running=false;if(audio.joinable())audio.join();}
 void midi(int status,int note,int velocity){MusicDeviceMIDIEvent(au,UInt32(status),UInt32(note),UInt32(velocity),0);}
 float takePeak(){return peak.exchange(0);}
 ~Host(){stop();if(au){AudioUnitUninitialize(au);AudioComponentInstanceDispose(au);}}
};
static NSDictionary *classInfo(AudioUnit au){
 CFPropertyListRef state=nullptr;UInt32 size=sizeof(state);
 if(AudioUnitGetProperty(au,kAudioUnitProperty_ClassInfo,kAudioUnitScope_Global,0,&state,&size)||!state)return nil;
 return CFBridgingRelease(state);
}
// The settings inside the plug-in's own state: 'TGSP', version, length of the JSON, size of the audio, then the JSON (see
// Source/ProjectState.h). Projects from before that format are JSON text ended by a zero byte.
static NSDictionary *settings(NSData *data){
 const auto *bytes=static_cast<const unsigned char*>(data.bytes);NSRange json=NSMakeRange(0,0);
 if(data.length>=20&&!memcmp(bytes,"TGSP",4))json=NSMakeRange(16,NSUInteger(bytes[8])|NSUInteger(bytes[9])<<8|NSUInteger(bytes[10])<<16|NSUInteger(bytes[11])<<24);
 else if(data.length){const void *end=memchr(bytes,0,data.length);json.length=end?NSUInteger(static_cast<const unsigned char*>(end)-bytes):data.length;}
 if(!json.length||json.location+json.length>data.length)return nil;
 return [NSJSONSerialization JSONObjectWithData:[data subdataWithRange:json] options:0 error:nil];
}
static void recall(NSString *folder){
 for(NSString *name in @[@"take",@"slices",@"mapped"]){@autoreleasepool{
  NSData *saved=[NSData dataWithContentsOfFile:[folder stringByAppendingPathComponent:[name stringByAppendingString:@".state"]]];
  Host host;if(!saved||!host.open()){say(false,[@"J12d project could not be tested: " stringByAppendingString:name]);continue;}
  NSMutableDictionary *info=[classInfo(host.au) mutableCopy];info[@"jucePluginState"]=saved;
  CFPropertyListRef list=(__bridge CFPropertyListRef)info;
  const OSStatus error=AudioUnitSetProperty(host.au,kAudioUnitProperty_ClassInfo,kAudioUnitScope_Global,0,&list,sizeof(list));pump(.5);
  NSDictionary *before=settings(saved),*after=settings(classInfo(host.au)[@"jucePluginState"]);
  const auto count=[](NSDictionary *d,NSString *key){return int([d[key] count]);};
  say(!error&&before&&after&&count(before,@"zones")==count(after,@"zones")&&count(before,@"slices")==count(after,@"slices")&&[before[@"duration"] isEqual:after[@"duration"]],
   [NSString stringWithFormat:@"J12d project recalled: %@, %d zones, %d slices",name,count(after,@"zones"),count(after,@"slices")]);
  host.start();pump(.3);int heard=0;bool stopped=true;
  for(int note=36;note<=72;note+=1){
   host.takePeak();host.midi(0x90,note,100);pump(.05);if(host.takePeak()>.01f)++heard;host.midi(0x80,note,0);pump(.02);
  }
  pump(1.5);host.takePeak();pump(.2);stopped=host.takePeak()<.0002f;
  say(heard>0&&stopped&&!host.errors,[NSString stringWithFormat:@"J12d project plays: %@, %d of 37 keys sound, silent after note-off",name,heard]);
 }}
}
static NSString *ask(WKWebView *web,NSString *code){
 __block bool done=false;__block NSString *answer=nil;
 [web evaluateJavaScript:code completionHandler:^(id value,NSError *error){
   if([value isKindOfClass:NSString.class])answer=value;else if(error)NSLog(@"Script error %@",error);done=true;}];
 for(int i=0;i<500&&!done;++i)pump(.01);
 return answer;
}
// Real mouse events for native menus. A menu that opens is counted and closed again.
static int menus=0;static std::atomic<double> busySince{0};
static void watchMenus(){
 [[NSNotificationCenter defaultCenter] addObserverForName:NSMenuDidBeginTrackingNotification object:nil queue:nil usingBlock:^(NSNotification *n){
  ++menus;NSMenu *menu=n.object;[menu performSelector:@selector(cancelTracking) withObject:nil afterDelay:.3 inModes:@[NSEventTrackingRunLoopMode,NSDefaultRunLoopMode]];}];
 std::thread([]{for(;;){std::this_thread::sleep_for(std::chrono::seconds(1));const double t=busySince;if(t>0&&CFAbsoluteTimeGetCurrent()-t>25){printf("FAIL a native menu did not close, so the remaining checks did not run\n");fflush(stdout);_exit(1);}}}).detach();
}
static void mouse(NSWindow *win,WKWebView *web,double x,double y){ // x and y from 0 to 1
 const NSRect box=web.bounds;const NSPoint inside=NSMakePoint(box.size.width*x,web.isFlipped?box.size.height*y:box.size.height*(1-y));const NSPoint at=[web convertPoint:inside toView:nil];
 busySince=CFAbsoluteTimeGetCurrent();
 for(NSEventType kind:{NSEventTypeMouseMoved,NSEventTypeLeftMouseDown,NSEventTypeLeftMouseUp}){
  [win sendEvent:[NSEvent mouseEventWithType:kind location:at modifierFlags:0 timestamp:NSProcessInfo.processInfo.systemUptime windowNumber:win.windowNumber context:nil eventNumber:0 clickCount:kind==NSEventTypeMouseMoved?0:1 pressure:kind==NSEventTypeLeftMouseDown?1:0]];pump(.03);
 }
 pump(.8);busySince=0;
}
// The virtual port that the AU opens for a Live instrument.
static MIDIPortRef liveInput=0;static MIDIEndpointRef heard=0;
static void listen(){
 for(ItemCount i=0;i<MIDIGetNumberOfSources();++i){
  const MIDIEndpointRef source=MIDIGetSource(i);CFStringRef name=nullptr;if(MIDIObjectGetStringProperty(source,kMIDIPropertyName,&name)||!name)continue;
  if([(__bridge NSString*)name isEqualToString:@"TG Capture J12"]&&source!=heard&&!MIDIPortConnectSource(liveInput,source,nullptr))heard=source;CFRelease(name);
 }
}
static NSString *livePython=nil,*liveScript=nil,*liveFolder=nil;static NSTask *liveTask=nil;
static NSDictionary *liveState(){NSData *data=[NSData dataWithContentsOfFile:[liveFolder stringByAppendingPathComponent:@"live.json"]];return data?[NSJSONSerialization JSONObjectWithData:data options:0 error:nil]:nil;}
static void editor(NSString *script){
 Host host;if(!host.open()){say(false,@"the AU did not open");return;}
 UInt32 size=0;if(AudioUnitGetPropertyInfo(host.au,kAudioUnitProperty_CocoaUI,kAudioUnitScope_Global,0,&size,nullptr)||size<sizeof(AudioUnitCocoaViewInfo)){say(false,@"no editor");return;}
 std::vector<char> bytes(size);auto *info=reinterpret_cast<AudioUnitCocoaViewInfo*>(bytes.data());
 if(AudioUnitGetProperty(host.au,kAudioUnitProperty_CocoaUI,kAudioUnitScope_Global,0,info,&size)){say(false,@"no editor");return;}
 NSBundle *bundle=[NSBundle bundleWithURL:(__bridge NSURL*)info->mCocoaAUViewBundleLocation];
 Class cls=[bundle classNamed:(__bridge NSString*)info->mCocoaAUViewClass[0]];if(!cls)cls=NSClassFromString((__bridge NSString*)info->mCocoaAUViewClass[0]);
 id<AUCocoaUIBase> provider=[[cls alloc] init];NSView *view=[provider uiViewForAudioUnit:host.au withSize:NSMakeSize(1220,872)];
 if(!view){say(false,@"no editor view");return;}
 NSWindow *win=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,1220,872) styleMask:NSWindowStyleMaskTitled backing:NSBackingStoreBuffered defer:NO];
 [win setReleasedWhenClosed:NO];[win setContentView:view];[view setAutoresizingMask:NSViewWidthSizable|NSViewHeightSizable];[win makeKeyAndOrderFront:nil];
 host.start();pump(.5);WKWebView *web=findBrowser(view);for(int i=0;i<50&&!web;++i){pump(.1);web=findBrowser(view);}
 if(!web||!waitForSnapshot(web)){say(false,@"the editor did not start");return;}
 [web evaluateJavaScript:[script stringByAppendingString:@"\n;0"] completionHandler:nil];
 NSString *last=@"";bool finished=false;NSDate *deadline=[NSDate dateWithTimeIntervalSinceNow:480];
 while(!finished&&[deadline timeIntervalSinceNow]>0){@autoreleasepool{
  NSString *text=ask(web,@"JSON.stringify(window.hostAsk||null)");if(!text||[text isEqualToString:last]||[text isEqualToString:@"null"]){pump(.03);continue;}
  last=text;NSDictionary *request=[NSJSONSerialization JSONObjectWithData:[text dataUsingEncoding:NSUTF8StringEncoding] options:0 error:nil];
  NSString *cmd=request[@"cmd"];NSMutableDictionary *answer=[NSMutableDictionary dictionary];
  if([cmd isEqualToString:@"log"]){printf("%s\n",[request[@"text"] UTF8String]);fflush(stdout);if([request[@"text"] hasPrefix:@"FAIL"])++failures;}
  else if([cmd isEqualToString:@"shot"])photograph(web,[request[@"name"] stringByAppendingString:@".png"]);
  else if([cmd isEqualToString:@"scale"]){ // the page has asked the plug-in for a new size, and the window follows its view as in a host
   pump(.4);const NSSize to=view.frame.size;[win setContentSize:to];pump(.4);answer[@"width"]=@(to.width);
  }
  else if([cmd isEqualToString:@"mouse"]){const int before=menus;mouse(win,web,[request[@"x"] doubleValue],[request[@"y"] doubleValue]);answer[@"menus"]=@(menus-before);}
  else if([cmd isEqualToString:@"liveStart"]){
   liveTask=[NSTask new];liveTask.executableURL=[NSURL fileURLWithPath:@"/usr/bin/env"];liveTask.arguments=@[@"python3",@"-B",livePython,liveScript,liveFolder];NSError *error=nil;answer[@"started"]=@([liveTask launchAndReturnError:&error]);if(error)printf("NOTE the pretend Live did not start: %s\n",error.localizedDescription.UTF8String);
  }
  else if([cmd isEqualToString:@"live"])[[NSJSONSerialization dataWithJSONObject:request[@"do"] options:0 error:nil] writeToFile:[liveFolder stringByAppendingPathComponent:@"live.cmd"] atomically:YES];
  else if([cmd isEqualToString:@"play"])host.midi([request[@"on"] boolValue]?0x90:0x80,[request[@"note"] intValue],[request[@"on"] boolValue]?100:0);
  else if([cmd isEqualToString:@"peak"])answer[@"peak"]=@(host.takePeak());
  else if([cmd isEqualToString:@"info"]){
   listen();if(NSDictionary *live=liveState())answer[@"live"]=live;
   pump(.05);NSMutableArray *notes=[NSMutableArray array];std::lock_guard<std::mutex> guard(synth.lock);for(int n:synth.notes)[notes addObject:@(n)];
   answer[@"notes"]=notes;answer[@"sounding"]=@(synth.sounding());if([request[@"clear"] boolValue])synth.notes.clear();
  }
  else if([cmd isEqualToString:@"exit"]){printf("%s\n",[request[@"text"] UTF8String]);finished=true;}
  NSString *json=[[NSString alloc] initWithData:[NSJSONSerialization dataWithJSONObject:answer options:0 error:nil] encoding:NSUTF8StringEncoding];
  if(!finished)ask(web,[NSString stringWithFormat:@"hostAnswer(%@,%@);'ok'",request[@"id"],json]);
 }}
 say(finished,@"page checks ran to the end");say(!host.errors,[NSString stringWithFormat:@"audio rendered without errors (%d)",int(host.errors)]);
 host.stop();[win setContentView:nil];[win close];pump(.5);
}
int main(int argc,const char **argv){@autoreleasepool{
 if(argc<5)return 2;
 livePython=[NSString stringWithUTF8String:argv[3]];liveScript=[NSString stringWithUTF8String:argv[4]];liveFolder=NSTemporaryDirectory();watchMenus();
 (void)checkView;
 [NSApplication sharedApplication];[NSApp finishLaunching];
 recall([NSString stringWithUTF8String:argv[1]]);
 MIDIClientRef client=0;MIDIEndpointRef endpoint=0;
 const OSStatus midi=MIDIClientCreate(CFSTR("TG Capture J13 test"),nullptr,nullptr,&client);
 if(midi||MIDIDestinationCreate(client,CFSTR("J13 Test Synth"),midiIn,nullptr,&endpoint))say(false,@"CoreMIDI test synth could not be created");
 if(MIDIInputPortCreate(client,CFSTR("Live side"),midiIn,nullptr,&liveInput))say(false,@"CoreMIDI input could not be created");
 pump(.5);
 NSString *script=[NSString stringWithContentsOfFile:[NSString stringWithUTF8String:argv[2]] encoding:NSUTF8StringEncoding error:nil];
 if(script)editor(script);else say(false,@"mac13.js is missing");
 if(liveTask.running)[liveTask terminate];
 if(endpoint)MIDIEndpointDispose(endpoint);if(client)MIDIClientDispose(client);
 printf("J13 Mac checks finished, %d failed\n",failures);return failures?1:0;
}}
