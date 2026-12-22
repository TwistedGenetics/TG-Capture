// Prints everything observable from the existing Notes sampler. Build it against J12d and against the
// working copy, then compare the two outputs. They must be identical.
#include "HostRig.h"
static var request(String port){
 auto a=JSON::parse(R"({"title":"Trace","channel":3,"low":48,"high":60,"step":6,"levels":[40,110],"hold":0.3,"tail":0.2,"gap":0.1,"norm":2,"trim":true,"loop":true})");
 a.getDynamicObject()->setProperty("port",port);return a;
}
static void show(Rig& r,const char* title){
 auto clean=[&](String s){return s.replace(r.dir.getFullPathName(),"DIR");};
 std::cout<<"== "<<title<<"\nstatus "<<clean(r.p->status)<<"\nphase "<<int(r.p->phase)<<" sounding "<<world.sounding()<<" open "<<world.open<<" time "<<world.now<<"\n";
 for(auto& m:world.log)std::cout<<m.at<<" "<<m.port<<" "<<m.channel<<" "<<m.note<<" "<<m.velocity<<"\n";
 for(auto& m:world.other)std::cout<<"other "<<m<<"\n";
 auto files=r.dir.findChildFiles(File::findFiles,true);files.sort();
 for(auto& f:files){MemoryBlock b;f.loadFileAsData(b);std::cout<<clean(f.getFullPathName())<<" "<<b.getSize()<<" "<<tg::archive::hash(static_cast<const uint8_t*>(b.getData()),b.getSize())<<"\n";}
 auto model=r.p->model.clone();
 std::cout<<clean(JSON::toString(model,true))<<"\n";
 for(auto& z:r.p->engine.zones)if(z.size())std::cout<<z.size()<<" "<<z.rate<<" "<<z.gain<<"\n";
 for(int i=0;i<r.p->engine.nr;++i){auto& q=r.p->engine.regions[size_t(i)];std::cout<<q.zone<<" "<<q.low<<" "<<q.high<<" "<<q.root<<" "<<q.vmin<<" "<<q.vmax<<" "<<q.a<<" "<<q.b<<" "<<q.gain<<" "<<q.loop<<" "<<q.hi<<" "<<q.tune<<"\n";}
 std::cout<<"mode "<<int(r.p->rec.mode)<<" main "<<r.p->engine.wave.size()<<" pages "<<r.p->capturePage<<"\n";
}
static void live(Rig& r,String route){
 r.p->virtual12=TestMidiOutput::createNewDevice("TG Capture J12");r.p->midiRoute12=route;r.p->directRevision=5;
 r.p->liveDispatch=[](var q){std::cout<<"live "<<JSON::toString(q,true)<<" at "<<world.now<<" sounding "<<world.sounding()<<"\n";};
}
int main(){
 ScopedJuceInitialiser_GUI gui;std::cout.precision(12);
 {Rig r;r.p->startBank(request("synth"),false);r.finish();show(r,"hardware");
  r.p->startBank(request("synth"),false);show(r,"refused with a bank loaded");
  {const ScopedLock lock(r.p->getCallbackLock());r.p->discardInstrument("capture");}show(r,"discard");}
 {Rig r;live(r,"virtual");r.p->startBank(request("@live11"),false);r.finish();show(r,"live virtual");}
 {Rig r;live(r,"iac");r.p->startBank(request("@live11"),false);r.finish();show(r,"live iac");}
 {Rig r;live(r,"virtual");r.p->startBank(request("@live11"),false);r.run(150);r.p->directRevision=6;r.finish();show(r,"live route lost");}
 {Rig r;live(r,"none");r.p->startBank(request("@live11"),false);show(r,"live unavailable");}
 {Rig r;r.p->startBank(request("missing"),false);show(r,"no port");}
 {Rig r;auto a=request("synth");a.getDynamicObject()->setProperty("hold",80);r.p->startBank(a,false);show(r,"bad settings");}
 {Rig r;r.p->startBank(request("synth"),true);r.run(100);show(r,"test on");r.finish();show(r,"test off");}
 {Rig r;r.p->startBank(request("synth"),false);r.run(900);r.p->autoControl("cancel");show(r,"cancel");}
 {Rig r;r.p->startBank(request("synth"),false);r.run(200);r.p->autoControl("pause");r.run(2000);show(r,"paused");r.p->autoControl("retry");r.finish();show(r,"resumed");}
 {Rig r;world.silent=true;r.p->startBank(request("synth"),false);r.run(1500);show(r,"silence");world.silent=false;r.p->autoControl("skip");r.finish();show(r,"skipped");}
 {Rig r;world.loud=true;r.p->startBank(request("synth"),false);r.run(1500);show(r,"clipping");world.loud=false;r.p->autoControl("retry");r.finish();show(r,"retried");}
 {Rig r;r.p->startBank(request("synth"),false);r.run(100);world.audioRunning=false;r.finish();show(r,"audio stopped");}
 {Rig r;r.p->startBank(request("synth"),false);r.finish();MemoryBlock state;r.p->getStateInformation(state);
  Rig q;q.p->setStateInformation(state.getData(),int(state.getSize()));std::cout<<"state "<<q.p->model["zones"].size()<<" "<<q.p->engine.nr<<" "<<q.p->engine.zones[3].size()<<"\n";}
}
