using Lock=const ScopedLock;
std::pair<int,int> selection(){
 int n=engine.wave.size();double rate=engine.wave.rate;
 return tg::editing::range(tg::editing::frame(double(model["start"]),rate,n),tg::editing::frame(double(model["end"]),rate,n),n);
}
void edit(String op,double value,int a,int b,bool replay=false){
 auto& w=engine.wave;if(a<0||b>w.size()||a>=b)return;
 if(!replay){
  if(undo.size()>=3)undo.erase(undo.begin());
  undo.push_back(w);redo.clear();set("undoCount",int(undo.size()));set("redoCount",0);
  model["edits"].getArray()->add(var(Array<var>{op,value,a,b}));
 }
 auto tmp=w;
 double peak=0;
 for(auto* ch:{&tmp.left,&tmp.right})for(int i=a;i<b;i++)peak=jmax(peak,std::abs(double((*ch)[i])));
 for(auto* ch:{&tmp.left,&tmp.right}){
  auto f=ch->begin()+a,t=ch->begin()+b;
  if(op=="reverse")std::reverse(f,t);
  if(op=="silence")std::fill(f,t,0);
  double mean=0;if(op=="dc"){for(auto it=f;it!=t;++it)mean+=*it;mean/=b-a;}
  for(int i=a;i<b;i++){
   auto& x=(*ch)[i];
   if(op=="dc")x-=mean;
   if(op=="gain")x*=std::pow(10.,value/20);
   if(op=="normalize"&&peak>1.e-7)x*=.966051/peak;
   if(op=="mono")x=.5f*(w.left[i]+w.right[i]);
   if(op=="swap")x=(ch==&tmp.left?w.right:w.left)[i];
  }
 }
 tmp.analyse();Lock lock(getCallbackLock());std::swap(w,tmp);set("norm",false);set("original",false);set("peakAfter",.966051/w.gain);redraw=true;
}
void restore(std::vector<tg::archive::Entry>& samples){
 auto ops=model["edits"];auto norm=model["norm"];
 if(!bool(model["original"]))for(int i=0;i<ops.size();i++){auto r=ops[i];edit(r[0].toString(),r[1],r[2],r[3],true);}
 set("norm",norm);
 auto zs=model["zones"];
 for(int i=0;i<zs.size();i++){
  int z=zs[i]["slot"];if(z<0||z>=384)continue;
  auto embedded=std::find_if(samples.begin(),samples.end(),[&](const auto& e){return e.slot==unsigned(z+1);});
  if(embedded!=samples.end()){engine.zones[z]=std::move(embedded->sample);auto* d=zs[i].getDynamicObject();d->setProperty("ready",true);d->setProperty("frames",engine.zones[z].size());d->setProperty("rate",engine.zones[z].rate);continue;}
  auto* d=zs[i].getDynamicObject();d->setProperty("ready",false);
  tg::Sample sample;if(!readZone(File(zs[i]["path"].toString()),sample))continue;
  if((zs[i].hasProperty("frames")&&int(zs[i]["frames"])!=sample.size())||(zs[i].hasProperty("rate")&&std::abs(double(zs[i]["rate"])-sample.rate)>.01))continue;
  engine.zones[z]=std::move(sample);d->setProperty("ready",true);d->setProperty("frames",engine.zones[z].size());d->setProperty("rate",engine.zones[z].rate);
 }
 configure();
}
File render(int a,int b,bool effects,bool save,bool mapped=false,tg::HitTail tail={}){
 auto& w=engine.wave;if(a<0||b>w.size()||b-a<4)return {};
 auto dir=mapped?File::getSpecialLocation(File::userApplicationDataDirectory).getChildFile("Application Support/Twisted Genetics/TG Capture/Regions").getChildFile(Uuid().toString()):save?folder:File::getSpecialLocation(File::tempDirectory).getChildFile("TG Capture");
 if(!dir.createDirectory().wasOk())return {};
 auto f=mapped?dir.getChildFile(source.getFileNameWithoutExtension()+".wav"):save?nextFile():dir.getChildFile("TG_"+Uuid().toString()+".wav");
 auto synth=model["synth"];String style=synth["engine"].toString();
 int bits=style=="8bit"?8:style=="12bit"?12:jlimit(2,24,int(synth["bits"]));
 int step=jmax(1,int(synth["downsample"]));double scale=std::exp2(bits-1);
 double drive=double(synth["engineDrive"])*.05,wow=double(synth["wow"])*.01;
 int len=effects?jlimit(4,30000000,int((b-a)*double(synth["stretch"])*.01)):b-a;
 AudioBuffer<float> data(2,len);
 auto rack=std::make_unique<tg::Rack>();
 if(effects){auto& fx=engine.fx;
 rack->f[0]=fx.f[0];rack->f[1]=fx.f[1];rack->order=fx.order;rack->parallel=fx.parallel;rack->balance=fx.balance;
 #include "CopyFX.h"
 }
 for(int t=0;t<len;t++){
  int i=a+int(double(t)*(b-a)/len);
  if(effects){i=jlimit(a,b-1,i+int(wow*w.rate*.003*std::sin(16*t/w.rate)));i-= (i-a)%step;}
  double g=engine.p.norm?w.gain:1;
  if(engine.p.fadeIn>0)g*=jmin(1.,(i-a)*1000./w.rate/engine.p.fadeIn);
  if(engine.p.fadeOut>0)g*=jmin(1.,(b-i-1)*1000./w.rate/engine.p.fadeOut);
  if(tail.active())g*=tail.gain(1000.*t/w.rate,1000.*len/w.rate);
  float x=w.left[i]*g,y=w.right[i]*g;
  if(effects){
   for(float* ch:{&x,&y}){
    if(style=="tape"||drive>0)*ch=std::tanh(*ch*(1+drive));
    if(style!="clean"&&style!="tape")*ch=std::round(*ch*scale)/scale;
   }
   rack->tick(x,y,w.rate,0,0);
  }
  data.setSample(0,t,jlimit(-1.f,1.f,x));data.setSample(1,t,jlimit(-1.f,1.f,y));
 }
 std::unique_ptr<OutputStream> stream=f.createOutputStream();if(!stream)return {};
 WavAudioFormat wav;auto wr=wav.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(w.rate).withNumChannels(2).withBitsPerSample(24));
 if(!wr||!wr->writeFromAudioSampleBuffer(data,0,len))return {};
 return f;
}
bool layerAvailable(int low,int high){
 auto zones=model["zones"];
 if(zones.size()>=384){status="All 384 sample slots are occupied";changed=true;return false;}
 for(int note=low;note<=high;++note){
  int count=0;
  for(int i=0;i<zones.size();++i)if(int(zones[i]["low"])<=note&&int(zones[i]["high"])>=note)++count;
  if(count>=3){status="Three layers already assigned to MIDI "+String(note);changed=true;return false;}
 }
 return true;
}
bool dropZone(const File& f,int note){
 if(note<0||note>127)return false;
 int low=note,high=note,root=note;auto zones=model["zones"];
 for(int i=0;i<zones.size();++i)if(int(zones[i]["low"])<=note&&note<=int(zones[i]["high"])){
  low=zones[i]["low"];high=zones[i]["high"];root=zones[i]["root"];break;
 }
 if(low<0||high>127||!layerAvailable(low,high))return false;
 tg::Sample sample;if(!readZone(f,sample)){status="Cannot read dropped WAV";changed=true;return false;}
 int slot=0;for(int i=0;i<zones.size();++i)if(int(zones[i]["slot"])==slot){++slot;i=-1;}
 auto z=JSON::parse(R"({"ready":true,"vlo":1,"vhi":127})");auto* d=z.getDynamicObject();
 d->setProperty("slot",slot);d->setProperty("low",low);d->setProperty("high",high);d->setProperty("root",root);
 d->setProperty("name",f.getFileName());d->setProperty("path",f.getFullPathName());
 d->setProperty("frames",sample.size());d->setProperty("rate",sample.rate);
 {const ScopedLock lock(getCallbackLock());++instrumentChanges;engine.reset();engine.zones[slot]=std::move(sample);
  zones.getArray()->add(z);set("zones",zones);set("zoneSelected",slot);set("instrumentMode","map");set("zoneOn",true);set("sliceOn",false);configure();}
 status="Layer mapped to MIDI "+String(low)+" – "+String(high);changed=true;return true;
}
void action(String k,var v){
 var a=argument(v,1),b=argument(v,2);String name=a.toString();
 auto [lo,hi]=selection();auto& w=engine.wave;
 changed=true;
 if(k=="uiimported"){File f(name);load(f);return;}
 if(k=="historyremove"){
  auto* list=model["history"].getArray();int i=list?list->indexOf(a):-1;
  if(i>=0){int selected=int(model["historyIndex"])-1;list->remove(i);if(selected==i)set("historyIndex",0);else if(selected>i)set("historyIndex",selected);status="Removed history entry (WAV kept)";}return;
 }
 if(k=="historyrefresh")return;
 if(k=="historypick"||k=="historyselect"){
  auto list=model["history"];int i=k=="historypick"?list.getArray()->indexOf(a):int(a)-1;
  if(i>=0&&i<list.size()&&load(File(list[i].toString())))set("historyIndex",i+1);return;
 }
 if(k=="cfg"&&a.hasProperty("original")&&(originalMain.size()>=4||source.existsAsFile())){
  auto ops=model["edits"];bool norm=model["norm"];if(!bool(model["original"])){beforeAB=norm;set("originalNorm",norm);}
  if(reloadOriginal()&&!bool(a["original"])){for(int i=0;i<ops.size();i++){auto r=ops[i];edit(r[0].toString(),r[1],r[2],r[3],true);}set("norm",beforeAB);}
 }
 if(k=="normalize"||k=="edit"){
  if(w.size()<4)return;
  if(k=="normalize")name=k;
  if(name=="trim"){auto g=Decibels::decibelsToGain(float(b));while(lo+4<hi&&std::abs(w.left[lo])+std::abs(w.right[lo])<g)++lo;while(hi>lo+4&&std::abs(w.left[hi-1])+std::abs(w.right[hi-1])<g)--hi;}
  if(name=="crop"||name=="render"||name=="trim")k="newtake";else edit(name,double(b),lo,hi);
 }
 if(k=="newtake"||k=="prepareprocessed"||k=="sliceexport"){
  if(k=="sliceexport"){int i=int(model["sliceSelected"]);auto slices=model["slices"];if(i<0||i>=slices.size())return;lo=tg::editing::frame(double(slices[i]["start"]),w.rate,w.size());hi=tg::editing::frame(double(slices[i]["end"]),w.rate,w.size());}
  auto f=render(lo,hi,k=="prepareprocessed"||name=="render",k=="newtake",false,k=="sliceexport"?hitTailFor(model["slices"][int(model["sliceSelected"])]):tg::HitTail{});
  if(!f.existsAsFile()){status="Cannot save WAV";return;}
  if(k=="newtake"){remember(f);load(f);}else{processed=f;set("processedReady",true);status="Drag prepared WAV";}return;
 }
 if(k=="zoneadd"&&v.size()==6){
  int root=v[1],low=v[2],high=v[3],vlo=v[4],vhi=v[5];
  if(root<0||root>127||low<0||high>127||low>high||vlo<1||vhi>127||vlo>vhi){status="Invalid key or velocity range";return;}
  if(!layerAvailable(low,high))return;
  auto f=render(lo,hi,false,true,true);if(!f.existsAsFile()){status="Cannot save mapped WAV; check selection and WAV destination";return;}
  tg::Sample stored;if(!readZone(f,stored)){status="Cannot read saved mapped WAV";return;}
  auto z=JSON::parse(R"({"ready":true})");int slot=0;
  for(int i=0;i<model["zones"].size();i++)if(int(model["zones"][i]["slot"])==slot){slot++;i=-1;}
  auto* d=z.getDynamicObject();d->setProperty("slot",slot);d->setProperty("name",source.getFileName());d->setProperty("path",f.getFullPathName());
  int i=1;for(auto key:{"root","low","high","vlo","vhi"})d->setProperty(key,v[i++]);
  Lock lock(getCallbackLock());model["zones"].getArray()->add(z);
  auto& q=engine.zones[slot];set("zoneSelected",slot);set("instrumentMode","map");engine.reset();q=std::move(stored);d->setProperty("frames",q.size());d->setProperty("rate",q.rate);set("zoneOn",true);set("sliceOn",false);status="Mapped "+String(low)+"-"+String(high)+" | Mapping ON";
 }
 if(k=="sliceexportall"){
  auto ss=model["slices"];for(int i=0;i<ss.size();i++)render(tg::editing::frame(double(ss[i]["start"]),w.rate,w.size()),tg::editing::frame(double(ss[i]["end"]),w.rate,w.size()),false,true,false,hitTailFor(ss[i]));
  folder.revealToUser();return;
 }
 if(k=="snap"&&hi>lo){
  int x=tg::editing::snap(w.left,w.right,lo,512,0,hi-4);
  int y=tg::editing::snap(w.left,w.right,hi,512,x+4,w.size());
  Lock lock(getCallbackLock());set("start",x*1000./w.rate);set("end",y*1000./w.rate);set("scope","selection");set("processedReady",false);configure();redraw=true;return;
 }
 if(k=="precisemarker"&&w.size()>=4){
  int x=lo,y=hi;int requested=tg::editing::frame(double(b),w.rate,w.size());
  if(name=="start")x=jlimit(0,y-4,requested);else if(name=="end")y=jlimit(x+4,w.size(),requested);else return;
  Lock lock(getCallbackLock());set("start",x*1000./w.rate);set("end",y*1000./w.rate);set("scope","selection");set("processedReady",false);configure();redraw=true;return;
 }
 if(k=="slicecreate"){
  // Auditioning a pad changes the selection. Reanalyse the original break.
  auto old=model["slices"];
  if(old.size()>0){
   lo=tg::editing::frame(double(old[0]["start"]),w.rate,w.size());
   hi=tg::editing::frame(double(old[old.size()-1]["end"]),w.rate,w.size());
  }
  int sensitivity=jlimit(0,100,v.size()>3?int(v[3]):50);
  if(hi<=lo){status="Load audio and select a range before generating slices";changed=true;return;}
  auto cuts=tg::editing::divisions(w.left,w.right,lo,hi,jlimit(1,64,int(b)),name=="transient",w.rate,sensitivity);
  Array<var> list;
  for(size_t i=1;i<cuts.size();++i){
   auto item=JSON::parse(R"({"pitch":0,"pan":0,"level":0,"attack":-1,"release":-1,"choke":0,"reverse":false})");
   item.getDynamicObject()->setProperty("start",cuts[i-1]*1000./w.rate);
   item.getDynamicObject()->setProperty("a",cuts[i-1]);
   item.getDynamicObject()->setProperty("end",cuts[i]*1000./w.rate);list.add(item);
  }
  Lock lock(getCallbackLock());engine.reset();set("sliceSensitivity",sensitivity);set("instrumentMode","slice");set("slices",var(list));set("sliceSelected",0);set("sliceOn",!list.isEmpty());set("zoneOn",false);status=String(list.size())+" slices created | Slice mode ON";configure();changed=redraw=true;return;
 }
 if(k=="analyse"&&hi>lo){
  double sum=0,peak=0;int crosses=0;
  for(int i=lo;i<hi;i++){auto x=w.left[i];sum+=x*x;peak=jmax(peak,std::abs(double(x)));if(i>lo&&x>=0&&w.left[i-1]<0)crosses++;}
  auto r=JSON::parse("{}");auto* d=r.getDynamicObject();d->setProperty("rms",std::sqrt(sum/(hi-lo)));d->setProperty("peak",peak);
  d->setProperty("root",jlimit(0,127,int(std::round(69+12*std::log2(jmax(1,crosses)*w.rate/(hi-lo)/440)))));
  double bpm=60*w.rate/(hi-lo);while(bpm<90)bpm*=2;while(bpm>180)bpm*=.5;d->setProperty("bpm",std::round(bpm));set("analysisResult",r);
 }
 if(k=="presetstore"||k=="presetload"){
  const bool writing=k=="presetstore";
  const String title=writing?name:b.toString();
  if(title.isEmpty()||File::createLegalFileName(title)!=title){status="Invalid sound name";return;}
  if(presetRoot!=defaultPresets()&&!presetRoot.isDirectory()){
   status="Preset folder unavailable. Reconnect it or choose another folder.";return;
  }
  auto dir=soundFolder();
  auto f=dir.getChildFile(title+".json");
  if(writing){
   if(f.existsAsFile()&&!bool(b)){status="Sound already exists";return;}
   if(dir.createDirectory().failed()||!f.replaceWithText(JSON::toString(model["synth"]))){status="Could not save sound";return;}
   status="Saved preset";
  }else{
   if(name!="user")return;
   auto obj=JSON::parse(f);
   if(!obj.isObject()){status="Could not load sound";return;}
   set("synth",obj);set("processedReady",false);status="Loaded preset";
  }
  set("soundName",title);set("soundBank","user");
 }
 Lock guard(getCallbackLock());
 if(k=="redoedit"||k=="undoedit"){
  bool back=k=="undoedit";auto& from=back?undo:redo;auto& to=back?redo:undo;
  if(!from.empty() && (back ? model["edits"].size()>0 : !redoOps.isEmpty())){
   to.push_back(std::move(w));w=std::move(from.back());from.pop_back();redraw=true;
   auto* ops=model["edits"].getArray();if(back){redoOps.add(ops->getLast());ops->removeLast();}else{ops->add(redoOps.getLast());redoOps.removeLast();}
   set("undoCount",int(undo.size()));set("redoCount",int(redo.size()));set("peakAfter",.966051/w.gain);
  }
 }
 if(k=="arm"||k=="rec"){
  if(!(resample||(hwIndex?hw.active.load():getTotalNumInputChannels()>0)))status="Choose a hardware input or sampler output";
  else command=k=="arm"?1:2;
 }
 if(k=="stop")command=3;
 if(k=="panic"||k=="audstop")command=4;
 if(k=="previewHit"&&bool(model["sliceOn"])&&!bool(model["zoneOn"])&&!tg::Recorder::externalCaptureActive(resample,rec.mode)){
  for(int i=0;i<engine.nr;++i){
   auto r=engine.regions[i];if(r.root!=engine.p.root+int(a))continue;
   for(auto& v:engine.voices)if(v.preview)v={};
   engine.on(r.root,1,0,true,false,&r);break;
  }
 }
 if(k=="uipreviewdown")command=5;
 if(k=="loopaudition"){if(engine.p.mode&&!capturePage)command=7;else status="Choose a loop direction in Playback";}
 if((k=="uikeydown"||k=="uinote")&&!tg::Recorder::externalCaptureActive(resample,rec.mode)&&!(!resample&&(command==1||command==2)))engine.on(k=="uinote"?int(a):int(b),1,k=="uinote"?18:17);
 if(k=="uikeyup"||k=="uioff")engine.off(k=="uioff"?int(a):int(b),k=="uioff"?18:17);
 if(k=="uikeyclear")for(auto& u:engine.voices)if(u.channel>=17)u={};
 if(k=="mididiagreset")midiOn=midiOff=0;
 if(k=="rollclear"||k=="rollenable")rec.filled=0;
 if(k=="rollsnapshot"&&rolling&&rec.mode==tg::Recorder::idle){
  int span=jmin(rec.filled,int(double(a)*engine.sr));int start=int(span*jlimit(0.,1.,double(b)));int stop=v.size()>3?int(span*jlimit(0.,1.,double(v[3]))):span;
  if(stop>start+4){rec.first=(rec.head+int(rec.l.size())-span+start)%int(rec.l.size());rec.length=stop-start;rec.mode=tg::Recorder::ready;}
 }
 if(k=="cfg"){
  auto* obj=a.getDynamicObject();if(!obj)return;
  for(auto& item:obj->getProperties()){if(item.name==Identifier("synth")&&!item.value.isObject())continue;set(item.name,item.value);}
  redraw=true;
 }
 if(k=="synthreset"){set("synth",defaults());set("soundName","");set("soundBank","");set("processedReady",false);}
 configure();
}
bool beforeAB=true;Array<var> redoOps;

