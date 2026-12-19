#include "../Source/Engine.h"
#include <iostream>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL line "<<__LINE__<<" "<<#x<<"\n";std::exit(1);}}while(false)
int main(){
 CHECK(tg::Recorder::permitsInputMonitoring(true,false));
 CHECK(!tg::Recorder::permitsInputMonitoring(false,false));
 CHECK(!tg::Recorder::permitsInputMonitoring(true,true));
 CHECK(!tg::Recorder::permitsInputMonitoring(false,true));
 CHECK(tg::Recorder::autoInputMonitoring(true,false,false)); // enter external Capture
 CHECK(tg::Recorder::autoInputMonitoring(true,true,true));  // no change
 CHECK(!tg::Recorder::autoInputMonitoring(true,true,false)); // manual mute remains
 CHECK(!tg::Recorder::autoInputMonitoring(false,true,true)); // leave Capture
 CHECK(!tg::Recorder::autoInputMonitoring(false,false,false));
 CHECK(tg::Recorder::autoInputMonitoring(true,false,false)); // return to Capture
 for(auto mode:{tg::Recorder::idle,tg::Recorder::armed,tg::Recorder::manual,tg::Recorder::automatic,tg::Recorder::ready}){
    CHECK(tg::Recorder::blocksIncomingMidi(true,false,mode));
    CHECK(tg::Recorder::blocksIncomingMidi(false,false,mode)==(mode!=tg::Recorder::idle));
    CHECK(!tg::Recorder::blocksIncomingMidi(true,true,mode));
    CHECK(!tg::Recorder::blocksIncomingMidi(false,true,mode));
    CHECK(tg::Recorder::externalCaptureActive(false,mode)==(mode!=tg::Recorder::idle));
    CHECK(!tg::Recorder::externalCaptureActive(true,mode));
 }
 for(double rate:{44100.,48000.,96000.}){
    tg::Engine e;e.sr=rate;e.wave.rate=48000;
    for(int n=0;n<48000;n++)e.wave.left.push_back(.5f*std::sin(n*.03425));
    e.wave.right=e.wave.left;e.wave.analyse();auto original=e.wave.left;
    auto tick=[&](int n){float l,r;while(n--){e.frame(l,r);CHECK(std::isfinite(l)&&l==r);}};
    tick(2000);CHECK(e.reads==0);
    auto& v=e.voices[0];
    e.on(60,1);tick(int(rate/4));CHECK(std::abs(v.pos-12000)<.01);
    e.off(60);tick(int(rate*.021));CHECK(v.note<0);
    e.on(72,1);tick(int(rate/4));CHECK(std::abs(v.pos-24000)<.01);e.reset();
    for(int mode:{1,2}){
        e.p.mode=mode;e.p.through=true;e.on(60,1);tick(int(rate*.6));
        CHECK(std::abs(v.pos-(mode==1?16800:19198))<3);
        CHECK(v.dir==(mode==1?1:-1));
        for(int i=0;i<rate*3;i++){tick(1);CHECK(v.pos>=12000&&v.pos<24000);}
        e.off(60);tick(int(rate*.4));CHECK(v.pos>24000);tick(int(rate));CHECK(v.note<0);
        e.p.through=false;e.p.release=1000;e.on(60,1);tick(int(rate));e.off(60);
        tick(int(rate/2));CHECK(v.pos>=12000&&v.pos<24000&&std::abs(v.amp-.5)<.002);
        tick(int(rate*.51));CHECK(v.note<0);
    }
    e.p.one=true;e.on(60,1);e.off(60);tick(int(.7*rate));CHECK(v.pos>24000);tick(int(rate));CHECK(v.note<0);
    e.p.one=false;e.on(60,1,0,true);tick(int(rate)+5);CHECK(v.note<0);
    e.p.filter=true;e.p.depth=1;e.p.release=20;
    for(int i=0;i<128;i++){e.on(60,1);e.p.cutoff=i%2?40:18000;tick(100);e.off(60);}
    tick(int(rate*.1));for(auto x:e.voices)CHECK(x.note<0);
    for(int i=0;i<8;i++)e.on(i+48,1);tick(20);for(int i=0;i<8;i++)CHECK(e.voices[i].note>=0);
    for(int i=8;i<tg::Engine::maxVoices;i++)CHECK(e.voices[i].note<0);
    e.reset();e.p.limit=32;
    for(int i=0;i<32;i++)e.on(i+36,1);
    for(auto& x:e.voices)CHECK(x.note>=0);
    e.on(90,1);CHECK(e.voices[0].note==90);
    tick(32);e.reset();e.p.limit=8;
    // Mapped sample playback must not depend on the presence of a main WAV.
    e.zones[0]=e.wave;e.wave={};e.nr=1;e.regions[0].zone=0;
    e.on(60,1);CHECK(e.voices[0].note==60);tick(32);e.reset();
    const auto savedUnison=e.p.unison;e.p.unison=1;
    for(int i=0;i<4;++i){e.regions[i]=e.regions[0];e.zones[i]=e.zones[0];e.regions[i].zone=i;e.regions[i].vmin=1+i*20;}
    e.nr=4;e.on(60,1);CHECK(e.voices[2].region.zone==2&&e.voices[3].note==-1);
    CHECK(e.voices[0].group==e.voices[2].group);e.on(60,1);e.off(60);
    CHECK(!e.voices[0].held&&!e.voices[2].held&&e.voices[3].held);e.off(60);CHECK(!e.keys());
    e.reset();e.on(60,10.f/127);CHECK(e.voices[0].held&&!e.voices[1].held);
    e.reset();e.p.unison=4;e.on(60,1);CHECK(e.voices[5].region.zone==2&&!e.voices[6].held);
    e.reset();e.p.unison=savedUnison;
    e.wave=e.zones[0];e.nr=0;
    CHECK(e.wave.left==original);
    e.reset();e.p.limit=8;e.p.unison=4;e.p.mode=0;e.on(60,1);e.p.unison=1;e.off(60);
    for(auto& x:e.voices)CHECK(!x.held);
    e.reset();e.mappingActive=true;e.nr=0;e.on(60,1);CHECK(e.voices[0].note<0);
    e.mappingActive=false;e.p.mode=1;e.p.one=true;e.p.xf=4;e.on(60,1,0,true,true);
    for(int i=0;i<rate;i++){tick(1);CHECK(e.voices[0].note>=0&&e.voices[0].pos>=11999&&e.voices[0].pos<24001);}
    e.reset();e.p.one=false;e.p.xf=0;

    tg::Recorder rec;rec.setup(rate);
    for(int i=0;i<rate;i++)rec.frame(0,0,.1,.01);
    rec.mode=tg::Recorder::armed;rec.frame(.2,.3,.1,.01);
    for(int i=0;i<rate/2;i++)rec.frame(0,0,.1,.01);
    CHECK(rec.mode==tg::Recorder::ready&&rec.length==rec.pre+1+rec.hold);
    CHECK(rec.l[rec.first+rec.pre]==.2f);
    std::cout<<rate<<" Hz PASS\n";
 }
}


