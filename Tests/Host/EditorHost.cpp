#include "HostRig.h"
#include <atomic>
#include <cerrno>
#include <cstring>
#include <poll.h>
#include <sys/syscall.h>
#include <unistd.h>
// JUCE's Linux browser bridge gives up when a message has only partly arrived, so a page as large as ours breaks it.
// macOS does not use that code. This read() waits for the rest of a message, on the bridge's own pipes only.
// A message is an 8-byte length and then that many bytes.
namespace bridge {
 struct Channel {std::atomic<bool> used{false};size_t header=0,left=0;unsigned char length[8]{};};
 static Channel channels[1024];
 // The browser runs in a second process, which is given its pipe number as an argument.
 __attribute__((constructor)) static void child(int argc,char** argv){
  if(argc>2&&!std::strcmp(argv[1],"--juce-gtkwebkitfork-child")){const int fd=std::atoi(argv[2]);if(fd>0&&fd<1024)channels[fd].used=true;}
 }
}
extern "C" int pipe(int fds[2])noexcept{const int r=int(syscall(SYS_pipe2,fds,0));if(!r)for(int i=0;i<2;++i)if(fds[i]<1024){auto& c=bridge::channels[fds[i]];c.header=c.left=0;c.used=true;}return r;}
extern "C" int close(int fd){if(fd>=0&&fd<1024)bridge::channels[fd].used=false;return int(syscall(SYS_close,fd));}
extern "C" ssize_t read(int fd,void* to,size_t n){
 for(int waits=0;;){
  const auto got=syscall(SYS_read,fd,to,n);
  if(fd<0||fd>=1024||!bridge::channels[fd].used)return got;
  auto& c=bridge::channels[fd];
  if(got<0&&(errno==EAGAIN||errno==EWOULDBLOCK)&&(c.header||c.left)){
   pollfd p{fd,POLLIN,0};if(poll(&p,1,100)>0||++waits<20)continue;
   c.header=c.left=0;errno=EAGAIN;return -1; // the other end is closing
  }
  if(got>0){
   if(c.left)c.left-=size_t(got);
   else{std::memcpy(c.length+c.header,to,jmin(size_t(got),8-c.header));c.header+=size_t(got);if(c.header==8){std::memcpy(&c.left,c.length,8);c.header=0;}}
  }
  return got;
 }
}
// Runs editor.js inside the real editor. The script works the page as a person would and asks this program for
// anything outside it: screenshots, incoming MIDI, ports, projects, window size.
// Ableton Live is the real Remote Script with a pretend Set (fake_live.py), reached over the real socket.
// Mouse and keyboard events come from xdotool, so they pass through the window system, the web view and its native menus.
// Usage: EditorHost editor.js screenshot-folder [first part]
struct App:JUCEApplication,private Timer {
 const String getApplicationName()override{return "EditorHost";}
 const String getApplicationVersion()override{return "1";}
 std::unique_ptr<Instrument> p;std::unique_ptr<AlloyEditor> e;
 String script;File shots,home;std::map<String,MemoryBlock> states;std::vector<MidiMessage> incoming;
 std::map<int,std::pair<double,double>> voices;int part=0,ticks=0,age=0,checksSoFar=0;bool started=false,asking=false;String lastAsk;double speed=1;bool routed=false;String liveText;
 // The Linux bridge counts characters where it should count bytes, so everything sent through it stays ASCII.
 static String ascii(const String& s){String out;for(auto c:s)if(c<128)out<<String::charToString(c);else out<<"\\u"<<String::toHexString(int(c)).paddedLeft('0',4);return out;}
 void open(){e.reset(static_cast<AlloyEditor*>(p->createEditor()));e->addToDesktop(0);e->setTopLeftPosition(0,0);e->setVisible(true);started=asking=false;age=0;lastAsk={};}
 void initialise(const String&)override{
  auto args=getCommandLineParameterArray();script=ascii(File(args[0]).loadFileAsString());shots=File(args[1]);shots.createDirectory();
  // A throwaway home folder, so nothing here can read or change real settings.
  home=File::getSpecialLocation(File::tempDirectory).getChildFile("tg-editor-"+Uuid().toString());home.getChildFile(".Trash").createDirectory();setenv("HOME",home.getFullPathName().toRawUTF8(),1);
  part=args.size()>2?args[2].getIntValue():0;fresh();
  open();startTimer(10);
 }
 void fresh(){
  p.reset();TestHiRes::running.clear();voices.clear();world=World{};p=std::make_unique<Instrument>();p->enableAllBuses();p->setRateAndBufferSizeDetails(48000,480);p->prepareToPlay(48000,480);
  p->folder=home.getChildFile("wavs");p->folder.createDirectory();p->set("folder",p->folder.getFullPathName());
 }
 // A Live instrument only sounds while its track really listens to TG Capture and plays back into it.
 bool heard(const std::string& port)const{return port!="virtual"||routed;}
 // The fake clock, notes and synth follow real time while the real message loop and editor run.
 void pump(){
  world.now+=1;const auto now=TestHiRes::running;for(auto* t:now)if(TestHiRes::running.count(t))t->hiResTimerCallback();
  if(++ticks%10)return;
  if(ticks%50==0){liveText=home.getChildFile("live.json").loadFileAsString();routed=false;const auto set=JSON::parse(liveText)["tracks"];if(auto* o=set.getDynamicObject())for(auto& t:o->getProperties())routed|=t.value[0]=="TG Capture J12"&&t.value[1]=="1-TG Capture";}
  AudioBuffer<float> b(2,480);b.clear();MidiBuffer m;for(auto& x:incoming)m.addEvent(x,0);incoming.clear();
  for(auto& port:world.held)if(heard(port.first))for(auto& n:port.second)voices.insert({n.first,{0,0}});
  for(auto& v:voices){int velocity=0;for(auto& port:world.held)if(heard(port.first)){auto it=port.second.find(v.first);if(it!=port.second.end())velocity=it->second;}
   for(int i=0;i<480;++i){v.second.second=velocity?velocity/127.*.1:v.second.second*.9995;const auto x=float(std::sin(v.second.first)*v.second.second);v.second.first+=MathConstants<double>::twoPi*440*std::exp2((v.first-69)/12.)/48000;b.addSample(0,i,x);b.addSample(1,i,x);}}
  if(world.silent)b.clear();
  const ScopedLock lock(p->getCallbackLock());p->processBlock(b,m);
 }
 var answer(const var& q){
  const auto k=q["cmd"].toString();auto out=JSON::parse("{}");auto* d=out.getDynamicObject();
  if(k=="shot")std::system(("import -window root -crop "+String(e->getWidth())+"x"+String(e->getHeight())+"+0+0 +repage '"+shots.getChildFile(q["name"].toString()+".png").getFullPathName()+"'").toRawUTF8());
  if(k=="midi")for(int i=0;i<q["list"].size();++i)incoming.push_back(MidiMessage(int(q["list"][i][0]),int(q["list"][i][1]),int(q["list"][i][2])));
  if(k=="unplug")world.ports.erase("synth");
  if(k=="plug")world.ports.insert("synth");
  if(k=="silent")world.silent=bool(q["on"]);
  if(k=="speed")speed=q["x"];
  if(k=="scale")e->resizeToPercent(int(q["percent"]));
  if(k=="save")p->getStateInformation(states[q["name"].toString()]);
  if(k=="load"){auto& s=states[q["name"].toString()];p->setStateInformation(s.getData(),int(s.getSize()));}
  if(k=="loadOld"){auto m=p->model.clone();m.getDynamicObject()->removeProperty("chordCapture");MemoryOutputStream o;o.writeString(JSON::toString(m,true));p->setStateInformation(o.getData(),int(o.getDataSize()));}
  if(k=="liveStart"){const auto here=File(__FILE__).getParentDirectory();home.getChildFile("Library/Caches").createDirectory();home.getChildFile("live.json").deleteFile();
   std::system(("python3 -B '"+here.getChildFile("fake_live.py").getFullPathName()+"' '"+here.getChildFile("../../J12Live").getFullPathName()+"' '"+home.getFullPathName()+"' > /tmp/fake_live.log 2>&1 &").toRawUTF8());}
  if(k=="live"){auto f=home.getChildFile("live.tmp");f.replaceWithText(JSON::toString(q["do"]));f.moveFileTo(home.getChildFile("live.cmd"));}
  if(k=="input")std::system(("xdotool "+q["do"].toString()).toRawUTF8());
  if(k=="progression"){auto f=p->progressionFolder().getChildFile(q["name"].toString()+".json");f.getParentDirectory().createDirectory();if(q["data"].isObject())f.replaceWithText(JSON::toString(q["data"]));d->setProperty("data",JSON::parse(f));} // edits a saved file behind the editor's back
  if(k=="nudge")p->changed=true; // a background refresh
  if(k=="info"){
   d->setProperty("messages",int(world.log.size()));d->setProperty("sounding",world.sounding());d->setProperty("phase",int(p->phase));d->setProperty("zones",p->model["zones"].size());
   d->setProperty("status",p->status);d->setProperty("learning",p->learnQueue.enabled.load());d->setProperty("capture",p->capturePage);d->setProperty("wavs",p->folder.findChildFiles(File::findFiles,true,"*.wav").size());
   d->setProperty("setup",p->model["captureSetup"]);d->setProperty("live",JSON::parse(liveText));d->setProperty("direct",p->directRevision>=0);d->setProperty("input",p->hwIndex);StringArray other;for(auto& x:world.other)other.add(x);d->setProperty("other",other.joinIntoString("|"));
   d->setProperty("levels",[&]{Array<var> v;for(auto& m:world.log)if(m.velocity)v.add(m.velocity);return v;}());d->setProperty("saved",p->model["chordCapture"]);Array<var> on;for(auto& m:world.log)if(m.velocity)on.add(m.note);d->setProperty("port",world.log.empty()?String():String(world.log.back().port));d->setProperty("notes",on);if(bool(q["clear"])){world.log.clear();world.other.clear();}
   Array<var> z;for(int i=0;i<p->model["zones"].size();++i)z.add(p->model["zones"][i]["root"]);d->setProperty("roots",z);
  }
  return out;
 }
 void run(const String& js){e->browser.evaluateJavascript(js+";0",[](WebBrowserComponent::EvaluationResult){});} // results come back in order, so every call takes one
 void begin(){started=true;run("window.testChecks="+String(checksSoFar)+";window.testPart="+String(part)+";"+script);}
 void timerCallback()override{
  for(int i=0;i<int(10*speed);++i)pump();
  if(++age<120)return;
  if(!started){ // wait for the page
   if(!asking&&age%10==0){asking=true;e->browser.evaluateJavascript("String(!!window.chords13&&document.getElementById('bootStatus').textContent==='Engine ready')",[this](WebBrowserComponent::EvaluationResult r){asking=false;if(auto* v=r.getResult();v&&v->toString()=="true")begin();});}
   return;
  }
  if(asking||age%3)return;asking=true;
  e->browser.evaluateJavascript("JSON.stringify(window.hostAsk||null).replace(/[^ -~]/g,'?')",[this](WebBrowserComponent::EvaluationResult r){
   asking=false;auto* v=r.getResult();if(!v)return;const auto text=v->toString();if(text==lastAsk)return;lastAsk=text;const auto q=JSON::parse(text);if(!q.isObject())return;
   const auto k=q["cmd"].toString();
   if(k=="log"){std::cout<<q["text"].toString()<<std::endl;run("hostAnswer("+q["id"].toString()+",{})");return;}
   if(k=="exit"){std::cout<<q["text"].toString()<<std::endl;home.getChildFile("live.cmd").replaceWithText("{\"op\":\"quit\"}");Thread::sleep(200);home.deleteRecursively();std::_Exit(int(q["code"]));} // the browser process ends with its pipe
   if(k=="reopen"){++part;checksSoFar=q["checks"];const bool renew=q["fresh"];MessageManager::callAsync([this,renew]{e.reset();if(renew)fresh();open();});return;}
   run("hostAnswer("+q["id"].toString()+","+ascii(JSON::toString(answer(q),true))+")");
  });
 }
 void shutdown()override{e.reset();p.reset();}
};
START_JUCE_APPLICATION(App)
