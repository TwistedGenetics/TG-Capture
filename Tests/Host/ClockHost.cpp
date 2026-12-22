// The same chord path on JUCE's real clock and high-resolution thread, cancelled at random moments.
// Looks for deadlocks and for a note-on that slips out after the note-offs.
#define TG_REAL_CLOCK
#include "HostRig.h"
int main(){
 ScopedJuceInitialiser_GUI gui;Rig r;Random random(13);int cancelled=0,noted=0;
 auto a=JSON::parse(R"({"title":"Clock","port":"synth","channel":1,"levels":[100],"gap":0,"chord":{"rows":[
  {"root":60,"notes":[60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75],"hold":0.1,"tail":0,"strum":3}]}})");
 for(int i=0;i<400;++i){
  {const std::lock_guard<std::mutex> lock(TestMidiOutput::gate);world.log.clear();}
  r.p->startChordBank(a,false);if(r.p->phase!=Instrument::waiting){std::cerr<<"FAILED to start: "<<r.p->status<<"\n";return 1;}
  r.p->timerCallback();r.audio();
  const double stop=Time::getMillisecondCounterHiRes()+random.nextDouble()*70;
  r.p->timerCallback();
  while(Time::getMillisecondCounterHiRes()<stop)Thread::sleep(1);
  if(i%4==0)r.p->autoControl("cancel");else if(i%4==1)r.p->autoEnd("closed");else if(i%4==2){++r.p->instrumentChanges;r.p->timerCallback();}
  else{r.p->prepareToPlay(48000,480);r.p->timerCallback();}
  size_t size;
  {const std::lock_guard<std::mutex> lock(TestMidiOutput::gate);size=world.log.size();if(world.sounding()){std::cerr<<"FAILED: note left on, run "<<i<<"\n";return 1;}}
  Thread::sleep(4);
  {const std::lock_guard<std::mutex> lock(TestMidiOutput::gate);if(world.log.size()!=size){std::cerr<<"FAILED: MIDI after stop, run "<<i<<"\n";return 1;}}
  if(r.p->phase==Instrument::paused)r.p->autoControl("cancel");
  if(r.p->phase!=Instrument::inactive){std::cerr<<"FAILED: still running\n";return 1;}
  ++cancelled;noted+=int(size);
 }
 std::cout<<"Real clock passed "<<cancelled<<" random stops, "<<noted<<" messages\n";
}
