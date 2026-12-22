// Included in Instrument after AutoSampler.h. The opt-in chord path of the existing sampler.
// The message thread runs the takes. ChordClock only sends notes that are already queued.
struct ChordClock:HighResolutionTimer {
 Instrument& p;
 explicit ChordClock(Instrument& i):p(i){}
 ~ChordClock()override{stopTimer();}
 void hiResTimerCallback()override{p.serviceChord();}
};
ChordClock chordClock{*this};
bool sendChordNote(int n,int velocity){
 if(!chordOut)return false;
 chordOut->sendMessageNow(velocity?MidiMessage::noteOn(channelOut,n,uint8(velocity)):MidiMessage::noteOff(channelOut,n));return true;
}
void serviceChord(){
 const ScopedLock lock(chordLock);
 chordNotes.service([]{return Time::getMillisecondCounterHiRes();},[this](int n,int v){return sendChordNote(n,v);});
}
// begin is the one time reference for this chord. The queue schedules from it and also decides when the chord is over.
bool playChord(const tg::chord::Key& k,int velocity,double holdMs,double begin){
 {const ScopedLock lock(chordLock);
  chordOut=output12();
  if(!chordOut||!chordNotes.start(k.notes,velocity,k.strumMs,holdMs,begin,k.late,k.soft))return false;
  due=chordNotes.end();
 }
 serviceChord();chordClock.startTimer(1);return true;
}
// Stops the clock first, so no note-on can follow the note-offs.
void releaseChord(){
 chordClock.stopTimer();
 const ScopedLock lock(chordLock);
 chordNotes.release([this](int n,int v){return sendChordNote(n,v);});chordOut=nullptr;
}
void endChord(){
 if(!chordPlan)return;
 releaseChord();bankSwap.abandon();chordPlan.reset();chordPortLost=false;
}

// Strict, so a malformed request is refused rather than read as zero.
static bool readInt(const var& o,const char* key,int& out){
 if(!o.hasProperty(key))return true;
 const var v=o[key];if(!(v.isInt()||v.isInt64()||v.isDouble()))return false;
 const double x=v;if(!(x>=-1.e9&&x<=1.e9)||x!=std::floor(x))return false;
 out=int(x);return true;
}
static bool readDouble(const var& o,const char* key,double& out){
 if(!o.hasProperty(key))return true;
 const var v=o[key];if(!(v.isInt()||v.isInt64()||v.isDouble()))return false;
 out=double(v);return true;
}
static bool readInts(const var& v,int most,std::vector<int>& out){
 out.clear();if(!v.isArray()||v.size()>most)return false;
 for(int i=0;i<v.size();++i){auto o=JSON::parse("{}");o.getDynamicObject()->setProperty("x",v[i]);int n=0;if(!readInt(o,"x",n))return false;out.push_back(n);}
 return true;
}
static bool readChords(const var& a,std::vector<tg::chord::Row>& rows,tg::chord::Settings& s){
 const auto c=a["chord"];const auto list=c["rows"];
 if(!c.isObject()||!list.isArray()||list.size()>tg::chord::maxRows)return false;
 for(int i=0;i<list.size();++i){
  const auto q=list[i];tg::chord::Row r;
  if(!q.isObject()||!q.hasProperty("root")||!readInts(q["notes"],tg::chord::maxNotes,r.notes))return false;
  r.name=q["name"].toString().toStdString();r.type=q["type"].toString().toStdString();
  if(!(readInt(q,"root",r.root)&&readInt(q,"bass",r.bass)&&readInt(q,"inversion",r.inversion)
   &&readDouble(q,"hold",r.hold)&&readDouble(q,"tail",r.tail)&&readDouble(q,"strum",r.strumMs)))return false;
  if((q.hasProperty("late")&&!readInts(q["late"],tg::chord::maxNotes,r.late))||(q.hasProperty("soft")&&!readInts(q["soft"],tg::chord::maxNotes,r.soft)))return false;
  rows.push_back(std::move(r));
 }
 int direction=0,mapping=0;
 if(!(readInt(c,"transpose",s.transpose)&&readInt(c,"startOctave",s.startOctave)&&readInt(c,"passes",s.passes)&&readInt(c,"interval",s.interval)
  &&readInt(c,"recordPitch",s.recordPitch)&&readInt(c,"firstTrigger",s.firstTrigger)&&readInt(c,"low",s.low)&&readInt(c,"high",s.high)&&readInt(c,"step",s.step)
  &&readInt(c,"polyphony",s.sourcePolyphony)&&readInt(c,"direction",direction)&&readInt(c,"mapping",mapping)&&readDouble(a,"gap",s.gap)))return false;
 s.direction=tg::chord::Direction(direction);s.mapping=tg::chord::Mapping(mapping);s.compensate=c["compensate"];
 if(c.hasProperty("overrides")&&!readInts(c["overrides"],tg::chord::maxRows*tg::chord::maxPasses,s.overrides))return false;
 return readInts(a["levels"],tg::chord::maxLayers,s.levels);
}

// What the editor shows: the key map, the estimate and any problem, straight from the planner that will run.
var chordPlanInfo(const var& a)const{
 auto out=JSON::parse(R"({"ok":false,"keys":[],"warnings":[]})");auto* o=out.getDynamicObject();
 auto issue=[](const tg::chord::Issue& e){auto v=JSON::parse("{}");auto* d=v.getDynamicObject();d->setProperty("message",String(e.message));d->setProperty("pass",e.pass);d->setProperty("row",e.row);d->setProperty("note",e.note);d->setProperty("fitPasses",e.fitPasses);return v;};
 std::vector<tg::chord::Row> rows;tg::chord::Settings s;
 if(!readChords(a,rows,s)){o->setProperty("error",issue({tg::chord::Code::setting,-1,-1,-1,-1,0,"Check the chord settings."}));return out;}
 s.sampleRate=engine.sr;s.freeBytes=freeForTakes();
 const auto p=tg::chord::make(rows,s);
 if(!p.ok()){o->setProperty("error",issue(p.error));return out;}
 Array<var> keys,warnings;
 for(auto& k:p.keys){
  auto v=JSON::parse("{}");auto* d=v.getDynamicObject();Array<var> notes;for(int n:k.notes)notes.add(n);
  d->setProperty("pass",k.pass);d->setProperty("row",k.row);d->setProperty("trigger",k.trigger);d->setProperty("low",k.low);d->setProperty("high",k.high);
  d->setProperty("offset",k.sourceOffset);d->setProperty("root",k.sourceRoot);d->setProperty("notes",notes);keys.add(v);
 }
 for(auto& w:p.warnings)warnings.add(issue(w));
 o->setProperty("ok",true);o->setProperty("keys",keys);o->setProperty("warnings",warnings);o->setProperty("takes",p.stats.takes);
 o->setProperty("seconds",p.stats.seconds);o->setProperty("mib",double(p.stats.wavBytes)/1048576);o->setProperty("memory",double(p.stats.memoryBytes)/1048576);
 return out;
}
// Where the run is, for the editor. Never saved.
var chordStatus()const{
 auto out=JSON::parse(R"({"mode":"idle"})");if(!chordPlan)return out;
 auto* o=out.getDynamicObject();const int takes=int(chordPlan->takes.size());
 const int key=phase==testing?previewKey:stepIndex<takes?chordPlan->takes[size_t(stepIndex)].key:-1;
 o->setProperty("mode",phase==testing?"preview":phase==paused?"paused":"recording");o->setProperty("take",jmin(stepIndex,takes));o->setProperty("takes",takes);o->setProperty("key",key);
 o->setProperty("pausing",pauseNext&&phase!=paused);
 if(phase==testing){o->setProperty("step",previewStep);o->setProperty("extended",previewExtended);}
 if(phase!=testing&&key>=0)o->setProperty("velocity",schedule[size_t(stepIndex)].velocity);
 return out;
}
static constexpr double previewLastNoteMs=100; // the last note of a strum is held at least this long, so it can be heard
bool instrumentLoaded()const{return model["zones"].size()>0||model["slices"].size()>0||engine.wave.size()>0||model["path"].toString().isNotEmpty();}
int64 freeForTakes()const{
 auto dir=folder;while(!dir.exists()&&dir.getParentDirectory()!=dir)dir=dir.getParentDirectory(); // a missing folder reports no space
 return jmax(int64(0),dir.getBytesFreeOnVolume()-int64(64*1048576));
}
// One chord of a preview, with the strum and any Humanise exactly as they will be recorded. The sequence keeps its own beat, so one late step does not delay the rest.
double previewGap()const{return previewCount>1?20:0;} // one editor timer step, so a chord that starts late still ends before the next
bool playPreview(){
 const auto& k=chordPlan->keys[size_t(previewKey)];
 const double now=Time::getMillisecondCounterHiRes(),hold=previewStep-previewGap();
 if(now-previewAt>previewStep)previewAt=now;
 previewAt+=previewStep;changed=true;
 if(playChord(k,chordPreviewVelocity,hold,now))return true;
 autoEnd("Cannot play chord");return false;
}
// a uses the same fields as startBank, plus chord, and replace when an instrument is already loaded.
void startChordBank(var a,bool test){
 changed=true;
 if(phase!=inactive||!capturePage||resample||state!=0||command!=0){status="Use idle Capture with external audio input";return;}
 std::vector<tg::chord::Row> rows;tg::chord::Settings s;
 if(!readChords(a,rows,s)){status="Invalid chord settings";return;}
 s.sampleRate=engine.sr;s.freeBytes=freeForTakes();
 auto next=std::make_unique<tg::chord::Plan>(tg::chord::make(rows,s));
 if(!next->ok()){status=String(next->error.message);return;}
 int channel=0;
 bankTitle=File::createLegalFileName(a["title"].toString().trim()).substring(0,80);
 if(!readInt(a,"channel",channel)||channel<1||channel>16||bankTitle.isEmpty()||bankTitle=="."||bankTitle==".."){status="Invalid Auto Sampler settings";return;}
 if(!test&&instrumentLoaded()&&!bool(a["replace"])){status="Confirm replacing the current instrument first";return;}
 if(!test&&!(hwIndex>0?bool(hw.active):getTotalNumInputChannels()>0)){status="Select an active audio return";return;}
 previewKey=0;previewEnd=1;previewStep=500;int previewVelocity=next->layers.back().velocity;
 if(const auto v=a["preview"];test&&v.isObject()){
  int count=1;
  if(!(readInt(v,"from",previewKey)&&readInt(v,"count",count)&&readInt(v,"velocity",previewVelocity)&&readDouble(v,"step",previewStep))
   ||previewKey<0||count<1||previewKey>=int(next->keys.size())||count>int(next->keys.size())-previewKey||previewVelocity<1||previewVelocity>127||!(previewStep>=100&&previewStep<=55000)){status="Invalid preview";return;}
  previewEnd=previewKey+count;
 }
 // A strum is never shortened to fit the beat. The beat grows instead, evenly for the whole preview, and the status says so.
 previewCount=previewEnd-previewKey;double needed=0;
 for(int i=previewKey;i<previewEnd;++i)needed=jmax(needed,next->keys[size_t(i)].lastOnset()+previewLastNoteMs);
 needed=std::ceil(needed+previewGap());previewExtended=test&&needed>previewStep;if(previewExtended)previewStep=needed;
 if(!openOutput(a))return;
 channelOut=channel;chordPreviewVelocity=previewVelocity;recipe=a;stepIndex=0;pauseNext=false;accepted.clear();recorded.clear();schedule.clear();
 chordNames.clear();for(auto& r:rows)chordNames.add(String::fromUTF8(r.name.c_str()).retainCharacters(chordFileCharacters()).replaceCharacter('/','-').substring(0,24).trim());
 // The normal schedule carries the mapping, with note as the trigger. The plan carries what to send.
 for(auto& t:next->takes){auto& k=next->keys[size_t(t.key)];auto& v=next->layers[size_t(t.layer)];schedule.push_back({k.trigger,v.velocity,k.low,k.high,v.vlo,v.vhi});}
 chordPlan=std::move(next);due=nextPortCheck=Time::getMillisecondCounterHiRes();set("autoBusy",true);
 if(test){
  phase=testing;previewAt=due;
  if(playPreview())status=previewExtended?"Preview lengthened to "+String(previewStep/1000,2)+" s per chord, so strums play as recorded":String("Preview");
  return;
 }
 phase=waiting;status="Starting chord sampler";
 bankFolder=folder.getChildFile(bankTitle);
 if(bankFolder.createDirectory().failed()){autoEnd("Cannot create instrument folder");return;}
 if(bankSwap.begin(int(schedule.size()),instrumentChanges.load(),instrumentLoaded(),bool(a["replace"]))!=tg::BankSwap::Result::ok)autoEnd("Cannot start chord sampler");
}
static String chordFileCharacters(){return "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 #+-()/.";}
String chordTakeName()const{
 auto& k=chordPlan->keys[size_t(chordPlan->takes[size_t(stepIndex)].key)];auto& q=schedule[size_t(stepIndex)];
 auto name=chordNames[k.row];
 return "P"+String(k.pass+1)+" "+String(k.row+1).paddedLeft('0',2)+(name.isEmpty()?"":" "+name)+" "+MidiMessage::getMidiNoteName(q.note,true,true,3)+" V"+String(q.velocity).paddedLeft('0',3);
}
const tg::chord::Key& chordKey()const{return chordPlan->keys[size_t(chordPlan->takes[size_t(stepIndex)].key)];}
void pauseChord(const String& reason){
 releaseChord();
 {const ScopedLock lock(getCallbackLock());rec.mode=tg::Recorder::idle;state=0;}
 phase=paused;status=reason+". Retry or skip";changed=true;
}
bool portPresent()const{
 if(!port)return true; // the virtual Live port belongs to the plug-in
 for(auto& d:MidiOutput::getAvailableDevices())if(d.identifier==port->getIdentifier())return true;
 return false;
}
void loseChordPort(){pauseChord("MIDI output disconnected. Reconnect it");port.reset();chordPortLost=true;}
// False when the run has ended or just paused. Runs on every tick, including while paused.
bool chordStillPossible(double now){
 if(phase!=testing&&instrumentChanges.load()!=bankSwap.generation()){autoEnd("Another instrument was loaded. Chord sampling stopped");return false;}
 if(hwIndex>0&&phase!=testing&&!hw.active){autoEnd("Audio input disconnected. Current instrument kept");return false;}
 if(port&&now>=nextPortCheck){
  nextPortCheck=now+250;
  if(!portPresent()){
   if(phase==testing)autoEnd("MIDI output disconnected");else loseChordPort();
   return false;
  }
 }
 return true;
}
// After a disconnection, reopen the port and repeat the note-offs that could not arrive.
bool reconnectChord(){
 if(!chordPortLost)return true;
 changed=true;
 if(!openOutput(recipe)){status="MIDI output still disconnected. Reconnect it, then retry or skip";return false;}
 chordPortLost=false;nextPortCheck=0;
 if(auto* out=output12();out&&stepIndex<int(schedule.size()))for(int n:chordKey().notes)out->sendMessageNow(MidiMessage::noteOff(channelOut,n));
 return true;
}
void armChord(double now){
 bool ready;
 {const ScopedLock lock(getCallbackLock());
  ready=!rec.l.empty()&&rec.mode==tg::Recorder::idle;
  if(ready){rec.maximum=int(rec.l.size());rec.pre=0;rec.begin(false);}
 }
 if(!ready){autoEnd("Audio engine unavailable");return;}
 phase=arming;watchdog=now+2000;
 const auto& k=chordKey();const auto& q=schedule[size_t(stepIndex)];
 status="Recording "+String(stepIndex+1)+" of "+String(int(schedule.size()))+": "+(chordNames[k.row].isEmpty()?String("chord ")+String(k.row+1):chordNames[k.row])+", pass "+String(k.pass+1)+", velocity "+String(q.velocity);changed=true;
}
// Audio is already being recorded before the first note-on. The silence before it is left out of the take.
void beginChord(){
 double begin,rate;
 {const ScopedLock lock(getCallbackLock());
  if(rec.mode==tg::Recorder::manual&&rec.length==0)return;
  // Read together, so frame chordSkip of the recording is time begin for the notes, the tail and the length check.
  begin=Time::getMillisecondCounterHiRes();chordSkip=rec.length;rate=engine.sr;
 }
 auto& k=chordKey();
 chordFrames=int(std::llround((k.hold+k.tail)*rate));chordRate=rate;phase=holding;
 if(!playChord(k,schedule[size_t(stepIndex)].velocity,1000*k.hold,begin)){pauseChord("The chord could not be sent");return;}
 watchdog=due+1000*k.tail+2000;
}
// Returns true when the take is complete and ready to save. Anything less waits, or pauses for retry or skip.
bool chordTick(){
 bool interrupted;
 {const ScopedLock lock(getCallbackLock());interrupted=rec.mode==tg::Recorder::idle||(phase!=arming&&engine.sr!=chordRate);}
 if(interrupted){pauseChord("Audio was interrupted");return false;}
 if(phase==arming){beginChord();if(phase!=arming)return false;}
 else if(phase==holding){
  bool finished=false,complete=false;
  auto look=[&]{const ScopedLock lock(chordLock);finished=chordNotes.finished();complete=chordNotes.complete();};
  look();
  if(!finished&&Time::getMillisecondCounterHiRes()>=due){serviceChord();look();} // covers a starved clock thread
  if(!finished)return false;
  releaseChord();
  if(!portPresent()){loseChordPort();return false;} // the port may have gone since the last regular check
  if(!complete){pauseChord("MIDI timing was interrupted");return false;}
  phase=releasing;
 }
 double now,recorded;bool enough,full;
 {const ScopedLock lock(getCallbackLock());
  now=Time::getMillisecondCounterHiRes();enough=rec.length-chordSkip>=chordFrames;full=rec.mode==tg::Recorder::ready;
  recorded=1000*(rec.length-chordSkip)/jmax(1.,chordRate);
 }
 if(phase==releasing&&enough){
  // Enough frames, but too much time has passed for them: the host stopped sending audio for a while.
  if(!full&&now-chordNotes.begin()-recorded>audioGapLimitMs){pauseChord("Audio was interrupted");return false;}
  return true;
 }
 if(now>watchdog)pauseChord("Audio stopped arriving. Check return routing");
 return false;
}
static constexpr double audioGapLimitMs=250; // well above the largest usual audio block
// Written under a temporary name and read back, so a half-written file never looks like a finished take.
bool writeChordTake(const AudioBuffer<float>& b,double sr,File& dest){
 dest=bankFolder.getNonexistentChildFile(bankTitle+" "+chordTakeName(),".wav",false);
 auto part=bankFolder.getNonexistentChildFile(dest.getFileNameWithoutExtension(),".part",false);
 WavAudioFormat wav;bool ok=false;
 if(std::unique_ptr<OutputStream> stream=part.createOutputStream()){
  auto writer=wav.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(sr).withNumChannels(2).withBitsPerSample(24));
  ok=writer&&writer->writeFromAudioSampleBuffer(b,0,b.getNumSamples());
 }
 if(ok){
  auto in=part.createInputStream();
  std::unique_ptr<AudioFormatReader> reader(in?wav.createReaderFor(in.release(),true):nullptr);
  ok=reader&&reader->lengthInSamples==b.getNumSamples()&&part.getSize()>=int64(b.getNumSamples())*6;
 }
 if(ok)ok=!dest.exists()&&part.moveFileTo(dest);
 if(!ok)part.deleteFile(); // only the unfinished file created just above
 return ok;
}

struct ChordBank {
 std::array<tg::Sample,384> zones;tg::Sample wave,original;std::vector<tg::Sample> undo,redo;
 File source,processed;var model;Array<var> redoOps;
};
void commitChords(){
 using Result=tg::BankSwap::Result;
 const auto result=bankSwap.commit<ChordBank>(instrumentChanges.load(),
  [this](const tg::StagedTake& t,tg::Sample& s){return readZone(File(String::fromUTF8(t.file.c_str())),s);},
  [this](std::vector<tg::LoadedTake>&& takes,ChordBank& bank){
   Array<var> rows;float groupPeak=0;for(auto& t:takes)groupPeak=jmax(groupPeak,.966051f/t.sample.gain);
   for(size_t i=0;i<takes.size();++i){
    auto& t=takes[i];auto& k=chordPlan->keys[size_t(chordPlan->takes[size_t(t.source.index)].key)];
    auto row=mappedRow(int(i),File(String::fromUTF8(t.source.file.c_str())),schedule[size_t(t.source.index)],t.sample,groupPeak,k.hold,k.tail);
    if(k.playbackPitch)row.getDynamicObject()->setProperty("pitch",k.playbackPitch);
    rows.add(row);bank.zones[i]=std::move(t.sample);
   }
   {const ScopedLock lock(getCallbackLock());bank.model=model.clone();}
   blankModel(bank.model,"map");auto* m=bank.model.getDynamicObject();
   m->setProperty("zones",var(rows));m->setProperty("zoneOn",true);m->setProperty("autoBusy",false);
   return true;
  },
  // Swaps only. Until configure() runs below, the engine has no regions and stays silent.
  [this](ChordBank& bank,uint64_t expected)noexcept{
   const ScopedLock lock(getCallbackLock());
   if(instrumentChanges.load()!=expected)return false;
   engine.reset();engine.nr=0;engine.mappingActive=true;
   std::swap(engine.zones,bank.zones);std::swap(engine.wave,bank.wave);std::swap(originalMain,bank.original);
   std::swap(undo,bank.undo);std::swap(redo,bank.redo);redoOps.swapWith(bank.redoOps);
   std::swap(source,bank.source);std::swap(processed,bank.processed);model.swapWith(bank.model);
   beforeAB=true;++instrumentChanges;++revision;return true;
  });
 const char* reason="Chord bank complete";
 switch(result){
  case Result::ok:break;
  case Result::nothingRecorded:reason="No samples accepted. Current instrument kept";break;
  case Result::instrumentChanged:reason="Another instrument was loaded. Chord bank not installed";break;
  case Result::outOfMemory:reason="Not enough memory for the new bank. Current instrument and WAVs kept";break;
  case Result::unreadable:case Result::mismatch:case Result::damaged:reason="A recorded WAV failed its check. Current instrument and WAVs kept";break;
  default:reason="Could not build the chord bank. Current instrument and WAVs kept";break;
 }
 autoEnd(reason); // also reconfigures the engine from the model now in place
 redraw=true;
}
