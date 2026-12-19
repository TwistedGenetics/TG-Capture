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
 using Web=WebBrowserComponent;
 AlloyEditor(Instrument& i):AudioProcessorEditor(i),p(i),browser(Web::Options{}.withNativeIntegrationEnabled().withKeepPageLoadedWhenBrowserIsHidden()
 .withEventListener("tg",[this](var v){handle(v);})
 .withResourceProvider([](const String& path)->std::optional<Web::Resource>{
   if(path!="/")return {};
   auto* data=reinterpret_cast<const std::byte*>(BinaryData::Alloy_html);
   return Web::Resource{std::vector<std::byte>(data,data+BinaryData::Alloy_htmlSize),"text/html"};
 })){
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
 MemoryOutputStream drop;
 int last=-1,clock=0;
 ~AlloyEditor()override{
  stopTimer();ready=false;chooser.reset();
  const ScopedLock lock(p.getCallbackLock());
  for(auto& voice:p.engine.voices)if(voice.channel>=17)voice={};
 }
 static var strings(StringArray a){Array<var> v;for(auto& s:a)v.add(s);return v;}
 void handle(var v){
  if(!v.isArray()||v.size()==0||!v[0].isString())return;
  String k=v[0].toString();var a=argument(v,1);String name=a.toString();
  if(k=="init"||k=="routingrefresh"){
   ready=true;p.hw.scan();if(p.hw.channels.isEmpty())p.hw.choose(0,0,p.engine.sr);p.changed=p.redraw=true;return;
  }
  if(k=="uiscale"){resizeToPercent(int(a));return;}
  if(k=="inputtype"||k=="inputchannel"){
   int idx=k=="inputtype"?int(a):p.hwIndex,j=k=="inputchannel"?int(a):0;
   {const ScopedLock lock(p.getCallbackLock());p.hwIndex=-1;p.rec.filled=0;}
   p.hw.choose(idx,j,p.engine.sr);
   {const ScopedLock lock(p.getCallbackLock());p.hwIndex=idx;p.hwChannel=j;p.changed=true;}
   return;
  }
  if(k=="zonerelink"){
   int slot=int(a);if(slot<0||slot>=16)return;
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
    else if(p.load(f))p.remember(f);
   });return;
  }
  if(k=="openfolder"){p.folder.createDirectory();p.folder.startAsProcess();return;}
  if(k=="defaultfolder"||k=="favselect"){
   if(k=="favselect"&&int(a)>p.model["favourites"].size())return;
   p.folder=k=="defaultfolder"||int(a)<1?p.home:File(p.model["favourites"][int(a)-1].toString());p.set("folder",p.folder.getFullPathName());p.changed=true;return;
  }
  if(k=="dropcandidate"){File f=name.startsWith("file:")?URL(name).getLocalFile():File(name);if(v.size()>2&&int(v[2])>=0)p.dropZone(f,int(v[2]));else if(p.load(f))p.remember(f);p.changed=true;return;}
  if(k=="dropbegin"){drop.reset();return;}
  if(k=="dropchunk"){if(v.size()>=4&&drop.getDataSize()<67108864)Base64::convertFromBase64(drop,v[3].toString());return;}
  if(k=="dropend"){
   auto dir=p.home.getChildFile("Imports");dir.createDirectory();auto f=dir.getChildFile(Uuid().toString()+".wav");
   if(f.replaceWithData(drop.getData(),drop.getDataSize())){
    if(v.size()>2&&int(v[2])>=0){if(!p.dropZone(f,int(v[2])))f.deleteFile();}
    else if(p.load(f))p.remember(f);else f.deleteFile();
   }else f.deleteFile();
   p.changed=true;drop.reset();return;
  }
  if(k=="uidrag"){
   auto [lo,hi]=p.selection();auto f=name=="full"?p.originalDragFile():name=="processed"?p.processed:p.render(lo,hi,false,false);
   if(f.existsAsFile())DragAndDropContainer::performExternalDragDropOfFiles({f.getFullPathName()},false,&browser);
   return;
  }
  p.action(k,v);
 }
 void emit(String k,var value){browser.emitEventIfBrowserIsVisible(Identifier(k),value);}
 void timerCallback()override{
  if(!ready||!browser.isShowing())return;
  int mode=p.state;int n=p.engine.wave.size();auto& m=p.model;
  Array<var> notes;int held=0,voices=0;
  {const ScopedLock lock(p.getCallbackLock());for(auto& v:p.engine.voices)if(v.note>=0){++voices;if(v.held&&!v.preview){notes.add(v.note);++held;}}}
  Array<var> meter{Decibels::gainToDecibels(p.meter.load(),-90.f),mode==2||mode==3?double(p.elapsed)/p.engine.sr:double(m["duration"])*.001,var(notes),held,voices,p.midiOn.load(),p.midiOff.load(),p.cursor.load()};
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
  StringArray presets;for(auto f:p.home.getChildFile("Presets").findChildFiles(File::findFiles,false,"*.json"))presets.add(f.getFileNameWithoutExtension());
  p.set("presetNames",strings(presets));emit("snapshot",JSON::toString(m,true));
 }
};

