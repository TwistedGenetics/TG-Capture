#include "../Source/Engine.h"
#include <iostream>
#define TEST(x) if(!(x)){std::cerr<<"FAIL "<<__LINE__<<"\n";return 1;}
int main(){
 for(double rate:{44100.,48000.,96000.})for(bool one:{true,false})for(bool rev:{true,false})for(int shape=0;shape<3;shape++){
  tg::Engine e;e.sr=rate;e.p.one=one;e.wave.rate=rate;
  e.wave.left.assign(int(rate*30/172),.5f);e.wave.right=e.wave.left;
  auto& r=e.regions[0];e.nr=1;r.reverse=rev;r.low=r.high=r.root=60;
  r.tail.decayMs=60;r.tail.curve=shape;
  float l=0,rr=0;
  e.on(60,1);for(int j=0;j<rate*.070;j++){e.frame(l,rr);TEST(l==rr&&std::isfinite(l));if(j==int(rate*.004)) {TEST(l>0)}}
  TEST(l==0&&e.voices[0].note<0)
  e.reset();r.tail.decayMs=0;r.tail.length=50;e.on(60,1);
  for(int i=0;i<rate*.08;i++)e.frame(l,rr);
  TEST(l>0)
  for(int i=0;i<rate*.012;i++)e.frame(l,rr);
  TEST(l==0&&e.voices[0].note<0)
  e.reset();r.tail={};e.on(60,1);for(int i=0;i<rate*.16;i++)e.frame(l,rr);
  TEST(l>0)
  e.reset();r.tail.decayMs=60;e.on(60,1,0,true,false,&r);
  for(int i=0;i<rate*.07;i++)e.frame(l,rr);
  TEST(l==0)
 }
 tg::HitTail t;t.decayMs=60;TEST(t.gain(4,174)==1)
 t.protect=false;TEST(t.gain(30,174)==.5)
 t.curve=1;TEST(t.gain(30,174)<.2)
 t.curve=2;TEST(t.gain(30,174)>.7)
 std::cout<<"36 tail playback combinations passed\n";
}
