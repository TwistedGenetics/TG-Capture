// Included in Instrument. Only the message thread opens or sends to a MIDI port.
std::unique_ptr<MidiOutput> port;
std::vector<tg::Step> schedule;
std::vector<File> recorded;
std::vector<tg::Step> accepted;
var recipe;
int stepIndex=0,channelOut=1,sounding=-1;
enum Phase{inactive,waiting,holding,releasing,paused,testing,arming} phase=inactive; // arming is chords only
double due=0,watchdog=0;
File bankFolder;
String bankTitle;
bool pauseNext=false;
std::function<void(var)> liveDispatch;
int directRevision=-1,bankRevision=-1;
std::unique_ptr<MidiOutput> virtual12;
String midiRoute12;
bool direct=false;
// Chord capture. chordPlan is empty in Notes, and every chord branch below tests it.
std::unique_ptr<const tg::chord::Plan> chordPlan;
tg::BankSwap bankSwap;
tg::NoteQueue chordNotes;       // guarded by chordLock
MidiOutput* chordOut=nullptr;   // guarded by chordLock
CriticalSection chordLock;
StringArray chordNames;
int chordSkip=0,chordFrames=0;
double chordRate=0,nextPortCheck=0;
bool chordPortLost=false;
int previewKey=0,previewEnd=0,previewCount=1,chordPreviewVelocity=100;
double previewStep=0,previewAt=0;
bool previewExtended=false;
MidiOutput* output12(){return direct&&!port?virtual12.get():port.get();}
void startNote(int n,int velocity,int){
 sounding=n;
 if(auto* out=output12())out->sendMessageNow(MidiMessage::noteOn(channelOut,n,uint8(velocity)));
}
void noteOff(){
 if(auto* out=output12();out&&sounding>=0)out->sendMessageNow(MidiMessage::noteOff(channelOut,sounding));
 sounding=-1;
}
void autoEnd(String reason){
 noteOff();endChord();port.reset();
 if(direct&&phase!=testing&&liveDispatch)liveDispatch(JSON::parse("{\"op\":\"release\"}"));
 direct=false;
 if(phase!=testing&&phase!=inactive){
  const ScopedLock lock(getCallbackLock());rec.mode=tg::Recorder::idle;state=0;command=0;configure();
 }
 phase=inactive;set("autoBusy",false);status=reason;changed=true;
}
void scanPorts(){
 Array<var> ports;
 for(auto& d:MidiOutput::getAvailableDevices()){
  auto o=JSON::parse("{}");o.getDynamicObject()->setProperty("name",d.name);o.getDynamicObject()->setProperty("id",d.identifier);ports.add(o);
 }
 set("midiPorts",var(ports));changed=true;
}
// Opens the hardware, IAC or virtual output named in a. Shared by notes and chords.
bool openOutput(const var& a){
 const bool useLive=a["port"].toString()=="@live11";
 if(useLive){
  if(!liveDispatch||directRevision<0||hwIndex!=0){status="Apply a Live instrument and host audio return first";return false;}
  if(midiRoute12=="iac"){
   for(auto& d:MidiOutput::getAvailableDevices())
    if(d.name=="IAC Driver TG Capture"||d.name=="IAC Driver (TG Capture)")port=MidiOutput::openDevice(d.identifier);
   if(!port){status="Cannot open IAC Driver TG Capture";return false;}
  }else if(midiRoute12!="virtual"||!virtual12){status="Live MIDI source unavailable";return false;}
  bankRevision=directRevision;
 }else{
  port=MidiOutput::openDevice(a["port"].toString());if(!port){status="Cannot open MIDI output";return false;}
 }
 direct=useLive;return true;
}
void startBank(var a,bool test){
 changed=true;
 if(phase!=inactive||!capturePage||resample||state!=0||command!=0||model["zones"].size()||model["slices"].size()){status="Use idle Capture with external audio input";return;}
 std::vector<int> velocities;auto v=a["levels"];for(int i=0;i<v.size();i++)velocities.push_back(int(v[i]));
 schedule=tg::plan(int(a["low"]),int(a["high"]),int(a["step"]),velocities);
 bankTitle=File::createLegalFileName(a["title"].toString().trim()).substring(0,80);
 double hold=a["hold"],tail=a["tail"],gap=a["gap"];channelOut=a["channel"];
 if(schedule.empty()||channelOut<1||channelOut>16||bankTitle.isEmpty()||bankTitle=="."||bankTitle==".."||!(hold>=.1&&tail>=0&&hold+tail<=55&&gap>=0&&gap<=30)){status="Invalid Auto Sampler settings";return;}
 if(!test&&!(hwIndex>0?bool(hw.active):getTotalNumInputChannels()>0)){status="Select an active audio return";return;}
 if(!openOutput(a))return;
 recipe=a;stepIndex=0;pauseNext=false;accepted.clear();recorded.clear();
 due=Time::getMillisecondCounterHiRes();set("autoBusy",true);
 if(test){startNote(schedule[0].note,schedule[0].velocity,500);phase=testing;due+=500;status="Test note";return;}
 bankFolder=folder.getChildFile(bankTitle);
 if(bankFolder.createDirectory().failed()){autoEnd("Cannot create instrument folder");return;}
 phase=waiting;status="Starting Auto Sampler";
}
// One zone row, with the recipe's trim, loop and level choices.
var mappedRow(int slot,const File& file,const tg::Step& q,const tg::Sample& s,float groupPeak,double hold,double tail)const{
 auto row=JSON::parse(R"({"ready":true})");auto* d=row.getDynamicObject();
 d->setProperty("slot",slot);d->setProperty("low",q.low);d->setProperty("high",q.high);d->setProperty("root",q.note);
 d->setProperty("vlo",q.vlo);d->setProperty("vhi",q.vhi);d->setProperty("frames",s.size());d->setProperty("rate",s.rate);
 d->setProperty("name",file.getFileName());d->setProperty("path",file.getFullPathName());
 int first=0,last=s.size();if(bool(recipe["trim"])){
  auto quiet=[&](int n){return jmax(std::abs(s.left[n]),std::abs(s.right[n]))<.0005f;};
  while(first<last-4&&quiet(first))++first;while(last>first+4&&quiet(last-1))--last;
 }
 d->setProperty("trimA",double(first)/s.size());d->setProperty("trimB",double(last)/s.size());
 d->setProperty("localLoop",bool(recipe["loop"])?1:0);d->setProperty("braceA",.35);d->setProperty("braceB",jlimit(.4,.95,hold/(hold+tail)));
 d->setProperty("xf",10.);d->setProperty("localNorm",int(recipe["norm"])==1);
 if(int(recipe["norm"])==2)d->setProperty("level",Decibels::gainToDecibels(.966051f/jmax(.0001f,groupPeak)));
 return row;
}
void commitBank(){
 if(recorded.empty()){autoEnd("No samples accepted");return;}
 std::vector<tg::Sample> data(recorded.size());Array<var> zones;float groupPeak=0;
 for(size_t i=0;i<data.size();++i){
  auto& s=data[i];if(!readZone(recorded[i],s)){autoEnd("Cannot reopen recorded sample. Files kept.");return;}
  groupPeak=jmax(groupPeak,.966051f/s.gain);
 }
 for(size_t i=0;i<data.size();++i){
  zones.add(mappedRow(int(i),recorded[i],accepted[i],data[i],groupPeak,recipe["hold"],recipe["tail"]));
 }
 autoEnd("Auto Sampler complete");const ScopedLock lock(getCallbackLock());engine.reset();
 for(size_t i=0;i<data.size();++i)engine.zones[i]=std::move(data[i]);
 set("zones",var(zones));set("zoneOn",true);set("sliceOn",false);set("editorTab","map");set("instrumentMode","map");set("zoneSelected",0);configure();changed=redraw=true;
}
void autoControl(String action){
 if(phase==inactive)return;
 if(action=="cancel"){autoEnd("Cancelled. Completed WAVs retained.");return;}
 if(phase==testing)return;
 if(action=="pause"){pauseNext=!pauseNext;status=pauseNext?"Pausing after take":"Continuing";changed=true;return;}
 if(phase!=paused)return;
 if(chordPlan&&!reconnectChord())return;
 if(action=="skip"){++stepIndex;if(chordPlan)bankSwap.skip();}
 pauseNext=false;phase=waiting;due=0;
}
void autoTick(){
 auto now=Time::getMillisecondCounterHiRes();
 if(direct){
  if(directRevision!=bankRevision){
   autoEnd("Live route lost or rejected. Check Monitor In and Apply again.");return;
  }

 }
 if(chordPlan&&!chordStillPossible(now))return;
 if(phase==testing&&chordPlan){
  bool finished;{const ScopedLock lock(chordLock);finished=chordNotes.finished();}
  if(!finished&&now>=due){serviceChord();return;} // covers a starved clock thread
  if(previewKey+1<previewEnd){if(finished&&now>=previewAt){releaseChord();++previewKey;playPreview();}}
  else if(finished)autoEnd("Preview finished");
  return;
 }
 if(phase==testing){if(now>=due)autoEnd("Test note finished");return;}
 if(phase==paused)return;
 if(phase==waiting){
  if(now<due)return;
  if(stepIndex>=int(schedule.size())){if(chordPlan)commitChords();else commitBank();return;}
  if(pauseNext){phase=paused;status="Paused. Resume with Retry";changed=true;return;}
  if(chordPlan){armChord(now);return;}
  auto q=schedule[stepIndex];
  {const ScopedLock lock(getCallbackLock());
   if(rec.l.empty()||rec.mode!=tg::Recorder::idle){autoEnd("Audio engine unavailable");return;}
   rec.maximum=int(rec.l.size());rec.pre=0;rec.begin(false);
  }
  startNote(q.note,q.velocity,roundToInt(1000*double(recipe["hold"])));
  phase=holding;due=now+1000*double(recipe["hold"]);watchdog=due+1000*double(recipe["tail"])+2000;
  status="Recording "+String(stepIndex+1)+" / "+String(int(schedule.size()))+"  "+MidiMessage::getMidiNoteName(q.note,true,true,3)+" v"+String(q.velocity);changed=true;return;
 }
 if(chordPlan){if(!chordTick())return;}
 else{
 if(now>watchdog){autoEnd("Audio timeout. Check return routing");return;}
 if(phase==holding&&now>=due){noteOff();phase=releasing;due=now+1000*double(recipe["tail"]);if(direct)return;}
 if(phase!=releasing||now<due)return;
 }
 int n,offset,total;double sr;
 {const ScopedLock lock(getCallbackLock());if(rec.length<4)return;if(!chordPlan||rec.mode!=tg::Recorder::ready)rec.stop();total=n=rec.length;offset=rec.first;sr=engine.sr;
  if(chordPlan){offset=(offset+chordSkip)%int(rec.l.size());n=chordFrames;}}
 AudioBuffer<float> b(2,n);
 {const ScopedLock lock(getCallbackLock());
  if(rec.mode!=tg::Recorder::ready||sr!=engine.sr||total!=rec.length){if(chordPlan)pauseChord("Audio was interrupted");else autoEnd("Audio format changed");return;}
  int a=jmin(n,int(rec.l.size())-offset);
  for(int c=0;c<2;++c){auto& x=c?rec.r:rec.l;b.copyFrom(c,0,x.data()+offset,a);if(n>a)b.copyFrom(c,a,x.data(),n-a);}
  rec.mode=tg::Recorder::idle;state=0;
 }
 float peak=b.getMagnitude(0,n);
 if(peak<.0001f||peak>=1.f){phase=paused;status=peak<.0001f?"Silence. Retry or skip":"Clipping. Retry or skip";changed=true;return;}
 if(chordPlan){
  File file;
  if(!writeChordTake(b,sr,file)){autoEnd("WAV write failed. Current instrument and previous files kept");return;}
  if(bankSwap.accept(file.getFullPathName().toStdString(),n,sr)!=tg::BankSwap::Result::ok){autoEnd("Take rejected. Current instrument and previous files kept");return;}
  remember(file);++stepIndex;due=Time::getMillisecondCounterHiRes()+1000*double(recipe["gap"]);phase=waiting;changed=true;return;
 }
 auto q=schedule[stepIndex];auto dest=bankFolder.getNonexistentChildFile(bankTitle+" "+MidiMessage::getMidiNoteName(q.note,true,true,3)+" V"+String(q.velocity).paddedLeft('0',3),".wav",false);
 bool ok=false;
 {std::unique_ptr<OutputStream> stream=dest.createOutputStream();if(stream){WavAudioFormat wav;auto writer=wav.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(sr).withNumChannels(2).withBitsPerSample(24));ok=writer&&writer->writeFromAudioSampleBuffer(b,0,n);}}
 if(!ok){autoEnd("WAV write failed. Previous files retained");return;}
 recorded.push_back(dest);accepted.push_back(q);remember(dest);++stepIndex;
 due=Time::getMillisecondCounterHiRes()+1000*double(recipe["gap"]);phase=waiting;changed=true;
}
