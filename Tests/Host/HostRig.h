#pragma once
// Fakes for the outside world around the real plug-in: MIDI ports, clock, timers and one synth.
// JUCE is included first, then the few outside names are redirected before Plugin.cpp is compiled.
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <iostream>
#include <map>
#include <mutex>
#include <set>

struct Midi {double at;int channel,note,velocity;std::string port;}; // velocity 0 is note-off
struct World {
 double now=1000;
 std::vector<Midi> log;
 std::set<std::string> ports{"synth","IAC Driver (TG Capture)"};
 std::map<std::string,std::map<int,int>> held;     // port -> note -> velocity
 std::vector<juce::String> other;                  // anything except note on or off
 bool silent=false,loud=false,audioRunning=true;
 int open=0;
 // One delay, as if the thread were held up: at the n-th clock reading, or while the n-th message is sent.
 int reads=0,sends=0,delayRead=-1,delaySend=-1;double delay=0;
 void send(const std::string& port,const juce::MidiMessage& m){
  if(!m.isNoteOnOrOff()){other.push_back(m.getDescription());return;}
  const int v=m.isNoteOn()?m.getVelocity():0;
  if(sends++==delaySend)now+=delay;
  log.push_back({now,m.getChannel(),m.getNoteNumber(),v,port});
  if(port!="virtual"&&!ports.count(port))return;    // unplugged: the message goes nowhere
  if(v)held[port][m.getNoteNumber()]=v;else held[port].erase(m.getNoteNumber());
 }
 int sounding()const{int n=0;for(auto& p:held)n+=int(p.second.size());return n;}
};
inline World world;

struct TestMidiOutput {
 std::string id;
 explicit TestMidiOutput(std::string i):id(std::move(i)){++world.open;}
 ~TestMidiOutput(){--world.open;}
 static juce::Array<juce::MidiDeviceInfo> getAvailableDevices(){juce::Array<juce::MidiDeviceInfo> a;for(auto& p:world.ports)a.add({juce::String(p),juce::String(p)});return a;}
 static std::unique_ptr<TestMidiOutput> openDevice(const juce::String& i){return world.ports.count(i.toStdString())?std::make_unique<TestMidiOutput>(i.toStdString()):nullptr;}
 static std::unique_ptr<TestMidiOutput> createNewDevice(const juce::String&){return std::make_unique<TestMidiOutput>("virtual");}
 juce::String getIdentifier()const{return juce::String(id);}
 void sendMessageNow(const juce::MidiMessage& m){const std::lock_guard<std::mutex> lock(gate);world.send(id,m);}
 inline static std::mutex gate;
};
struct TestTime:juce::Time {
 static double getMillisecondCounterHiRes(){if(world.reads++==world.delayRead)world.now+=world.delay;return world.now;}
};
struct TestHiRes {
 inline static std::set<TestHiRes*> running;
 inline static bool stalled=false;                  // pretend the high-resolution thread is starved
 virtual ~TestHiRes(){running.erase(this);}
 virtual void hiResTimerCallback()=0;
 void startTimer(int){running.insert(this);}
 void stopTimer(){running.erase(this);}
 bool isTimerRunning()const{return running.count(const_cast<TestHiRes*>(this))>0;}
};
#define MidiOutput TestMidiOutput
#ifndef TG_REAL_CLOCK // ClockHost keeps JUCE's own clock and high-resolution thread
#define Time TestTime
#define HighResolutionTimer TestHiRes
#endif
#include <Plugin.cpp>
#undef MidiOutput
#undef Time
#undef HighResolutionTimer

// 48 kHz, 10 ms blocks, 20 ms editor-thread timer, 1 ms high-resolution timer.
struct Rig {
 juce::File dir;
 std::unique_ptr<Instrument> p;
 std::map<int,std::pair<double,double>> voices;     // note -> phase, level
 bool messageThread=true;
 int ms=0;
 Rig(){
  world=World{};TestHiRes::running.clear();TestHiRes::stalled=false;
  dir=juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("tg-host-"+juce::Uuid().toString());dir.createDirectory();
  p=std::make_unique<Instrument>(); // its own timer never fires, because no message loop runs
  p->folder=dir;p->set("folder",dir.getFullPathName());
  p->enableAllBuses();p->setRateAndBufferSizeDetails(48000,480);p->prepareToPlay(48000,480);
 }
 ~Rig(){p.reset();dir.deleteRecursively();}
 void audio(){
  juce::AudioBuffer<float> b(2,480);b.clear();juce::MidiBuffer m;
  if(!world.silent){
   for(auto& port:world.held)for(auto& n:port.second)if(!voices.count(n.first))voices[n.first]={0,0};
   for(auto& v:voices){
    int velocity=0;for(auto& port:world.held){auto it=port.second.find(v.first);if(it!=port.second.end())velocity=it->second;}
    const double step=juce::MathConstants<double>::twoPi*440*std::exp2((v.first-69)/12.)/48000;
    for(int i=0;i<480;++i){
     v.second.second=velocity?velocity/127.*(world.loud?2.:.1):v.second.second*.9995;
     const auto x=float(std::sin(v.second.first)*v.second.second);v.second.first+=step;b.addSample(0,i,x);b.addSample(1,i,x);
    }
   }
   for(auto it=voices.begin();it!=voices.end();)it=it->second.second<1e-6?voices.erase(it):std::next(it);
  }
  const juce::ScopedLock lock(p->getCallbackLock());p->processBlock(b,m);
 }
 void step(){
  world.now+=1;++ms;
  if(!TestHiRes::stalled){const auto now=TestHiRes::running;for(auto* t:now)if(TestHiRes::running.count(t))t->hiResTimerCallback();}
  if(world.audioRunning&&ms%10==0)audio();
  if(messageThread&&ms%20==0)p->timerCallback();
 }
 void run(double t){for(int i=0;i<t;++i)step();}
 template<class F> bool until(F f,int limit=600000){for(int i=0;i<limit;++i){if(f())return true;step();}return f();}
 bool finish(int limit=600000){return until([&]{return p->phase==Instrument::inactive;},limit);}
};
