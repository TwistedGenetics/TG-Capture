// J13 staged bank replacement: the old instrument must survive every way a new one can fail.
#include "../Source/BankSwap.h"
#include "../Source/ChordPlan.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
using namespace tg;
using R=BankSwap::Result;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<": " #x "\n";std::exit(1);}}while(0)

static Sample tone(float value,int frames=64){Sample s;s.rate=48000;s.left.assign(std::size_t(frames),value);s.right=s.left;return s;}
struct Bank {std::array<Sample,384> zones;std::array<Region,384> regions;int count=0;};

// The real J12d engine, holding an old three-layer bank on C2, with a fake disk beside it.
struct Rig {
 std::unique_ptr<Engine> engine=std::make_unique<Engine>();
 std::map<std::string,Sample> disk;
 std::uint64_t generation=7;
 int exchanges=0,reads=0;
 Rig(){
  for(int i=0;i<3;++i){
   const float value=.1f*float(i+1);engine->zones[std::size_t(i)]=tone(value);
   auto& r=engine->regions[std::size_t(i)];r.zone=i;r.low=r.high=r.root=48;r.vmin=i==0?1:i==1?57:104;r.vmax=i==0?56:i==1?103:127;
   disk["old "+std::to_string(i)+".wav"]=tone(value);
  }
  engine->nr=3;engine->mappingActive=true;engine->p.norm=false;engine->p.level=1;engine->level=1;
 }
 // Old samples, mapping, files and actual sound are all still there.
 void oldBankIntact(){
  CHECK(exchanges==0);CHECK(engine->nr==3&&engine->mappingActive);
  for(int i=0;i<3;++i){
   const float value=.1f*float(i+1);const auto& z=engine->zones[std::size_t(i)];
   CHECK(z.left==std::vector<float>(64,value)&&z.right==z.left);
   CHECK(disk.at("old "+std::to_string(i)+".wav").left==z.left);
   engine->reset();engine->on(48,float(i==0?40:i==1?80:127)/127.f);
   CHECK(engine->voices[0].region.zone==i&&engine->voices[0].speed==1);
   float l=0,r=0;for(int n=0;n<8;++n)engine->frame(l,r);
   CHECK(l>0&&l==r);
  }
  engine->reset();CHECK(engine->zones[3].size()==0);
 }
};
static chord::Plan newPlan(){
 chord::Row a,b;a.notes={62,65,69,72,76};b.notes={58,62,65,69};
 chord::Settings s;s.passes=2;s.levels={32,80,127};s.firstTrigger=60;
 auto p=chord::make({a,b},s);CHECK(p.ok()&&p.takes.size()==12);return p;
}
static std::string name(int take){return "new "+std::to_string(take)+".wav";}
static float value(int take){return .2f+.01f*float(take);}
static void record(BankSwap& swap,Rig& rig,int takes){
 for(int i=swap.next(),end=i+takes;i<end;++i){rig.disk[name(i)]=tone(value(i));CHECK(swap.accept(name(i),64,48000)==R::ok);}
}
static R commit(BankSwap& swap,Rig& rig,const chord::Plan& plan,int failRead=-1,int throwRead=-1,int assembly=0,bool lateChange=false){
 rig.reads=0;
 return swap.commit<Bank>(rig.generation,
  [&](const StagedTake& t,Sample& s){
   const int at=rig.reads++;rig.engine->reset();
   if(at==throwRead)throw std::bad_alloc();
   if(at==failRead||!rig.disk.count(t.file))return false;
   s=rig.disk[t.file];return true;
  },
  [&](std::vector<LoadedTake>&& takes,Bank& bank){
   if(assembly==1)return false;
   if(assembly==2)throw std::bad_alloc();
   if(assembly==3)throw std::runtime_error("mapping");
   for(auto& t:takes){
    const auto& take=plan.takes[std::size_t(t.source.index)];const auto& k=plan.keys[std::size_t(take.key)];const auto& v=plan.layers[std::size_t(take.layer)];
    auto& r=bank.regions[std::size_t(bank.count)];r.zone=bank.count;r.low=k.low;r.high=k.high;r.root=k.trigger;r.vmin=v.vlo;r.vmax=v.vhi;
    bank.zones[std::size_t(bank.count++)]=std::move(t.sample);
   }
   if(lateChange)++rig.generation; // the host recalls a project just before the exchange
   return true;
  },
  [&](Bank& bank,std::uint64_t expected)noexcept{
   if(rig.generation!=expected)return false;
   rig.engine->reset();std::swap(rig.engine->zones,bank.zones);std::swap(rig.engine->regions,bank.regions);std::swap(rig.engine->nr,bank.count);
   ++rig.generation;++rig.exchanges;return true;
  });
}

int main(){
 const auto plan=newPlan();const int takes=int(plan.takes.size());
 // Replacing a loaded instrument needs a yes. An empty one does not.
 {Rig rig;BankSwap s;CHECK(s.begin(takes,7,true,false)==R::needsConfirmation&&s.state()==BankSwap::State::idle);
  CHECK(s.accept("x.wav",64,48000)==R::notRecording);CHECK(commit(s,rig,plan)==R::notRecording);rig.oldBankIntact();
  CHECK(s.begin(takes,7,false,false)==R::ok);CHECK(s.begin(takes,7,false,false)==R::busy);}
 {BankSwap s;CHECK(s.begin(0,7,false,false)==R::invalid&&s.begin(385,7,false,false)==R::invalid&&s.begin(384,7,false,false)==R::ok);}

 // Cancelling, a failed recording, a full disk, a lost route and closing the editor all end in abandon().
 // Try it after every possible number of takes. Recorded WAVs stay too.
 for(int done=0;done<=takes;++done){
  Rig rig;BankSwap s;CHECK(s.begin(takes,rig.generation,true,true)==R::ok);
  record(s,rig,done);CHECK(s.next()==done);rig.oldBankIntact(); // still playable while recording
  s.abandon();rig.oldBankIntact();
  CHECK(s.files().size()==std::size_t(done)&&rig.disk.size()==std::size_t(3+done));
  CHECK(commit(s,rig,plan)==R::notRecording);rig.oldBankIntact();
  // A later attempt starts clean and can succeed.
  CHECK(s.begin(takes,rig.generation,true,true)==R::ok&&s.files().empty()&&s.next()==0);record(s,rig,takes);CHECK(commit(s,rig,plan)==R::ok);
 }
 // An unfinished bank cannot be committed, and asking does not lose the takes so far.
 {Rig rig;BankSwap s;s.begin(takes,7,true,true);record(s,rig,takes-1);CHECK(commit(s,rig,plan)==R::incomplete);rig.oldBankIntact();
  CHECK(s.state()==BankSwap::State::recording);record(s,rig,1);CHECK(s.complete()&&commit(s,rig,plan)==R::ok);}

 // Every take can be missing, short, damaged, silent or too big for memory when read back.
 for(int bad=0;bad<takes;++bad)for(int kind=0;kind<9;++kind){
  Rig rig;BankSwap s;s.begin(takes,7,true,true);record(s,rig,takes);auto& f=rig.disk[name(bad)];R want=R::mismatch;
  if(kind==0){want=R::unreadable;rig.disk.erase(name(bad));}
  if(kind==1)f=tone(value(bad),63);
  if(kind==2)f.right.pop_back();
  if(kind==3)f.rate=44100;
  if(kind==4){f.left[20]=std::numeric_limits<float>::quiet_NaN();want=R::damaged;}
  if(kind==5){f.right[63]=std::numeric_limits<float>::infinity();want=R::damaged;}
  if(kind==6){f=tone(0);want=R::damaged;}
  if(kind==7)want=R::unreadable;
  if(kind==8)want=R::outOfMemory;
  const auto files=rig.disk.size();
  CHECK(commit(s,rig,plan,kind==7?bad:-1,kind==8?bad:-1)==want);
  rig.oldBankIntact();CHECK(rig.disk.size()==files&&s.state()==BankSwap::State::idle&&s.files().size()==std::size_t(takes));
 }
 // A take accepted right at J12d's silence limit must not fail here after 24-bit rounding.
 {Rig rig;BankSwap s;s.begin(takes,7,true,true);record(s,rig,takes);rig.disk[name(0)]=tone(.0000999f);CHECK(commit(s,rig,plan)==R::ok);}
 // Failure while building the mapping.
 {const R want[]={R::ok,R::assemblyFailed,R::outOfMemory,R::assemblyFailed};
  for(int kind=1;kind<4;++kind){Rig rig;BankSwap s;s.begin(takes,7,true,true);record(s,rig,takes);CHECK(commit(s,rig,plan,-1,-1,kind)==want[kind]);rig.oldBankIntact();}}
 // A project or preset recalled during the run wins, whether early or at the last moment.
 {Rig rig;BankSwap s;s.begin(takes,7,true,true);record(s,rig,takes);++rig.generation;CHECK(commit(s,rig,plan)==R::instrumentChanged&&rig.reads==0);rig.oldBankIntact();}
 {Rig rig;BankSwap s;s.begin(takes,7,true,true);record(s,rig,takes);CHECK(commit(s,rig,plan,-1,-1,0,true)==R::instrumentChanged);rig.oldBankIntact();}

 // Bad results are never staged.
 {Rig rig;BankSwap s;s.begin(2,7,true,true);
  CHECK(s.accept("",64,48000)==R::invalid&&s.accept("a.wav",3,48000)==R::invalid&&s.accept("a.wav",64,0)==R::invalid);
  CHECK(s.accept("a.wav",64,std::numeric_limits<double>::quiet_NaN())==R::invalid&&s.next()==0);
  CHECK(s.accept("a.wav",64,48000)==R::ok&&s.accept("a.wav",64,48000)==R::invalid&&s.next()==1);
  CHECK(s.skip()==R::ok&&s.skip()==R::invalid&&s.accept("b.wav",64,48000)==R::invalid);}
 // Skipping everything keeps the old bank. Skipping one take keeps the others on their own keys.
 {Rig rig;BankSwap s;s.begin(takes,7,true,true);for(int i=0;i<takes;++i)s.skip();CHECK(commit(s,rig,plan)==R::nothingRecorded);rig.oldBankIntact();}
 {Rig rig;BankSwap s;s.begin(takes,7,true,true);record(s,rig,4);s.skip();record(s,rig,takes-5);CHECK(commit(s,rig,plan)==R::ok);
  CHECK(rig.engine->nr==takes-1&&rig.engine->zones[4].left[0]==value(5)&&rig.engine->regions[4].root==61&&rig.engine->regions[4].vmin==104);}

 // Success swaps once, plays the new bank and leaves the old WAVs alone.
 {Rig rig;BankSwap s;CHECK(s.begin(takes,7,true,true)==R::ok);record(s,rig,takes);CHECK(s.complete());rig.oldBankIntact();
  CHECK(commit(s,rig,plan)==R::ok);CHECK(rig.exchanges==1&&rig.engine->nr==takes&&s.state()==BankSwap::State::idle);
  for(int i=0;i<takes;++i){
   rig.engine->reset();rig.engine->on(60+i/3,float(i%3==0?40:i%3==1?80:127)/127.f);
   CHECK(rig.engine->voices[0].region.zone==i&&rig.engine->voices[0].speed==1&&rig.engine->voices[1].note<0);
   CHECK(rig.engine->zones[std::size_t(i)].left[0]==value(i));
  }
  rig.engine->reset();rig.engine->on(48,1);CHECK(rig.engine->voices[0].note<0);
  for(int i=0;i<3;++i)CHECK(rig.disk.count("old "+std::to_string(i)+".wav")==1);
  CHECK(commit(s,rig,plan)==R::notRecording&&rig.exchanges==1);}
 std::cout<<"Staged bank replacement passed "<<checks<<" checks: cancel, recording, disk, memory, recall and success\n";
}
