// J13 MIDI Learn: the queue between threads, and what counts as one finished chord.
#include "../Source/MidiLearn.h"
#include <cstdlib>
#include <iostream>
#include <thread>
using V=std::vector<int>;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<": " #x "\n";std::exit(1);}}while(0)
int main(){
 {tg::LearnQueue q;int t,a,b;CHECK(!q.pop(t,a,b));q.push(0x93,60,90);q.push(0xe0,1,2);q.push(0xb0,1,90);q.push(0xb0,64,127);q.push(0x80,60,0);q.push(0xc0,5,0); // only notes, sustain and all-notes-off
  CHECK(q.pop(t,a,b)&&t==0x90&&a==60&&b==90);CHECK(q.pop(t,a,b)&&t==0xb0&&a==64&&b==127);CHECK(q.pop(t,a,b)&&t==0x80);CHECK(!q.pop(t,a,b)&&!q.takeLost());
  for(int i=0;i<256;++i)q.push(0x90,i&127,1);
  CHECK(!q.takeLost());q.push(0x90,1,1);CHECK(q.takeLost()&&!q.takeLost());for(int i=0;i<256;++i)CHECK(q.pop(t,a,b)&&a==(i&127));CHECK(!q.pop(t,a,b));
  q.push(0x90,1,1);q.drain();CHECK(!q.pop(t,a,b));}
 // Two threads, in order, nothing torn.
 {tg::LearnQueue q;std::thread audio([&]{for(int i=0;i<200000;++i){while(true){q.push(0x90,i&127,(i>>7)&127);if(!q.takeLost())break;std::this_thread::yield();}}});
  for(int i=0;i<200000;){int t,a,b;if(!q.pop(t,a,b)){std::this_thread::yield();continue;}if(a!=(i&127)||b!=((i>>7)&127))CHECK(false);++i;}audio.join();CHECK(true);}
 const auto on=[](tg::ChordLearner& c,int n){return c.feed(0x90,n,90);};const auto off=[](tg::ChordLearner& c,int n){return c.feed(0x80,n,0);};const auto pedal=[](tg::ChordLearner& c,bool d){return c.feed(0xb0,64,d?127:0);};
 {tg::ChordLearner c;c.clear();CHECK(!c.complete()&&c.notes().empty());CHECK(on(c,67)&&on(c,50)&&on(c,60));CHECK((c.notes()==V{67,50,60}));off(c,67);off(c,50);CHECK(!c.complete());off(c,60);CHECK(c.complete()&&(c.notes()==V{67,50,60}));
  on(c,40);CHECK(!c.complete()&&(c.notes()==V{40}));c.feed(0x90,40,0);CHECK(c.complete());} // note-on at velocity 0 is a release, and a new chord replaces the last
 {tg::ChordLearner c;c.clear();pedal(c,true);on(c,60);off(c,60);on(c,64);off(c,64);CHECK(!c.complete()&&(c.notes()==V{60,64}));on(c,60);off(c,60);CHECK((c.notes()==V{60,64}));CHECK(pedal(c,false)&&c.complete());}
 {tg::ChordLearner c;c.clear();on(c,60);pedal(c,true);pedal(c,false);CHECK(!c.complete());off(c,60);CHECK(c.complete());} // pedal up while a key is still down
 {tg::ChordLearner c;c.clear();CHECK(!pedal(c,true)&&!pedal(c,false)&&!c.complete());CHECK(off(c,60)&&!c.complete());} // nothing played yet
 {tg::ChordLearner c;c.clear();pedal(c,true);on(c,60);on(c,64);c.feed(0xb0,123,0);CHECK(c.complete()&&(c.notes()==V{60,64}));} // all notes off ends the chord
 {tg::ChordLearner c;c.clear();for(int i=0;i<16;++i)on(c,40+i);CHECK(!c.tooMany());on(c,70);CHECK(c.tooMany()&&c.notes().size()==16);for(int i=0;i<128;++i)off(c,i);CHECK(!c.complete());on(c,50);CHECK(!c.tooMany());off(c,50);CHECK(c.complete());}
 std::cout<<"MIDI Learn passed "<<checks<<" checks\n";
}
