// Do old projects still open, and open the same? Build this against J12d and against the working copy.
//   RecallHost write folder   saves projects and instruments of every kind
//   RecallHost fixtures folder  saves the three small projects in Tests/fixtures
//   RecallHost read folder    opens each one, plays it, and prints everything it finds
// Files written by J12d must read the same in both versions, and J12d must still open files written by this version.
#include "HostRig.h"
static File base;
static int64 hash(const void* d,size_t n){return int64(tg::archive::hash(static_cast<const uint8_t*>(d),n));}
static void describe(Rig& r,const String& title){
 auto& p=*r.p;auto clean=[&](String s){for(int at;(at=s.indexOf("tg-host-"))>=0;)s=s.replaceSection(at,40,"RIG");return s.replace(base.getFullPathName(),"BASE");}; // temporary folders have random names
 auto m=p.model.clone();for(auto* key:{"chordCapture","captureSetup"})m.getDynamicObject()->removeProperty(key); // the only things J12d does not know
 std::cout<<"== "<<title<<"\n"<<clean(p.status)<<"\n"<<clean(JSON::toString(m,true))<<"\n";
 auto sample=[&](const char* name,const tg::Sample& s){if(s.size())std::cout<<name<<" "<<s.size()<<" "<<s.rate<<" "<<s.gain<<" "<<hash(s.left.data(),4*s.left.size())<<" "<<hash(s.right.data(),4*s.right.size())<<"\n";};
 sample("main",p.engine.wave);sample("original",p.originalMain);for(int i=0;i<384;++i)sample(("zone "+String(i)).toRawUTF8(),p.engine.zones[size_t(i)]);
 for(int i=0;i<p.engine.nr;++i){auto& q=p.engine.regions[size_t(i)];std::cout<<"region "<<q.zone<<" "<<q.low<<" "<<q.high<<" "<<q.root<<" "<<q.vmin<<" "<<q.vmax<<" "<<q.a<<" "<<q.b<<" "<<q.tune<<" "<<q.gain<<" "<<q.loop<<" "<<q.tail.length<<" "<<q.tail.decayMs<<" "<<q.reverse<<"\n";}
 // Real playback through processBlock: gate and one-shot, soft and loud, across the keyboard.
 // Capture pages ignore incoming notes, so play from the page that suits the instrument.
 {const ScopedLock lock(p.getCallbackLock());p.set("editorTab",p.model["zones"].size()?"map":p.model["slices"].size()?"slice":"playback");p.configure();}
 for(auto trigger:{"gate","one"}){
  {auto s=p.model["synth"].clone();s.getDynamicObject()->setProperty("triggerMode",trigger);const ScopedLock lock(p.getCallbackLock());p.set("synth",s);p.configure();}
  uint32_t sum=0;float peak=0;for(int note=36;note<=72;++note)for(int velocity:{30,100}){
   for(int b=0;b<12;++b){AudioBuffer<float> a(2,480);a.clear();MidiBuffer midi;if(!b)midi.addEvent(MidiMessage::noteOn(1,note,uint8(velocity)),7);if(b==6)midi.addEvent(MidiMessage::noteOff(1,note),100);p.processBlock(a,midi);peak=jmax(peak,a.getMagnitude(0,480));
    for(int c=0;c<2;++c)sum=sum*31+uint32_t(hash(a.getReadPointer(c),480*sizeof(float)));}}
  std::cout<<"played "<<trigger<<" "<<sum<<" peak "<<peak<<"\n";
 }
 std::cout<<"imports "<<File::getSpecialLocation(File::userApplicationDataDirectory).findChildFiles(File::findFiles,true,"*.wav").size()<<"\n";
}
static File tone(const char* name,double f,int n){
 auto file=base.getChildFile("audio").getChildFile(name);file.getParentDirectory().createDirectory();AudioBuffer<float> b(2,n);
 for(int i=0;i<n;++i)for(int c=0;c<2;++c)b.setSample(c,i,float(.4*std::sin(i*f*(1+c*.01))*std::exp(-i*.0002)));
 file.deleteFile();std::unique_ptr<OutputStream> s=file.createOutputStream();WavAudioFormat w;auto x=w.createWriterFor(s,AudioFormatWriterOptions{}.withSampleRate(48000).withNumChannels(2).withBitsPerSample(24));x->writeFromAudioSampleBuffer(b,0,n);return file;
}
static void save(Rig& r,const String& name){
 for(bool embed:{true,false}){
  r.p->set("captureSetup",JSON::parse(R"({"v":1,"instrument":"Keys","low":40,"loop":true,"layers":{"count":2,"2":[50,110]}})"));r.p->set("embedAudio",embed);MemoryBlock s;r.p->getStateInformation(s);base.getChildFile(name+(embed?" embedded":" linked")+".state").replaceWithData(s.getData(),s.getSize());
  if(!r.p->instrumentFile(base.getChildFile(name+(embed?" embedded":" linked")+".tgcap"),true,!embed))std::cout<<"could not save "<<name<<"\n";
 }
}
static void write(){
 auto a=tone("a.wav",.05,24000),b=tone("b.wav",.09,16000),c=tone("lost.wav",.13,12000);
 {Rig r;r.p->load(a);r.p->edit("reverse",0,4000,9000);r.p->edit("gain",-6,0,24000);save(r,"take with edits");}
 {Rig r;r.p->load(a);Array<var> v{"slicecreate","equal",4};r.p->action("slicecreate",v);auto list=r.p->model["slices"];auto* s=list[1].getDynamicObject();s->setProperty("hitDecay",80);s->setProperty("hitLength",60);s->setProperty("pitch",3);s->setProperty("reverse",true);r.p->set("slices",list);r.p->configure();save(r,"slices");}
 {Rig r;r.p->dropZone(a,48);r.p->dropZone(b,48);r.p->dropZone(b,60);auto z=r.p->model["zones"];z[0].getDynamicObject()->setProperty("vhi",63);z[1].getDynamicObject()->setProperty("vlo",64);z[2].getDynamicObject()->setProperty("pitch",-5);z[2].getDynamicObject()->setProperty("trimA",.2);z[2].getDynamicObject()->setProperty("localLoop",1);r.p->configure();save(r,"mapped");}
 {Rig r;r.p->dropZone(a,50);r.p->dropZone(c,52);save(r,"missing");c.deleteFile();}
 {Rig r;auto q=JSON::parse(R"({"title":"Sampled","port":"synth","channel":1,"low":48,"high":60,"step":6,"levels":[40,110],"hold":0.2,"tail":0.1,"gap":0,"norm":2,"trim":true,"loop":true})");
  r.p->folder=base;r.p->startBank(q,false);r.finish();std::cout<<r.p->status<<"\n";save(r,"sampled");}
}
// Small projects saved by J12d, for the Mac test to open in the real AU. Run this from the J12d build.
static void fixtures(){
 auto a=tone("a.wav",.05,24000),b=tone("b.wav",.09,16000);
 auto keep=[](Rig& r,const char* name,const char* tab){r.p->set("editorTab",tab);r.p->set("embedAudio",true);r.p->configure();MemoryBlock s;r.p->getStateInformation(s);base.getChildFile(name).replaceWithData(s.getData(),s.getSize());};
 {Rig r;r.p->load(a);keep(r,"take.state","playback");}
 {Rig r;r.p->load(a);Array<var> v{"slicecreate","equal",4};r.p->action("slicecreate",v);keep(r,"slices.state","slice");}
 {Rig r;r.p->dropZone(a,48);r.p->dropZone(b,60);keep(r,"mapped.state","map");}
}
static void read(){
 auto files=base.findChildFiles(File::findFiles,false,"*.state;*.tgcap");files.sort();
 for(auto& f:files){
  Rig r;if(f.hasFileExtension("tgcap"))std::cout<<"opened "<<r.p->instrumentFile(f,false,false)<<"\n";else{MemoryBlock b;f.loadFileAsData(b);r.p->setStateInformation(b.getData(),int(b.getSize()));}
  describe(r,f.getFileName());
  if(f.getFileName()=="missing linked.state"){
   std::cout<<"wrong file "<<r.p->relinkZone(1,base.getChildFile("audio/a.wav"))<<"\n";auto again=tone("lost.wav",.13,12000);std::cout<<"relinked "<<r.p->relinkZone(1,again)<<"\n";again.deleteFile();describe(r,"after relinking");}
  // Saving again and reopening changes nothing.
  MemoryBlock s;r.p->getStateInformation(s);Rig q;q.p->setStateInformation(s.getData(),int(s.getSize()));describe(q,f.getFileName()+", saved again");
 }
 Rig r;const auto before=r.p->model["zones"].size();for(auto junk:{"","x","{}","{\"zones\":1}"}){r.p->setStateInformation(junk,int(std::strlen(junk)));std::cout<<"junk "<<r.p->model["zones"].size()-before<<" "<<r.p->status<<"\n";}
}
int main(int argc,char** argv){
 ScopedJuceInitialiser_GUI gui;std::cout.precision(12);if(argc<3)return 2;base=File(argv[2]);base.createDirectory();
 if(String(argv[1])=="write")write();else if(String(argv[1])=="fixtures")fixtures();else read();
}
