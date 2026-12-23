#if JUCE_MAC
void tgReturnToLive(void*);
#endif
struct AlloyEditor: AudioProcessorEditor, private Timer {
 Instrument& p;
 struct View:WebBrowserComponent {
  using WebBrowserComponent::WebBrowserComponent;
  bool pageAboutToLoad(const String& url)override{return url.startsWith(getResourceProviderRoot())||url=="about:blank";}
 };
 std::unique_ptr<FileChooser> chooser;
 bool ready=false;
 static constexpr int baseWidth=1220, baseHeight=872, baseFooter=22;
 View browser;
 #include "LiveLink.h"
 using Web=WebBrowserComponent;
 AlloyEditor(Instrument& i):AudioProcessorEditor(i),p(i),browser(Web::Options{}.withNativeIntegrationEnabled().withKeepPageLoadedWhenBrowserIsHidden()
 .withEventListener("tg",[this](var v){handle(v);})
 .withResourceProvider([](const String& path)->std::optional<Web::Resource>{
   if(path!="/")return {};
   // The chord library is a separate file, so that it can be read and reviewed on its own. It joins the page here.
   const std::string_view page(BinaryData::Alloy_html,size_t(BinaryData::Alloy_htmlSize)),bank(BinaryData::ChordBank_txt,size_t(BinaryData::ChordBank_txtSize)),mark("<!--CHORDBANK-->");
   std::vector<std::byte> out;out.reserve(page.size()+bank.size());
   auto add=[&out](std::string_view text){auto* data=reinterpret_cast<const std::byte*>(text.data());out.insert(out.end(),data,data+text.size());};
   if(const auto at=page.find(mark);at==page.npos)add(page);else{add(page.substr(0,at));add(bank);add(page.substr(at+mark.size()));}
   return Web::Resource{std::move(out),"text/html"};
 })){
  p.liveDispatch=[this](var q){liveSend(q);};
  setResizable(true,true);
  setResizeLimits(baseWidth*75/100,baseHeight*75/100,baseWidth*150/100,baseHeight*150/100);
  if(auto* limiter=getConstrainer())limiter->setFixedAspectRatio(double(baseWidth)/baseHeight);
  const int saved=int(p.model["uiScale"]);
  resizeToPercent(saved>=75&&saved<=150?saved:100);
  addAndMakeVisible(browser);browser.goToURL(Web::getResourceProviderRoot());startTimerHz(24);
 }
 void resizeToPercent(int percent){
  if(percent<75||percent>150)return;
  setSize(roundToInt(baseWidth*percent/100.0),roundToInt(baseHeight*percent/100.0));
 }
 void paint(Graphics& g)override{g.fillAll(Colour(0xff1b1d1a));}
 void resized()override{
  // A native WKWebView can cover JUCE's corner control. Keep its complete hit area outside the web view.
  auto area=getLocalBounds();area.removeFromBottom(jmin(area.getHeight(),jmax(22,roundToInt(baseFooter*getWidth()/double(baseWidth)))));
  browser.setBounds(area);
  if(ready){const ScopedLock lock(p.getCallbackLock());p.set("uiScale",jlimit(75,150,roundToInt(getWidth()*100.0/baseWidth)));}
 }
 MemoryOutputStream drop; String importName;
 int last=-1,clock=0;
 int pageStamp=0; // the latest numbered change from the page. Snapshots return it, so the page can tell when one is out of date.
 ~AlloyEditor()override{
  stopTimer();p.learnQueue.enabled=false;if(p.phase!=Instrument::inactive)p.autoEnd("Auto Sampler stopped when editor closed");release12();p.liveDispatch=nullptr;p.directRevision=-1;ready=false;chooser.reset();
  const ScopedLock lock(p.getCallbackLock());
  for(auto& voice:p.engine.voices)if(voice.channel>=17)voice={};
 }
 static var strings(StringArray a){Array<var> v;for(auto& s:a)v.add(s);return v;}
 void handle(var v){
  if(!v.isArray()||v.size()==0||!v[0].isString())return;
  String k=v[0].toString();var a=argument(v,1);String name=a.toString();
  if(k=="init")pageStamp=0;
  if(k=="cfg"||k=="clearBank"){pageStamp=jmax(pageStamp,int(argument(v,k=="cfg"?2:3)));p.changed=true;}
  if(k=="liveRoute10"){if(a["op"].toString()=="release"&&p.phase==Instrument::inactive){release12();return;}if(p.phase==Instrument::inactive&&(p.state==0||p.state==tg::Recorder::ready)&&!bool(p.model["rollActive"])&&!bool(p.model["rollJob"]))liveSend(a);return;}
  if(k=="liveFocus9"){
   #if JUCE_MAC
   if(isShowing())if(auto* peer=getPeer())tgReturnToLive(peer->getNativeHandle());
   #endif
   return;
  }
  if((k=="init"||k=="routingrefresh")&&p.phase==Instrument::inactive){
   p.refreshPresetFolder();p.scanPorts();
   ready=true;p.hw.scan();if(p.hw.channels.isEmpty())p.hw.choose(0,0,p.engine.sr);p.changed=p.redraw=true;return;
  }
  if(k=="presetfolder"&&p.phase==Instrument::inactive){
   auto change=[this](File dir){
    p.status=p.rememberPresetFolder(dir)?"Preset folder updated":"Could not save preset folder";
    p.changed=true;
   };
   if(name=="default"){change(p.defaultPresets());return;}
   chooser=std::make_unique<FileChooser>("Choose preset folder",p.presetRoot.isDirectory()?p.presetRoot:p.home);
   chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectDirectories,
    [change](const FileChooser& c){auto dir=c.getResult();if(dir.isDirectory())change(dir);});
   return;
  }
  if(k=="presetrefresh"){p.refreshPresetFolder();p.changed=true;return;}
  if(k=="instrument"&&p.phase==Instrument::inactive){
   if(p.presetRoot==p.defaultPresets())p.presetRoot.createDirectory();
   if(!p.presetRoot.isDirectory()){
    p.status="Preset folder unavailable. Choose another in Presets.";p.changed=true;return;
   }
   bool writing=name!="open",linked=name=="linked";auto next=argument(v,2).toString();
   chooser=std::make_unique<FileChooser>(writing?"Save instrument":"Open instrument",writing?p.presetRoot.getChildFile("Instrument.tgcap"):p.presetRoot,"*.tgcap");
   int flags=writing?(FileBrowserComponent::saveMode|FileBrowserComponent::warnAboutOverwriting):(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles);
   chooser->launchAsync(flags,[this,writing,linked,next](const FileChooser& c){
    auto f=c.getResult();if(f==File())return;
    if(writing&&!f.hasFileExtension("tgcap")){f=f.withFileExtension("tgcap");if(f.exists()){p.status="Choose a new .tgcap filename";p.changed=true;return;}}
    bool ok=p.instrumentFile(f,writing,linked);
    if(!ok)p.status="Instrument failed. Check files, available memory and disk space.";
    else if(writing)p.status="Saved "+f.getFileName();
    p.changed=true;
    if(ok)emit("instrumentDone",writing?next:"open-"+p.model["editorTab"].toString());
   });return;
  }
  if((k=="uiimport"||k=="dropcandidate"||k=="dropbegin"||k=="newtake")&&(p.model["slices"].size()||p.model["zones"].size())){
   const bool keyDrop=(k=="dropcandidate"&&int(argument(v,2))>=0)||(k=="dropbegin"&&v.size()>4&&int(v[4])>=0);
   if(!keyDrop||p.model["slices"].size()){p.status="Switch to Capture or Playback before replacing the sample";p.changed=true;drop.reset();importName.clear();return;}
  }
  if(k=="chordPlan"){auto info=p.chordPlanInfo(a);info.getDynamicObject()->setProperty("seq",argument(v,2));emit("chordPlan",info);return;}
  if(k=="chordPreview"){if(p.phase==Instrument::testing&&p.chordPlan)p.autoEnd("Preview finished");p.startChordBank(a,true);return;}
  if(k=="chordRun"){p.startChordBank(a,false);return;}
  if(k=="chordLearn"){p.learnQueue.enabled=false;p.learnQueue.drain();p.learner.clear();p.learnQueue.enabled=bool(a);emitLearn();return;}
  if(k=="chordLibrary"){emit("chordLibrary",p.chordLibrary());return;}
  if(k=="autoRun"||k=="autoTest"){p.startBank(a,k=="autoTest");return;}
  if(k=="autoControl"){p.autoControl(name);return;}
  if(p.phase!=Instrument::inactive){if(k=="panic"||k=="stop")p.autoControl("cancel");return;}
  if(k=="regionPeaks"||k=="regionListen"||k=="regionStop"||k=="clearBank"){
   Array<var> points;
   {
    const ScopedLock lock(p.getCallbackLock());auto& e=p.engine;
    if(k=="clearBank"){p.discardInstrument(name);return;}
    if(k=="regionStop"){for(auto& u:e.voices)if(u.channel==19)u={};return;}
    int slot=int(a),index=int(argument(v,2));
    if(slot< -1||slot>=int(e.zones.size())||index<0)return;
    if(k=="regionListen"){
     for(int i=0;i<e.nr;i++){
      auto region=e.regions[i];
      if(region.zone!=slot||(slot==-1&&region.root!=e.p.root+index))continue;
      e.on(region.root,1.f,19,false,false,&region);break;
     }return;
    }
    auto& s=slot<0?e.wave:e.zones[slot];int lo=0,hi=s.size();
    if(slot<0){
     auto list=p.model["slices"];if(index>=list.size())return;
     lo=tg::editing::frame(double(list[index]["start"]),s.rate,hi);
     hi=tg::editing::frame(double(list[index]["end"]),s.rate,hi);
    }
    if(hi>lo)for(int i=0;i<512;++i){
     int l=lo+int((hi-lo)*(i/512.)),h=lo+int((hi-lo)*((i+1)/512.));float peak=0;
     for(int n=l;n<jmax(l+1,h);n+=jmax(1,(h-l)/128))peak=jmax(peak,std::abs(s.left[n]),std::abs(s.right[n]));
     points.add(peak);
    }
   }
   emit("regionWave",var(points));return;
  }
  if(k=="chordSave"||k=="chordDelete"){if(k=="chordSave")p.saveProgression(name,argument(v,2),bool(argument(v,3)));else p.deleteProgression(name);emit("chordLibrary",p.chordLibrary());return;}
  if(k=="chordPrefs"){p.saveChordPreferences(a);return;}
  if(k=="uiscale"){resizeToPercent(int(a));return;}
  if(k=="inputtype"||k=="inputchannel"){
   int idx=k=="inputtype"?int(a):p.hwIndex,j=k=="inputchannel"?int(a):0;
   {const ScopedLock lock(p.getCallbackLock());p.hwIndex=-1;p.rec.filled=0;}
   p.hw.choose(idx,j,p.engine.sr);
   {const ScopedLock lock(p.getCallbackLock());p.hwIndex=idx;p.hwChannel=j;p.changed=true;}
   return;
  }
  if(k=="zonerelink"){
   int slot=int(a);if(slot<0||slot>=384)return;
   chooser=std::make_unique<FileChooser>("Relink mapped sample",p.folder,"*.wav;*.aif;*.aiff;*.flac");
   chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[this,slot](const FileChooser& c){auto f=c.getResult();if(f!=File())p.relinkZone(slot,f);});return;
  }
  if(k=="uiimport"||k=="uibrowse"||k=="relink"){
   bool dir=k=="uibrowse",relink=k=="relink";
   chooser=std::make_unique<FileChooser>(dir?"WAV destination":relink?"Relink original sample":"Import audio",p.folder,dir?"":"*.wav;*.aif;*.aiff;*.flac");
   chooser->launchAsync(FileBrowserComponent::openMode|(dir?FileBrowserComponent::canSelectDirectories:FileBrowserComponent::canSelectFiles),[this,dir,relink](const FileChooser& c){
    auto f=c.getResult();if(f==File())return;
    if(dir){p.folder=f;p.set("folder",f.getFullPathName());p.changed=true;}
    else if(relink)p.relink(f);
    else p.load(f);
   });return;
  }
  if(k=="openfolder"){p.folder.createDirectory();p.folder.startAsProcess();return;}
  if(k=="defaultfolder"||k=="favselect"){
   if(k=="favselect"&&int(a)>p.model["favourites"].size())return;
   p.folder=k=="defaultfolder"||int(a)<1?p.home:File(p.model["favourites"][int(a)-1].toString());p.set("folder",p.folder.getFullPathName());p.changed=true;return;
  }
  if(k=="dropcandidate"){File f=name.startsWith("file:")?URL(name).getLocalFile():File(name);if(v.size()>2&&int(v[2])>=0)p.dropZone(f,int(v[2]));else p.load(f);p.changed=true;return;}
  if(k=="dropbegin"){drop.reset();importName=File::createLegalFileName(v[2].toString());return;}
  if(k=="dropchunk"){if(!importName.isEmpty()&&v.size()>=4)Base64::convertFromBase64(drop,v[3].toString());return;}
  if(k=="dropend"){if(importName.isEmpty())return;
   auto dir=File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Application Support/Twisted Genetics/TG Capture/Imports").getChildFile(Uuid().toString());
   if(importName.isEmpty()||importName=="."||importName=="..")importName="Imported.wav";
   dir.createDirectory();auto f=dir.getChildFile(importName);importName.clear();
   if(f.replaceWithData(drop.getData(),drop.getDataSize())){
    if(v.size()>2&&int(v[2])>=0){if(!p.dropZone(f,int(v[2])))f.deleteFile();}
    else if(!p.load(f))f.deleteFile();
   }else f.deleteFile();
   p.changed=true;drop.reset();return;
  }
  if(k=="zoneDrag9"){
   const int slot=int(a);
   if(slot<0||slot>=int(p.engine.zones.size()))return;
   auto rows=p.model["zones"];
   for(int i=0;i<rows.size();++i){
    auto z=rows[i];if(int(z["slot"])!=slot||z["name"].toString()!=argument(v,3).toString())continue;
    const auto& sample=p.engine.zones[slot];const int n=sample.size();
    const bool trim=argument(v,2).toString()=="selection";
    int first=trim?jlimit(0,n,roundToInt(n*double(z["trimA"]))):0;
    int last=trim&&!z["trimB"].isVoid()?jlimit(0,n,roundToInt(n*double(z["trimB"]))):n;
    if(last<=first||sample.rate<=0)return;
    auto dir=File::getSpecialLocation(File::tempDirectory).getChildFile("TG Capture").getChildFile(Uuid().toString());
    if(!dir.createDirectory().wasOk())return;
    auto f=dir.getChildFile(File::createLegalFileName(z["name"].toString())).withFileExtension("wav");
    std::unique_ptr<OutputStream> stream=f.createOutputStream();if(!stream)return;
    WavAudioFormat wav;auto writer=wav.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(sample.rate).withNumChannels(2).withBitsPerSample(24));
    const float* channels[]={sample.left.data()+first,sample.right.data()+first};
    if(!writer||!writer->writeFromFloatArrays(channels,2,last-first))return;
    writer.reset();DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()},false,&browser);return;
   }
   return;
  }
  if(k=="uidrag"){
   auto [lo,hi]=p.selection();auto f=name=="full"?p.originalDragFile():name=="processed"?p.processed:p.render(lo,hi,false,false);
   if(f.existsAsFile())DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()},false,&browser);
   return;
  }
  p.action(k,v);
 }
 void emit(String k,var value){browser.emitEventIfBrowserIsVisible(Identifier(k),value);}
 void emitLearn(){
  auto o=JSON::parse("{}");Array<var> notes;for(int n:p.learner.notes())notes.add(n);auto* d=o.getDynamicObject();
  d->setProperty("notes",notes);d->setProperty("done",p.learner.complete());d->setProperty("tooMany",p.learner.tooMany());d->setProperty("lost",learnLost);d->setProperty("on",p.learnQueue.enabled.load());
  emit("chordLearn",o);
 }
 bool learnLost=false;
 void pollLearn(){
  if(!p.learnQueue.enabled)return;
  bool seen=false;int type,a,b;while(p.learnQueue.pop(type,a,b))seen|=p.learner.feed(type,a,b);
  learnLost=p.learnQueue.takeLost();if(learnLost){p.learner.clear();seen=true;}
  if(seen)emitLearn();
 }
 void timerCallback()override{
  if(!ready)return;
  pollLearn();
  if(browser.isShowing()||p.direct||owns12)pollLive();
  if(!browser.isShowing())return;
  int mode=p.state;int n=p.engine.wave.size();auto& m=p.model;
  Array<var> notes;int held=0,voices=0;
  // Snapshot positions at editor refresh rate. No new audio-thread messages.
  const bool showHits=bool(m["sliceOn"])&&!bool(m["zoneOn"]);
  Array<var> hits; if(showHits)hits.ensureStorageAllocated(64);
  {const ScopedLock lock(p.getCallbackLock());for(auto& v:p.engine.voices)if(v.note>=0){++voices;
   if(showHits&&n>0&&v.region.zone<0){
    hits.add(v.preview ? -1 : v.note);
    hits.add(v.pos/n);
   }
   if(v.held&&!v.preview){notes.add(v.note);++held;}}}
  Array<var> meter{Decibels::gainToDecibels(p.meter.load(),-90.f),mode==2||mode==3?double(p.elapsed)/p.engine.sr:double(m["duration"])*.001,var(notes),held,voices,p.midiOn.load(),p.midiOff.load(),p.cursor.load(),var(hits)};
  emit("meter",meter);
  if(mode>=1&&mode<=3){
   tg::InputTrace copy;
   {const ScopedLock guard(p.getCallbackLock());copy=p.trace;}
   Array<var> trace;trace.ensureStorageAllocated(2048);
   for(int i=0;i<512;++i){
    const auto& q=copy.columns[(copy.next+i)%512];
    trace.add(q.lmin);trace.add(q.lmax);trace.add(q.rmin);trace.add(q.rmax);
   }
   emit("trace",trace);
  }
  if(p.rolling&&++clock%6==0){
   Array<var> peaks;peaks.ensureStorageAllocated(512);double seconds=0;
   {const ScopedLock lock(p.getCallbackLock());auto& rec=p.rec;int length=jmin(rec.filled,int(double(m["rollLimit"])*p.engine.sr));seconds=length/p.engine.sr;
    for(int j=0;j<256&&length;j++){float x=0,y=0;for(int k=0;k<32;k++){int h=(rec.head+int(rec.l.size())-length+int((j+k/32.)*length/256))%int(rec.l.size());x=jmax(x,std::abs(rec.l[h]));y=jmax(y,std::abs(rec.r[h]));}peaks.add(x);peaks.add(y);}}
   emit("rolling",Array<var>{seconds,var(peaks)});
  }
  if(p.redraw.exchange(false)){
   if(n<=3)emit("wave",Array<var>{});
   else {
   auto& w=p.engine.wave;Array<var> bins;bins.ensureStorageAllocated(2048);
   int a=jlimit(0,n-1,int(double(m["viewA"])*w.rate*.001)),b=jlimit(a+1,n,int(double(m["viewB"])*w.rate*.001));
   for(int i=0;i<512;i++)for(auto* ch:{&w.left,&w.right}){
    int start=a+int((b-a)*(i/512.)),end=a+int((b-a)*((i+1)/512.));float l=0,h=0;
    for(int j=start;j<jmax(start+1,end);j+=jmax(1,(end-start)/512)){float x=(*ch)[j]*(p.engine.p.norm?w.gain:1);l=jmin(l,x);h=jmax(h,x);}
    bins.add(l);bins.add(h);
   }
   emit("wave",bins);
   }
  }
  if(!p.changed.exchange(false)&&mode==last)return;
  last=mode;
  auto info=JSON::parse("{}");auto* d=info.getDynamicObject();d->setProperty("types",strings(p.hw.names));d->setProperty("channels",strings(p.hw.channels));d->setProperty("type",p.hwIndex);d->setProperty("channel",p.hwChannel);d->setProperty("error",p.hwIndex==0&&!p.getTotalNumInputChannels()?"AU input unavailable. Choose hardware":p.hw.error);
  Array<var> historyAvailable;auto history=m["history"];for(int i=0;i<history.size();i++)historyAvailable.add(File(history[i].toString()).existsAsFile());p.set("historyAvailable",var(historyAvailable));
  p.set("routingInfo",info);p.set("state",mode==1?"ARMED":mode==2||mode==3?"RECORDING":n?"READY":"IDLE");p.set("status",p.status);p.set("dropStatus",p.status);
  StringArray presets;for(auto f:p.soundFolder().findChildFiles(File::findFiles,false,"*.json"))presets.add(f.getFileNameWithoutExtension());
  p.set("presetNames",strings(presets));
  auto snapshot=m.clone();
  snapshot.getDynamicObject()->setProperty("presetFolder",p.presetRoot.getFullPathName());
  snapshot.getDynamicObject()->setProperty("chordRun",p.chordStatus());
  snapshot.getDynamicObject()->setProperty("pageStamp",pageStamp);
  snapshot.getDynamicObject()->setProperty("stateLoads",p.stateLoads);
  snapshot.getDynamicObject()->setProperty("customPresets",p.presetRoot!=p.defaultPresets());
  snapshot.getDynamicObject()->setProperty("presetMissing",p.presetRoot!=p.defaultPresets()&&!p.presetRoot.isDirectory());
  emit("snapshot",JSON::toString(snapshot,true));
 }
};

