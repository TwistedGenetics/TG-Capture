// Chord capture inside the real plug-in, with fake ports, clock and synth from HostRig.h.
#include "HostRig.h"
#include <csignal>
#include <sys/resource.h>
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<": " #x "\n";std::exit(1);}}while(0)
using P=Instrument;

// Bristol Mist with short times: hold .2, tail .1, gap .05, strum 8 ms.
static var request(String port="synth",int passes=1,bool replace=true){
 auto a=JSON::parse(R"({"title":"Bristol Mist","channel":3,"levels":[32,80,127],"gap":0.05,"norm":0,"trim":false,"loop":false,
  "chord":{"interval":12,"firstTrigger":48,"rows":[
  {"name":"Dm9","root":62,"notes":[62,65,69,72,76],"hold":0.2,"tail":0.1,"strum":8},
  {"name":"Bbmaj7","root":58,"notes":[58,62,65,69],"hold":0.2,"tail":0.1,"strum":8},
  {"name":"Fmaj7","root":53,"notes":[53,57,60,64],"hold":0.2,"tail":0.1,"strum":8},
  {"name":"Cadd9","root":60,"notes":[60,64,67,74],"hold":0.2,"tail":0.1,"strum":8}]}})");
 a.getDynamicObject()->setProperty("port",port);a.getDynamicObject()->setProperty("replace",replace);
 a["chord"].getDynamicObject()->setProperty("passes",passes);return a;
}
static void put(var o,const char* k,var v){o.getDynamicObject()->setProperty(k,v);}
static const std::vector<std::vector<int>> bristol={{62,65,69,72,76},{58,62,65,69},{53,57,60,64},{60,64,67,74},
 {74,77,81,84,88},{70,74,77,81},{65,69,72,76},{72,76,79,86},{86,89,93,96,100},{82,86,89,93},{77,81,84,88},{84,88,91,98}};

static void live(Rig& r,String route){
 r.p->virtual12=TestMidiOutput::createNewDevice("TG Capture J12");r.p->midiRoute12=route;r.p->directRevision=5;
 r.p->liveDispatch=[](var){};
}
// Every note-on has exactly one later note-off on the same port and channel. No doubled notes.
static void balanced(){
 std::map<std::string,int> held;
 for(auto& m:world.log){auto& h=held[m.port+" "+std::to_string(m.channel)+" "+std::to_string(m.note)];if(m.velocity){CHECK(h==0);h=1;}else h=0;}
 for(auto& h:held)CHECK(h.second==0);
 CHECK(world.other.empty()); // no all-notes-off or controllers sent to anyone
}
static int ons(){int n=0;for(auto& m:world.log)n+=m.velocity>0;return n;}

// Everything about the loaded instrument: samples, mapping, model, engine regions and WAV files.
struct Snapshot {
 String text;std::map<String,int64> files;
 static int64 hash(const void* d,size_t n){return int64(tg::archive::hash(static_cast<const uint8_t*>(d),n));}
 explicit Snapshot(Rig& r){
  auto m=r.p->model.clone();
  for(auto k:{"autoBusy","status","history","historyIndex","engineBypassed","inputMonitoring"})m.getDynamicObject()->removeProperty(k);
  text=JSON::toString(m,true);
  auto add=[&](const tg::Sample& s){text<<"|"<<s.size()<<" "<<s.rate<<" "<<hash(s.left.data(),4*s.left.size())<<" "<<hash(s.right.data(),4*s.right.size());};
  add(r.p->engine.wave);add(r.p->originalMain);for(auto& z:r.p->engine.zones)add(z);
  for(int i=0;i<r.p->engine.nr;++i){auto& q=r.p->engine.regions[size_t(i)];text<<"/"<<q.zone<<" "<<q.low<<" "<<q.high<<" "<<q.root<<" "<<q.vmin<<" "<<q.vmax<<" "<<q.a<<" "<<q.b<<" "<<q.tune<<" "<<q.gain;}
  text<<r.p->source.getFullPathName();
  for(auto& f:r.dir.findChildFiles(File::findFiles,true)){MemoryBlock b;f.loadFileAsData(b);files[f.getFullPathName()]=hash(b.getData(),b.getSize());}
 }
};
static void intact(Rig& r,const Snapshot& before){
 const Snapshot now(r);CHECK(now.text==before.text);
 for(auto& f:before.files){CHECK(now.files.count(f.first)==1);CHECK(now.files.at(f.first)==f.second);} // earlier files untouched
 CHECK(r.dir.findChildFiles(File::findFiles,true,"*.part").isEmpty());
}
// A finished run that failed: released, idle, and the port given back.
static void stopped(Rig& r){
 CHECK(r.p->phase==P::inactive&&!bool(r.p->model["autoBusy"]));CHECK(!r.p->chordPlan&&!r.p->port&&r.p->chordOut==nullptr);
 CHECK(r.p->bankSwap.state()==tg::BankSwap::State::idle&&TestHiRes::running.empty());CHECK(r.p->rec.mode==tg::Recorder::idle);
 CHECK(world.sounding()==0);balanced();
 const auto size=world.log.size();r.run(400);CHECK(world.log.size()==size); // nothing arrives late
}
static bool plays(Rig& r,int note,int velocity,int zone){
 r.p->engine.reset();r.p->engine.on(note,float(velocity)/127.f);
 const auto& v=r.p->engine.voices[0];const bool ok=v.note==note&&v.region.zone==zone&&std::abs(v.speed-1)<1e-12&&r.p->engine.voices[1].note<0;
 r.p->engine.reset();return ok;
}
// The old instrument: six notes sampled by the existing Notes path, then back on the Capture page.
// Checkpoint 3 supplies the editor route that gets here without clearing the bank.
static void oldBank(Rig& r){
 auto a=JSON::parse(R"({"title":"Old","port":"synth","channel":1,"low":36,"high":48,"step":6,"levels":[40,110],"hold":0.1,"tail":0,"gap":0,"norm":0,"trim":false,"loop":false})");
 r.p->startBank(a,false);r.finish();CHECK(r.p->status=="Auto Sampler complete"&&r.p->model["zones"].size()==6);CHECK(plays(r,48,127,5));
 r.p->set("editorTab","capture");r.p->configure();CHECK(r.p->capturePage);world.log.clear();r.run(100);
}
// The level of one pitch in a recorded take.
static double level(const tg::Sample& s,int note){
 const double w=MathConstants<double>::twoPi*440*std::exp2((note-69)/12.)/s.rate;double a=0,b=0;const int from=4800,to=9600;
 for(int i=from;i<to;++i){a+=s.left[size_t(i)]*std::cos(w*i);b+=s.left[size_t(i)]*std::sin(w*i);}
 return 2*std::sqrt(a*a+b*b)/(to-from);
}
static String name(int take){
 static const char* chords[]={"Dm9","Bbmaj7","Fmaj7","Cadd9"};static const char* v[]={"032","080","127"};const int k=take/3;
 return "Bristol Mist P"+String(k/4+1)+" 0"+String(k%4+1)+" "+chords[k%4]+" "+String(MidiMessage::getMidiNoteName(48+k,true,true,3))+" V"+v[take%3]+".wav";
}

// One full run on each kind of output.
static void complete(const char* route){
 Rig r;oldBank(r);const bool isLive=String(route)!="synth";std::vector<int> releases;
 if(isLive){live(r,route);r.p->liveDispatch=[&](var q){CHECK(q["op"].toString()=="release");releases.push_back(world.sounding());};}
 const Snapshot before(r);const auto oldFiles=before.files;
 r.p->startChordBank(request(isLive?"@live11":"synth",3),false);CHECK(r.p->phase==P::waiting);
 // The old bank stays loaded until the very last take is saved.
 CHECK(r.until([&]{return r.p->stepIndex==36;}));CHECK(r.p->phase==P::waiting);intact(r,before);
 CHECK(r.finish(200));CHECK(r.p->status=="Chord bank complete");

 const String port=isLive?String(route)=="iac"?"IAC Driver (TG Capture)":"virtual":"synth";
 size_t at=0;double lastOff=0;
 for(int take=0;take<36;++take){
  const auto& notes=bristol[size_t(take/3)];const int velocity=take%3==0?32:take%3==1?80:127;const double start=world.log[at].at;
  CHECK(start>lastOff+100); // tail and gap are respected
  for(size_t i=0;i<notes.size();++i){auto& m=world.log[at++];CHECK(m.note==notes[i]&&m.velocity==velocity&&m.channel==3&&String(m.port)==port);CHECK(m.at==start+8*double(i));}
  for(size_t i=0;i<notes.size();++i){auto& m=world.log[at++];CHECK(m.note==notes[i]&&m.velocity==0&&m.channel==3&&String(m.port)==port&&m.at==start+200);lastOff=m.at;}
 }
 CHECK(at==world.log.size());balanced();
 CHECK(releases==(isLive?std::vector<int>{0}:std::vector<int>{})); // Live is released once, after the notes

 auto z=r.p->model["zones"];CHECK(z.size()==36&&bool(r.p->model["zoneOn"])&&!bool(r.p->model["sliceOn"])&&r.p->model["editorTab"]=="map"&&!r.p->capturePage);
 CHECK(r.p->engine.nr==36&&r.p->engine.zones[36].size()==0&&r.p->engine.wave.size()==0);
 for(int i=0;i<36;++i){
  auto& s=r.p->engine.zones[size_t(i)];CHECK(z[i]["name"].toString()==name(i));CHECK(File(z[i]["path"].toString()).existsAsFile());
  CHECK(int(z[i]["root"])==48+i/3&&int(z[i]["low"])==48+i/3&&int(z[i]["high"])==48+i/3);CHECK(s.size()==14400&&s.rate==48000);
  float early=0;for(int n=0;n<960;++n)early=jmax(early,std::abs(s.left[size_t(n)]));CHECK(early>.001f); // no long silence at the front
  // The audio is this chord, at this velocity, and not the chord before it.
  const double want=(i%3==0?32:i%3==1?80:127)/127.*.1;
  for(int n:bristol[size_t(i/3)])CHECK(std::abs(level(s,n)-want)<want*.12);
  if(i>=3)for(int n:bristol[size_t(i/3-1)]){bool near=false;for(int m:bristol[size_t(i/3)])near|=std::abs(m-n)<3;if(!near)CHECK(level(s,n)<want*.12);}
  CHECK(plays(r,48+i/3,i%3==0?56:i%3==1?57:104,i));
 }
 CHECK(!plays(r,60,100,0));
 for(auto& f:oldFiles)CHECK(File(f.first).existsAsFile()); // old WAVs are still on disk
 CHECK(!r.p->port&&!r.p->chordPlan&&world.open==(isLive?1:0));
 // Save, reload and carry on with the ordinary Notes sampler.
 MemoryBlock state;r.p->getStateInformation(state);
 {const auto keep=world;Rig q;q.p->setStateInformation(state.getData(),int(state.getSize()));CHECK(q.p->model["zones"].size()==36&&plays(q,59,127,35)&&q.p->engine.zones[35].left==r.p->engine.zones[35].left);world=keep;}
 auto preset=r.dir.getChildFile("bank.tgcap");CHECK(r.p->instrumentFile(preset,true,false)&&r.p->instrumentFile(preset,false,false)&&plays(r,52,80,13));
 {const ScopedLock lock(r.p->getCallbackLock());r.p->discardInstrument("capture");}
 world.log.clear();auto notes=JSON::parse(R"({"title":"After","port":"synth","channel":1,"low":40,"high":40,"step":1,"levels":[90],"hold":0.1,"tail":0,"gap":0,"norm":0,"trim":false,"loop":false})");
 r.p->startBank(notes,false);r.finish();CHECK(r.p->status=="Auto Sampler complete"&&r.p->model["zones"].size()==1);balanced();CHECK(ons()==1);
}

// Interrupt at every millisecond of a take: arming, strum, hold, note-off, tail, save and gap.
static void interrupted(){
 enum Way{cancel,editorClosed,routeLost,projectLoaded,destroyed,panicOnSecond};
 for(int way=cancel;way<=panicOnSecond;++way){
  Rig r;oldBank(r);const bool isLive=way==routeLost;if(isLive)live(r,"virtual");
  MemoryBlock other;{Rig q;q.p->set("prefix","Other");q.p->getStateInformation(other);}
  world.log.clear();world.ports.insert("synth");
  for(int at=0;at<=420;at+=way==projectLoaded||way==destroyed?3:1){
   std::unique_ptr<Rig> own;Rig* q=&r;
   if(way==projectLoaded||way==destroyed){own=std::make_unique<Rig>();oldBank(*own);q=own.get();}
   world.log.clear();const Snapshot before(*q);
   q->p->startChordBank(request(isLive?"@live11":"synth"),false);CHECK(q->p->phase==P::waiting);
   if(way==panicOnSecond){CHECK(q->until([&]{return q->p->stepIndex==1;}));}
   q->run(at);
   if(way==cancel||way==panicOnSecond)q->p->autoControl("cancel");
   if(way==editorClosed)q->p->autoEnd("Auto Sampler stopped when editor closed");
   if(way==routeLost){++q->p->directRevision;q->run(20);CHECK(q->p->status.startsWith("Live route lost"));}
   if(way==projectLoaded){
    q->p->setStateInformation(other.getData(),int(other.getSize()));q->run(20);
    CHECK(q->p->status.startsWith("Another instrument"));CHECK(q->p->model["prefix"]=="Other"&&q->p->model["zones"].size()==0);stopped(*q);continue; // the recalled project wins
   }
   if(way==destroyed){q->p.reset();CHECK(world.sounding()==0&&world.open==0&&TestHiRes::running.empty());balanced();continue;}
   stopped(*q);intact(*q,before);CHECK(plays(*q,48,127,5));
  }
 }
}

static void unplugged(){
 for(int at=0;at<=600;at+=7)for(int choice=0;choice<3;++choice){
  Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);r.run(at);
  world.ports.erase("synth");CHECK(r.until([&]{return r.p->phase==P::paused;},600));
  CHECK(r.p->status.startsWith("MIDI output disconnected"));CHECK(TestHiRes::running.empty()&&!r.p->port);intact(r,before);balanced();
  r.p->autoControl("retry");CHECK(r.p->phase==P::paused&&r.p->status.contains("still disconnected"));r.run(500);CHECK(r.p->phase==P::paused);
  if(choice==0){r.p->autoControl("cancel");CHECK(r.p->phase==P::inactive);intact(r,before);continue;}
  world.ports.insert("synth");const int done=r.p->stepIndex;r.p->autoControl(choice==1?"retry":"skip");
  CHECK(world.sounding()==0); // the synth's hanging notes are released on reconnection
  CHECK(r.finish());CHECK(r.p->status=="Chord bank complete"&&r.p->model["zones"].size()==(choice==1?12:11));CHECK(world.sounding()==0);
  if(choice==2)CHECK(int(r.p->model["zones"][done]["vlo"])!=(done%3==0?1:done%3==1?57:104)||int(r.p->model["zones"][done]["root"])!=48+done/3);
  for(auto& f:before.files)CHECK(File(f.first).existsAsFile());
 }
 // The IAC port used for Live can vanish too.
 Rig r;oldBank(r);live(r,"iac");const Snapshot before(r);r.p->startChordBank(request("@live11"),false);r.run(60);CHECK(world.sounding()>0);
 world.ports.erase("IAC Driver (TG Capture)");CHECK(r.until([&]{return r.p->phase==P::paused;},600));intact(r,before);
 for(auto& m:world.log)CHECK(m.port!="virtual"); // never spills onto the other Live port
 world.ports.insert("IAC Driver (TG Capture)");r.p->autoControl("retry");CHECK(world.sounding()==0);CHECK(r.finish()&&r.p->status=="Chord bank complete");
 for(auto& m:world.log)CHECK(m.port!="virtual");
}

static void disk(){
 std::signal(SIGXFSZ,SIG_IGN);rlimit full{};getrlimit(RLIMIT_FSIZE,&full);
 // The disk fills part-way through a write, at several sizes, on each take. A 0.3 s take is 86 kB.
 for(int bad:{0,5,11})for(rlim_t bytes:{rlim_t(0),rlim_t(20),rlim_t(40000),rlim_t(86000)}){
  Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);CHECK(r.until([&]{return r.p->stepIndex==bad;}));
  auto low=full;low.rlim_cur=bytes;setrlimit(RLIMIT_FSIZE,&low);const bool ended=r.finish(2000);setrlimit(RLIMIT_FSIZE,&full);
  CHECK(ended&&r.p->status.startsWith("WAV write failed"));stopped(r);intact(r,before);
  CHECK(r.dir.getChildFile("Bristol Mist").findChildFiles(File::findFiles,false).size()==bad); // good takes stay, no partial file
 }
 // The folder disappears.
 {Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);r.until([&]{return r.p->stepIndex==2;});r.dir.getChildFile("Bristol Mist").deleteRecursively();
  r.finish();CHECK(r.p->status.startsWith("WAV write failed"));stopped(r);intact(r,before);}
 // A finished WAV is lost, cut short or overwritten before the bank is installed.
 for(int kind=0;kind<4;++kind){
  Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);CHECK(r.until([&]{return r.p->stepIndex==12;}));
  auto f=r.dir.getChildFile("Bristol Mist").getChildFile(name(7));CHECK(f.existsAsFile());MemoryBlock b;f.loadFileAsData(b);
  if(kind==0)f.deleteFile();if(kind==1)f.replaceWithText("not audio");
  if(kind==2){std::memset(static_cast<char*>(b.getData())+44,0,b.getSize()-44);f.replaceWithData(b.getData(),b.getSize());}
  if(kind==3)CHECK(r.dir.getChildFile("Old").findChildFiles(File::findFiles,false)[0].copyFileTo(f)); // a different, shorter WAV
  r.finish();CHECK(r.p->status.startsWith("A recorded WAV failed"));stopped(r);intact(r,before);CHECK(plays(r,36,40,0));
 }
 // Existing files are never overwritten: a second run gets new names.
 {Rig r;r.p->startChordBank(request(),false);r.finish();const Snapshot first(r);
  r.p->set("editorTab","capture");r.p->configure();r.p->startChordBank(request(),false);r.finish();CHECK(r.p->status=="Chord bank complete");
  for(auto& f:first.files){MemoryBlock b;File(f.first).loadFileAsData(b);CHECK(Snapshot::hash(b.getData(),b.getSize())==f.second);}
  CHECK(r.dir.findChildFiles(File::findFiles,true,"*.wav").size()==24);}
}

static void audio(){
 // The host stops calling the plug-in.
 for(int at:{0,30,60,150,230,320}){Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);r.run(at);world.audioRunning=false;CHECK(r.until([&]{return r.p->phase==P::paused;},6000));
  if(at==0)CHECK(ons()==0); // no note is sent until recording has really started
  CHECK(r.p->status.startsWith("Audio stopped arriving"));CHECK(world.sounding()==0);balanced();intact(r,before);
  if(at%20){r.p->autoControl("cancel");stopped(r);intact(r,before);continue;}
  world.audioRunning=true;r.p->autoControl("retry");CHECK(r.finish()&&r.p->status=="Chord bank complete"&&r.p->model["zones"].size()==12);}
 // Audio drops out and comes back without a restart. The frame count would be right, but the take has a hole in it.
 for(int at=45;at<330;at+=15)for(int gap:{260,300,900}){Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);r.until([&]{return ons()>0;});r.run(at-45);
  world.audioRunning=false;r.run(gap);world.audioRunning=true;CHECK(r.until([&]{return r.p->phase==P::paused||r.p->stepIndex>0;},4000));
  CHECK(r.p->phase==P::paused&&r.p->stepIndex==0&&r.p->status.startsWith("Audio was interrupted"));CHECK(world.sounding()==0);balanced();intact(r,before);
  r.p->autoControl("retry");CHECK(r.finish()&&r.p->model["zones"].size()==12);}
 // The host restarts audio, at the same or a new rate. Retry continues the same run.
 for(double rate:{48000.,44100.})for(int at=25;at<340;at+=9){
  Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);r.run(at);if(r.p->phase==P::waiting)continue;
  r.p->prepareToPlay(rate,480);r.run(20);CHECK(r.p->phase==P::paused&&r.p->status.startsWith("Audio was interrupted"));CHECK(world.sounding()==0);balanced();intact(r,before);
  if(at%2)continue;
  r.p->prepareToPlay(48000,480);r.p->autoControl("retry");CHECK(r.finish()&&r.p->status=="Chord bank complete"&&r.p->model["zones"].size()==12);
 }
 // Silence, clipping, retry, skip and pause.
 {Rig r;oldBank(r);const Snapshot before(r);world.silent=true;r.p->startChordBank(request(),false);r.run(700);CHECK(r.p->phase==P::paused&&r.p->status.startsWith("Silence"));intact(r,before);
  world.silent=false;world.loud=true;r.p->autoControl("retry");r.run(700);CHECK(r.p->phase==P::paused&&r.p->status.startsWith("Clipping"));intact(r,before);
  world.loud=false;r.run(300);r.p->autoControl("skip");r.run(100);r.p->autoControl("pause");r.run(2000);CHECK(r.p->phase==P::paused&&r.p->stepIndex==2);intact(r,before);balanced();
  r.p->autoControl("retry");CHECK(r.finish()&&r.p->status=="Chord bank complete"&&r.p->model["zones"].size()==11&&int(r.p->model["zones"][0]["vlo"])==57);}
 {Rig r;oldBank(r);const Snapshot before(r);world.silent=true;r.p->startChordBank(request(),false);
  for(int i=0;i<12;++i){CHECK(r.until([&]{return r.p->phase==P::paused;},2000));r.p->autoControl("skip");}
  r.finish();CHECK(r.p->status.startsWith("No samples accepted"));stopped(r);intact(r,before);}
}

static void threads(){
 // The editor thread hangs during a chord: notes still end on time and the take keeps its exact length.
 {Rig r;r.p->startChordBank(request(),false);CHECK(r.until([&]{return ons()==2;}));const double start=world.log[0].at;r.messageThread=false;r.run(900);r.messageThread=true;
  CHECK(world.sounding()==0&&world.log[9].at==start+200);balanced();CHECK(r.finish()&&r.p->model["zones"].size()==12&&r.p->engine.zones[0].size()==14400);}
 // The clock thread is starved: notes still end, the bad take is not kept, and retry works.
 for(int at=25;at<90;++at){Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);r.run(at);TestHiRes::stalled=true;
  const bool all=ons()>=5;CHECK(r.until([&]{return r.p->phase==P::paused||r.p->stepIndex==1;},3000));CHECK(world.sounding()==0);balanced();intact(r,before);
  CHECK(all==(r.p->stepIndex==1));if(all)continue;
  CHECK(r.p->status.startsWith("MIDI timing"));TestHiRes::stalled=false;r.p->autoControl("retry");CHECK(r.finish()&&r.p->model["zones"].size()==12);}
}

// Checks what was really played for each accepted take, against the plan and not against the plug-in's opinion.
// marks[i] is the size of the MIDI log when take i was accepted.
struct Watch {
 std::vector<size_t> marks;size_t from=0;int seen=0;
 void step(Rig& r,const std::vector<std::vector<int>>& chords,double strum,double hold){
  if(r.p->phase==P::paused)from=world.log.size();
  if(r.p->stepIndex==seen)return;
  const auto& notes=chords[size_t(seen/3)];CHECK(world.log.size()-from==2*notes.size());const double start=world.log[from].at;
  for(size_t i=0;i<notes.size();++i){
   auto& on=world.log[from+i];auto& off=world.log[from+notes.size()+i];
   CHECK(on.note==notes[i]&&on.velocity>0&&off.note==notes[i]&&off.velocity==0);
   CHECK(std::abs(on.at-start-strum*double(i))<=26&&std::abs(off.at-start-hold)<=26); // 25 ms, and the first note may be late too
  }
  from=world.log.size();++seen;
 }
};
static void timing(){
 // One delay at every clock reading, or during every message, of the first two takes.
 int accepted=0,paused=0;
 for(double strum:{8.,45.,49.,49.75})for(bool sending:{false,true})for(double delay:{3.,24.,30.,60.,190.,400.})for(int at=0;at<(sending?20:700);at+=sending?1:delay==60?1:7){
  Rig r;oldBank(r);const Snapshot before(r);auto a=request();for(int i=0;i<4;++i)put(a["chord"]["rows"][i],"strum",strum);
  world.reads=world.sends=0;(sending?world.delaySend:world.delayRead)=at;world.delay=delay;Watch w;
  r.p->startChordBank(a,false);bool stop=false;
  for(int t=0;t<3000&&r.p->stepIndex<2&&!stop;++t){r.step();w.step(r,bristol,strum,200);if(r.p->phase==P::paused){stop=true;CHECK(world.sounding()==0);balanced();}CHECK(r.p->phase!=P::inactive);}
  CHECK(stop||r.p->stepIndex==2);intact(r,before);
  if(!stop){++accepted;r.p->autoControl("cancel");stopped(r);intact(r,before);continue;}
  ++paused;CHECK(r.p->status.contains("Retry or skip"));
  if(at%5)continue;
  w.from=world.log.size();world.delayRead=world.delaySend=-1;r.p->autoControl("retry");while(r.p->phase!=P::inactive&&r.p->stepIndex<12){r.step();w.step(r,bristol,strum,200);}
  CHECK(r.finish()&&r.p->status=="Chord bank complete"&&r.p->model["zones"].size()==12);
 }
 CHECK(accepted>200&&paused>200);std::cout<<"  "<<accepted<<" on time, "<<paused<<" paused\n";
 // Both threads held up over the note-off: 200 ms chord, released from 5 to 700 ms late.
 for(int late=5;late<=700;late+=5){Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);CHECK(r.until([&]{return ons()==5;}));r.run(120);
  TestHiRes::stalled=true;r.messageThread=false;const double end=world.log[0].at+200;while(world.now<end+late-1)r.step();TestHiRes::stalled=false;r.messageThread=true;
  CHECK(r.until([&]{return r.p->phase==P::paused||r.p->stepIndex==1;},3000));CHECK((r.p->stepIndex==1)==(late<=25));CHECK(world.sounding()==0);balanced();intact(r,before);
  if(late>25){CHECK(r.p->status.startsWith("MIDI timing"));r.p->autoControl(late%2?"retry":"skip");CHECK(r.finish()&&r.p->model["zones"].size()==(late%2?12:11));}}
 // The port goes in the last moments of a chord, between two regular checks.
 for(int at=0;at<200;at+=3){Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request(),false);CHECK(r.until([&]{return ons()>0;}));r.run(at);world.ports.erase("synth");r.p->nextPortCheck=1e12;
  CHECK(r.until([&]{return r.p->phase==P::paused||r.p->stepIndex==1;},3000));CHECK(r.p->phase==P::paused&&r.p->stepIndex==0&&r.p->status.startsWith("MIDI output disconnected"));intact(r,before);}
}

// What the editor asks for: the plan it shows, previews, the user's progressions, MIDI Learn and recall.
// Every progression in the library can really be sampled: the planner accepts its exact notes with the default three octave
// passes, on every mapping that suits any progression, and its names are safe in filenames.
static void library(){
 const auto m=JSON::parse(File(TG_LIBRARY).getChildFile("manifest.json"));CHECK(m["progressions"].size()==500);Rig r;
 for(int i=0;i<500;++i){
  const auto x=m["progressions"][i];const auto name=x["name"].toString();CHECK(P::progressionName(name));var genre;for(int g=0;g<m["genres"].size();++g)if(m["genres"][g]["genre"]==x["genre"])genre=m["genres"][g];CHECK(genre.isObject());
  Array<var> rows;for(int k=0;k<x["notes"].size();++k){auto q=JSON::parse("{}");put(q,"name",x["chords"][k]);put(q,"root",x["notes"][k][0]);put(q,"notes",x["notes"][k]);for(auto f:{"hold","tail","strum"})put(q,f,genre[f]);rows.add(q);}
  for(int mapping:{0,1,2}){auto a=request("synth",3);put(a["chord"],"rows",rows);put(a["chord"],"mapping",mapping);put(a["chord"],"firstTrigger",mapping==1?24:48);const auto p=r.p->chordPlanInfo(a);
   CHECK(bool(p["ok"])&&p["keys"].size()==3*rows.size()&&p["warnings"].size()==0);for(int k=0;k<p["keys"].size();++k)for(int n=0;n<p["keys"][k]["notes"].size();++n)CHECK(int(p["keys"][k]["notes"][n])==int(x["notes"][k%rows.size()][n])+12*(k/rows.size()));}
 }
}
static void editor(){
 {Rig r;const auto info=r.p->chordPlanInfo(request("synth",3));CHECK(bool(info["ok"])&&info["keys"].size()==12&&int(info["takes"])==36);
  for(int i=0;i<12;++i){auto k=info["keys"][i];CHECK(int(k["trigger"])==48+i&&int(k["row"])==i%4&&int(k["pass"])==i/4&&int(k["offset"])==12*(i/4));for(size_t j=0;j<bristol[size_t(i)].size();++j)CHECK(int(k["notes"][int(j)])==bristol[size_t(i)][j]);}
  CHECK(std::abs(double(info["seconds"])-12*3*.35)<1e-9);CHECK(world.log.empty()&&r.p->phase==P::inactive);
  const auto bad=r.p->chordPlanInfo(request("synth",8));CHECK(!bool(bad["ok"])&&bad["error"]["message"].toString().contains("Pass 6, row 1 (Dm9), note 3")&&int(bad["error"]["row"])==0&&bad["keys"].size()==0);
  for(auto a:{var(),var("x"),JSON::parse("{\"chord\":[]}")})CHECK(!bool(r.p->chordPlanInfo(a)["ok"]));CHECK(r.p->chordStatus()["mode"]=="idle");}
 // Previews: any range, on the beat, nothing recorded, and a loaded bank stays.
 {Rig r;oldBank(r);const Snapshot before(r);auto a=request("synth",3,false);put(a,"preview",JSON::parse(R"({"from":4,"count":5,"velocity":99,"step":250})"));r.p->startChordBank(a,true);const double start=world.now;
  CHECK(r.until([&]{return r.p->chordStatus()["mode"]=="preview"&&int(r.p->chordStatus()["key"])==6;},3000));CHECK(r.finish(5000));stopped(r);intact(r,before);CHECK(Snapshot(r).files==before.files);
  size_t at=0;for(int i=4;i<9;++i)for(int half=0;half<2;++half)for(size_t j=0;j<bristol[size_t(i)].size();++j){auto& m=world.log[at++];CHECK(m.note==bristol[size_t(i)][j]&&m.velocity==(half?0:99));if(!half&&!j)CHECK(std::abs(m.at-start-250*(i-4))<=20);}
  CHECK(at==world.log.size());}
 for(auto bad:{R"({"from":-1})",R"({"from":12})",R"({"from":11,"count":2})",R"({"count":0})",R"({"velocity":0})",R"({"velocity":128})",R"({"step":10})",R"({"step":"x"})",R"({"from":0.5})",R"({"count":2147483647,"from":1})"}){
  Rig r;auto a=request("synth",3,false);put(a,"preview",JSON::parse(bad));r.p->startChordBank(a,true);CHECK(r.p->status=="Invalid preview"&&r.p->phase==P::inactive&&!r.p->port);r.run(300);CHECK(world.log.empty());}
 // Review 3: a preview plays every strum exactly as it will be recorded. If the beat is too short for that, the beat is
 // made longer and the user is told. Each chord's own strum is used, and the beat stays even.
 for(double strum:{0.,8.,30.,49.})for(double step:{100.,150.,250.,500.,1000.})for(int count:{1,4,12}){
  Rig r;auto a=request("synth",3,false);const double strums[]={strum,strum/2,8,0};for(int i=0;i<4;++i)put(a["chord"]["rows"][i],"strum",strums[i]);
  auto v=JSON::parse("{}");put(v,"count",count);put(v,"step",step);put(a,"preview",v);r.p->startChordBank(a,true);
  double need=0;for(int i=0;i<jmin(count,4);++i)need=jmax(need,strums[i]*double(bristol[size_t(i)].size()-1)+100);if(count>1)need+=20;
  const double beat=jmax(step,std::ceil(need));const auto info=r.p->chordStatus();
  CHECK(bool(info["extended"])==(beat>step)&&double(info["step"])==beat);
  CHECK(r.p->status==(beat>step?"Preview lengthened to "+String(beat/1000,2)+" s per chord, so strums play as recorded":String("Preview")));
  CHECK(r.finish(int(beat*count+500)));stopped(r);size_t at=0;double first=0;
  for(int i=0;i<count;++i){const auto& notes=bristol[size_t(i)];const double begin=world.log[at].at;if(!i)first=begin;CHECK(std::abs(begin-first-beat*i)<=20);
   for(size_t j=0;j<notes.size();++j){auto& m=world.log[at++];CHECK(m.note==notes[j]&&m.velocity==127);CHECK(std::abs(m.at-begin-strums[i%4]*double(j))<=1);}
   for(size_t j=0;j<notes.size();++j){auto& m=world.log[at++];CHECK(m.velocity==0&&m.at-begin>=strums[i%4]*double(notes.size()-1)+100);}}
  CHECK(at==world.log.size());}
 // Humanise: the stored delay and softness of every note are what is recorded, at every velocity and pass, and what is previewed.
 {const int late[4][5]={{0,12,3,28,7},{0,0,20,5},{9,0,4,14},{0,160,1,2}},soft[4][5]={{0,16,5,9,28},{3,0,0,50},{0,0,0,0},{1,2,3,0}};
  auto feel=[&](var& a){for(int i=0;i<4;++i){Array<var> l,s;for(size_t j=0;j<bristol[size_t(i)].size();++j){l.add(late[i][j]);s.add(soft[i][j]);}put(a["chord"]["rows"][i],"late",l);put(a["chord"]["rows"][i],"soft",s);put(a["chord"]["rows"][i],"strum",8);}};
  auto want=[&](int key,int velocity){const auto& n=bristol[size_t(key)];std::vector<std::array<int,3>> v;for(size_t j=0;j<n.size();++j)v.push_back({int(j)*8+late[key%4][j],n[j],int(std::lround(velocity*(100-soft[key%4][j])/100.))});
   std::stable_sort(v.begin(),v.end(),[](auto& a,auto& b){return a[0]<b[0];});return v;};
  auto same=[&](size_t& at,int key,int velocity){const auto w=want(key,velocity);const double begin=world.log[at].at-w[0][0];for(auto& x:w){auto& m=world.log[at++];CHECK(m.note==x[1]&&m.velocity==x[2]&&std::abs(m.at-begin-x[0])<=1);}for(size_t j=0;j<w.size();++j)CHECK(world.log[at++].velocity==0);};
  {Rig r;auto a=request("synth",3);feel(a);r.p->startChordBank(a,false);CHECK(r.finish(400000));stopped(r);CHECK(r.p->model["zones"].size()==36);size_t at=0;for(int key=0;key<12;++key)for(int v:{32,80,127})same(at,key,v);CHECK(at==world.log.size());}
  {Rig r;auto a=request("synth",3,false);feel(a);put(a,"preview",JSON::parse(R"({"count":12,"step":250,"velocity":100})"));r.p->startChordBank(a,true);CHECK(r.p->chordStatus()["extended"]&&double(r.p->chordStatus()["step"])==288);CHECK(r.finish(20000));size_t at=0;for(int key=0;key<12;++key)same(at,key,100);CHECK(at==world.log.size());}
  for(auto bad:{"[0,1]","[0,1,2,3,201]","[0,1,2,3,-1]","\"x\"","[0,1,2,3,0.5]"}){Rig r;auto a=request("synth",1);feel(a);put(a["chord"]["rows"][0],"late",JSON::parse(bad));CHECK(!bool(r.p->chordPlanInfo(a)["ok"]));r.p->startChordBank(a,false);r.run(200);CHECK(world.log.empty()&&r.p->phase==P::inactive);}}
 // The preview's onsets are the recording's onsets.
 {auto onsets=[](bool preview){Rig r;auto a=request("synth",1,false);for(int i=0;i<4;++i)put(a["chord"]["rows"][i],"strum",45);put(a,"levels",var(Array<var>{100}));
   if(preview)put(a,"preview",JSON::parse(R"({"count":4,"step":120,"velocity":100})"));r.p->startChordBank(a,preview);CHECK(r.finish(20000));
   std::vector<double> out;double begin=0;bool off=true;for(auto& m:world.log){if(m.velocity){if(off)begin=m.at;out.push_back(m.at-begin);off=false;}else off=true;}return out;};
  const auto recorded=onsets(false),heard=onsets(true);CHECK(recorded.size()==17&&heard.size()==17);for(size_t i=0;i<17;++i)CHECK(std::abs(recorded[i]-heard[i])<=1);}
 // Stop, close and unplug during a preview at every 5 ms.
 for(int at=0;at<700;at+=5)for(int way=0;way<3;++way){Rig r;oldBank(r);const Snapshot before(r);auto a=request("synth",3,false);put(a,"preview",JSON::parse(R"({"from":0,"count":12,"step":120})"));r.p->startChordBank(a,true);r.run(at);
  if(way==0)r.p->autoControl("cancel");if(way==1){r.p.reset();CHECK(world.sounding()==0);balanced();continue;}if(way==2){world.ports.erase("synth");CHECK(r.finish(600));world.held.clear();}stopped(r);intact(r,before);}
 // The user's own progressions.
 {Rig r;r.p->presetRoot=r.dir.getChildFile("Presets");r.p->presetRoot.createDirectory();const auto data=JSON::parse(R"({"v":1,"rows":[{"root":60,"type":"m7","notes":[60,63,67,70]}]})");
  CHECK(r.p->chordLibrary()["user"].size()==0);CHECK(r.p->saveProgression("Night bus",data,false));CHECK(!r.p->saveProgression("Night bus",data,false)&&r.p->status=="Progression already exists");CHECK(r.p->saveProgression("Night bus",data,true));
  for(auto name:{"","..","a/b","a:b",".","x\\y"})CHECK(!r.p->saveProgression(name,data,true));CHECK(!r.p->saveProgression("bad",var("x"),false)&&!r.p->saveProgression("bad",JSON::parse("{}"),false));
  auto folder=r.p->progressionFolder();folder.getChildFile("junk.json").replaceWithText("nonsense");folder.getChildFile("big.json").replaceWithText("{\"rows\":[],\"x\":\""+String::repeatedString("a",70000)+"\"}");
  const auto lib=r.p->chordLibrary();CHECK(lib["user"].size()==1&&lib["user"][0]["name"]=="Night bus"&&int(lib["user"][0]["data"]["rows"][0]["notes"][1])==63);
  CHECK(r.p->soundFolder().findChildFiles(File::findFiles,false,"*.json").isEmpty()); // never listed as a sound preset
  CHECK(!r.p->deleteProgression("../x")&&!r.p->deleteProgression("missing"));
  r.p->presetRoot=r.dir.getChildFile("Gone");CHECK(!r.p->saveProgression("Night bus",data,false)&&r.p->status.startsWith("Preset folder unavailable"));CHECK(r.p->chordLibrary()["user"].size()==0);}
 // MIDI Learn hears the real input, only when it is on, on the chosen channel, and Capture still ignores the notes for playing.
 {Rig r;auto midi=[&](std::vector<MidiMessage> list){AudioBuffer<float> b(2,480);b.clear();MidiBuffer m;for(auto& x:list)m.addEvent(x,0);r.p->processBlock(b,m);bool seen=false;int t,x,y;while(r.p->learnQueue.pop(t,x,y))seen|=r.p->learner.feed(t,x,y);return seen;};
  CHECK(!midi({MidiMessage::noteOn(1,60,uint8(90))}));r.p->learnQueue.enabled=true;CHECK(midi({MidiMessage::noteOn(1,67,uint8(90)),MidiMessage::noteOn(1,50,uint8(90))}));CHECK(!r.p->learner.complete());
  CHECK(midi({MidiMessage::noteOff(1,67),MidiMessage::noteOff(1,50)})&&r.p->learner.complete()&&r.p->learner.notes()==(std::vector<int>{67,50}));for(auto& v:r.p->engine.voices)CHECK(v.note<0);
  r.p->set("midiChannel",2);r.p->configure();CHECK(!midi({MidiMessage::noteOn(1,40,uint8(90))}));CHECK(midi({MidiMessage::noteOn(2,41,uint8(90))}));}
 // The progression travels with the project. An older project has none, and an older preset leaves the current one alone.
 {Rig r;oldBank(r);r.p->set("chordCapture",JSON::parse(R"({"v":1,"name":"Mine"})"));MemoryBlock s;r.p->getStateInformation(s);CHECK(!String::fromUTF8(static_cast<const char*>(s.getData()),int(s.getSize())).contains("chordRun"));
  Rig q;const int loads=q.p->stateLoads;q.p->setStateInformation(s.getData(),int(s.getSize()));CHECK(q.p->model["chordCapture"]["name"]=="Mine"&&q.p->stateLoads==loads+1);
  Rig old;oldBank(old);CHECK(!old.p->model.hasProperty("chordCapture"));auto preset=old.dir.getChildFile("old.tgcap");CHECK(old.p->instrumentFile(preset,true,false));MemoryBlock project;old.p->getStateInformation(project);
  CHECK(q.p->instrumentFile(preset,false,false)&&q.p->model["chordCapture"]["name"]=="Mine");q.p->setStateInformation(project.getData(),int(project.getSize()));CHECK(!q.p->model.hasProperty("chordCapture"));}
}

static void requests(){
 auto refused=[](var a,const char* says,bool bank=true,bool test=false){
  Rig r;if(bank)oldBank(r);const Snapshot before(r);r.p->startChordBank(a,test);
  if(!r.p->status.contains(says))std::cerr<<r.p->status<<"\n";
  CHECK(r.p->status.contains(says));r.run(500);CHECK(world.log.empty()&&r.p->phase==P::inactive&&!r.p->port&&!r.p->chordPlan);intact(r,before);
  CHECK(!r.dir.getChildFile("Bristol Mist").exists());};
 refused(request("synth",1,false),"Confirm replacing");refused(request("missing"),"Cannot open MIDI output");refused(request("@live11"),"Apply a Live instrument");
 refused(request("synth",8),"Pass 6, row 1 (Dm9), note 3");
 auto bad=[&](auto change,const char* says){auto a=request();change(a);refused(a,says);};
 bad([](var a){put(a,"chord",var());},"Invalid chord settings");bad([](var a){put(a["chord"],"rows",var(Array<var>()));},"Add at least one chord");
 bad([](var a){put(a["chord"]["rows"][0],"notes",var("62"));},"Invalid chord settings");bad([](var a){put(a["chord"]["rows"][0],"notes",var(Array<var>{62,"65"}));},"Invalid chord settings");
 bad([](var a){put(a["chord"]["rows"][0],"notes",var(Array<var>{62.5}));},"Invalid chord settings");bad([](var a){a["chord"]["rows"][0].getDynamicObject()->removeProperty("root");},"Invalid chord settings");
 bad([](var a){put(a["chord"]["rows"][1],"inversion",4);},"Row 2 (Bbmaj7)");bad([](var a){put(a["chord"],"passes","three");},"Invalid chord settings");
 bad([](var a){put(a["chord"],"mapping",1);put(a["chord"],"overrides",var(Array<var>{-1,49,-1,-1}));},"black key");
 bad([](var a){put(a,"levels",var(Array<var>{80,32}));},"velocities");bad([](var a){put(a,"channel",17);},"Invalid Auto Sampler");bad([](var a){put(a,"title","..");},"Invalid Auto Sampler");
 bad([](var a){put(a,"gap",-1);},"Gap");
 // Not on Capture, or already busy.
 {Rig r;oldBank(r);r.p->set("editorTab","map");r.p->configure();r.p->startChordBank(request(),false);CHECK(r.p->phase==P::inactive&&r.p->status.startsWith("Use idle Capture"));}
 {Rig r;r.p->startChordBank(request(),false);r.run(60);const auto n=world.log.size();r.p->startChordBank(request(),false);r.p->startBank(request(),false);CHECK(world.log.size()==n);CHECK(r.finish()&&r.p->model["zones"].size()==12);}
 // Nothing loaded needs no confirmation. A captured main sample does.
 {Rig r;r.p->startChordBank(request("synth",1,false),false);CHECK(r.finish()&&r.p->status=="Chord bank complete");}
 {Rig r;auto f=r.dir.getChildFile("take.wav");{WavAudioFormat w;std::unique_ptr<OutputStream> s=f.createOutputStream();auto x=w.createWriterFor(s,AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(2).withBitsPerSample(24));AudioBuffer<float> b(2,4800);b.clear();b.setSample(0,9,.5f);b.setSample(1,9,.5f);x->writeFromAudioSampleBuffer(b,0,4800);}
  CHECK(r.p->load(f));r.p->startChordBank(request("synth",1,false),false);CHECK(r.p->status.startsWith("Confirm replacing"));const Snapshot before(r);
  r.p->startChordBank(request(),false);r.run(100);r.p->autoControl("cancel");stopped(r);intact(r,before);CHECK(r.p->engine.wave.size()==4800);
  // Loading another sample mid-run wins as well.
  r.p->startChordBank(request(),false);r.run(100);CHECK(r.p->load(f));r.run(20);CHECK(r.p->status.startsWith("Another instrument"));stopped(r);CHECK(r.p->engine.wave.size()==4800);}
 // Test chord plays one chord, records nothing and works beside a loaded bank without confirmation.
 {Rig r;oldBank(r);const Snapshot before(r);r.p->startChordBank(request("synth",1,false),true);r.run(100);CHECK(world.sounding()==5);r.run(600);stopped(r);intact(r,before);CHECK(ons()==5);CHECK(Snapshot(r).files==before.files);
  r.p->startChordBank(request("synth",1,false),true);r.run(10);r.p->autoControl("cancel");stopped(r);intact(r,before);}
 // A project saved during a run contains the old bank.
 {Rig r;oldBank(r);r.p->startChordBank(request(),false);r.run(700);MemoryBlock s;r.p->getStateInformation(s);
  const auto keep=world;Rig q;q.p->setStateInformation(s.getData(),int(s.getSize()));CHECK(q.p->model["zones"].size()==6&&!bool(q.p->model["autoBusy"])&&plays(q,48,127,5));world=keep;}
 // +12 recording with compensation, per-row lengths, and a chord name that is not a legal filename.
 {Rig r;auto a=request();put(a["chord"],"recordPitch",12);put(a["chord"],"compensate",true);put(a["chord"]["rows"][1],"hold",.4);put(a["chord"]["rows"][1],"name","C#m7/G:*?");put(a,"loop",true);
  r.p->startChordBank(a,false);CHECK(r.finish()&&r.p->status=="Chord bank complete");auto z=r.p->model["zones"];CHECK(world.log[0].note==74&&int(z[0]["pitch"])==-12&&int(z[0]["root"])==48);
  CHECK(r.p->engine.zones[3].size()==24000&&std::abs(double(z[3]["braceB"])-.8)<1e-9&&std::abs(double(z[0]["braceB"])-2/3.)<1e-9);CHECK(z[3]["name"].toString()=="Bristol Mist P1 02 C#m7-G C#2 V032.wav");
  r.p->engine.on(48,.1f);CHECK(std::abs(r.p->engine.voices[0].speed-.5)<1e-12);}
}

// Auto Loop: every zone and velocity layer gets it, in Notes and in Chords, and it holds until the key is released.
static void autoLoop(){
 for(bool chords:{false,true})for(bool loop:{true,false})for(bool trim:{false,true})for(int layers=1;layers<=3;++layers){
  Rig r;Array<var> levels;for(int i=0;i<layers;++i)levels.add(layers==1?100:32+i*47);
  if(chords){auto a=request();put(a,"loop",loop);put(a,"trim",trim);put(a,"levels",levels);r.p->startChordBank(a,false);}
  else{auto a=JSON::parse(R"({"title":"Loop","port":"synth","channel":1,"low":48,"high":60,"step":6,"hold":0.2,"tail":0.1,"gap":0,"norm":0})");put(a,"loop",loop);put(a,"trim",trim);put(a,"levels",levels);r.p->startBank(a,false);}
  CHECK(r.finish());auto zones=r.p->model["zones"];CHECK(zones.size()==(chords?4:3)*layers);
  for(int i=0;i<zones.size();++i){auto z=zones[i];
   CHECK(int(z["localLoop"])==int(loop)&&double(z["braceA"])==.35&&std::abs(double(z["braceB"])-2/3.)<1e-9);
   CHECK(double(z["trimA"])>=0&&double(z["trimB"])<=1&&double(z["trimA"])<double(z["trimB"]));
   const int note=z["root"],velocity=(int(z["vlo"])+int(z["vhi"]))/2;
   const auto level=[&](const MidiMessage* m,int blocks){float peak=0;for(int n=0;n<blocks;++n){AudioBuffer<float> b(2,480);b.clear();MidiBuffer q;if(!n&&m)q.addEvent(*m,0);const ScopedLock lock(r.p->getCallbackLock());r.p->processBlock(b,q);peak=b.getMagnitude(0,480);}return peak;};
   const auto on=MidiMessage::noteOn(1,note,uint8(velocity)),off=MidiMessage::noteOff(1,note);
   const float start=level(&on,10);CHECK(start>.0001f);
   const float later=level(nullptr,200); // two seconds into a sample of 0.3 s
   if(loop){
    CHECK(later>.0001f);int playing=0;const auto& s=r.p->engine.zones[size_t(int(z["slot"]))];const double a=z["trimA"],w=double(z["trimB"])-a;
    for(auto& v:r.p->engine.voices)if(v.note>=0){++playing;CHECK(v.region.zone==int(z["slot"]));CHECK(v.pos>=(a+w*.35)*s.size()-600&&v.pos<=(a+w*2/3.)*s.size()+2);}
    CHECK(playing==1);
   }else CHECK(later<.0001f);
   level(&off,300);CHECK(level(nullptr,1)<.0001f);for(auto& v:r.p->engine.voices)CHECK(v.note<0);
  }
  // One-shot ignores loops, as in J12d, but keeps them: back in Gate they are heard again without recording anew.
  if(loop&&trim)for(const char* trigger:{"one","gate"}){
   r.p->model["synth"].getDynamicObject()->setProperty("triggerMode",trigger);{const ScopedLock lock(r.p->getCallbackLock());r.p->configure();}
   auto z=r.p->model["zones"][0];CHECK(int(z["localLoop"])==1);AudioBuffer<float> b(2,480);
   const auto play=[&](const MidiMessage* m,int blocks){for(int n=0;n<blocks;++n){b.clear();MidiBuffer q;if(!n&&m)q.addEvent(*m,0);const ScopedLock lock(r.p->getCallbackLock());r.p->processBlock(b,q);}return b.getMagnitude(0,480);};
   const auto on=MidiMessage::noteOn(1,int(z["root"]),uint8((int(z["vlo"])+int(z["vhi"]))/2)),off=MidiMessage::noteOff(1,int(z["root"]));
   play(&on,10);const float later=play(nullptr,200);CHECK(String(trigger)=="one"?later<.0001f:later>.0001f);play(&off,300);CHECK(play(nullptr,1)<.0001f);
  }
  // The choice is in the saved project as well.
  MemoryBlock saved;r.p->getStateInformation(saved);const auto keep=world;Rig q;q.p->setStateInformation(saved.getData(),int(saved.getSize()));CHECK(q.p->engine.nr==zones.size());for(int i=0;i<q.p->engine.nr;++i)CHECK(q.p->engine.regions[size_t(i)].loop==int(loop));world=keep;
 }
}

// The sampler setup belongs to the project. Instruments and presets neither carry it nor change it.
static void samplerSetup(){
 Rig r;r.p->model.getDynamicObject()->setProperty("captureSetup",JSON::parse(R"({"v":1,"low":40})"));
 MemoryBlock project,preset;CHECK(r.p->saveState(project,true,false)&&r.p->saveState(preset,true,true));const auto keep=world;
 {Rig q;q.p->setStateInformation(project.getData(),int(project.getSize()));CHECK(int(q.p->model["captureSetup"]["low"])==40);}
 {Rig q;CHECK(q.p->readState(static_cast<const uint8*>(preset.getData()),preset.getSize(),true));CHECK(!q.p->model.hasProperty("captureSetup"));
  q.p->model.getDynamicObject()->setProperty("captureSetup",JSON::parse(R"({"v":1,"low":50})"));CHECK(q.p->readState(static_cast<const uint8*>(preset.getData()),preset.getSize(),true));CHECK(int(q.p->model["captureSetup"]["low"])==50);}
 world=keep;
}
int main(int argc,char** argv){ // name one section to run it alone
 ScopedJuceInitialiser_GUI gui;
 auto run=[&](const char* what,auto f){if(argc>1&&String(argv[1])!=what)return;const int n=checks;f();std::cout<<what<<": "<<checks-n<<"\n"<<std::flush;};
 run("hardware",[]{complete("synth");});run("Live virtual port",[]{complete("virtual");});run("Live IAC port",[]{complete("iac");});
 run("requests",requests);run("editor",editor);run("library",library);run("audio",audio);run("loop",autoLoop);run("setup",samplerSetup);run("threads",threads);run("timing",timing);run("disk",disk);run("unplugged",unplugged);run("interrupted",interrupted);
 std::cout<<"Chord capture passed "<<checks<<" checks in the real plug-in code\n";
}
