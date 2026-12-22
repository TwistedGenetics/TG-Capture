// J13 chord note timing and note-offs, with a fake clock.
#include "../Source/NoteQueue.h"
#include <cstdlib>
#include <iostream>
#include <limits>
using tg::NoteQueue;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<": " #x "\n";std::exit(1);}}while(0)
struct Sent {double at;int note,velocity;bool operator==(const Sent& o)const{return at==o.at&&note==o.note&&velocity==o.velocity;}};
struct Bench {
 NoteQueue q;double now=0;std::vector<Sent> log;
 auto send(){return [this](int n,int v){log.push_back({now,n,v});};}
 void to(double t,double step=1){while(now<t){now+=step;q.service(now,send());}}
 // Every note-on has exactly one later note-off, and nothing is off without being on.
 void balanced(){
  std::array<int,128> held{};
  for(auto& m:log){held[std::size_t(m.note)]+=m.velocity?1:-1;CHECK(held[std::size_t(m.note)]==0||held[std::size_t(m.note)]==1);}
  for(int n:held)CHECK(n==0);
  CHECK(q.sounding()==0);
 }
};
int main(){
 {Bench b;CHECK(b.q.start({62,65,69,72,76},80,8,400,0));b.q.service(0,b.send());b.to(500);
  const std::vector<Sent> want{{0,62,80},{8,65,80},{16,69,80},{24,72,80},{32,76,80},{400,62,0},{400,65,0},{400,69,0},{400,72,0},{400,76,0}};
  CHECK(b.log==want);CHECK(b.q.finished()&&b.q.clean());b.balanced();}
 // Strum order is the stored order. Zero strum sends together.
 {Bench b;b.q.start({76,52,67},100,5,50,0);b.q.service(0,b.send());b.to(60);CHECK(b.log[0].note==76&&b.log[1].note==52&&b.log[2].note==67);b.balanced();}
 {Bench b;b.q.start({60,64,67},100,0,50,0);b.q.service(0,b.send());CHECK(b.log.size()==3&&b.q.sounding()==3);b.to(60);b.balanced();}
 // Cancel at every millisecond, including mid-strum. Nothing is sent afterwards.
 for(int at=0;at<=60;++at){
  Bench b;b.q.start({60,64,67,71,74,77},90,7,50,0);b.q.service(0,b.send());b.to(at);
  const int on=b.q.sounding();const auto size=b.log.size();b.q.release(b.send());
  CHECK(b.log.size()==size+std::size_t(on));b.balanced();b.q.release(b.send());b.to(300);CHECK(b.log.size()==size+std::size_t(on));CHECK(b.q.finished());
 }
 // A stalled clock: late notes are flagged, and notes past the end are never started.
 {Bench b;b.q.start({60,64,67},90,10,100,0);b.q.service(0,b.send());b.now=60;b.q.service(60,b.send());CHECK(!b.q.clean()&&b.q.sounding()==3);b.to(100);b.balanced();}
 {Bench b;b.q.start({60,64,67},90,10,100,0);b.q.service(0,b.send());b.now=5000;b.q.service(5000,b.send());CHECK(b.log.size()==2&&!b.q.clean());b.balanced();}
 {Bench b;b.q.start({60},90,0,100,0);b.now=100;b.q.service(100,b.send());CHECK(b.log.empty()&&!b.q.clean()&&b.q.finished());}
 {Bench b;b.q.start({60,64,67},90,10,100,0);b.q.service(0,b.send());b.to(100,20);CHECK(b.q.clean());b.balanced();} // 20 ms jitter is tolerated
 // The next chord may repeat notes, but cannot start while this one is held.
 {Bench b;b.q.start({60,64},90,0,100,0);b.q.service(0,b.send());CHECK(!b.q.start({60,67},90,0,100,1));CHECK(b.q.sounding()==2);
  b.to(100);CHECK(b.q.start({60,67},90,0,100,100)&&b.q.clean());b.q.service(100,b.send());b.to(200);b.balanced();}
 // If the port throws, the note still counts as sent and is still released.
 {Bench b;b.q.start({60,64},90,0,100,0);bool threw=false;try{b.q.service(0,[](int,int){throw 1;});}catch(int){threw=true;}
  CHECK(threw&&b.q.sounding()==1);b.q.release(b.send());CHECK((b.log==std::vector<Sent>{{0,60,0}}));CHECK(b.q.sounding()==0);}
 const double nan=std::numeric_limits<double>::quiet_NaN();NoteQueue q;
 CHECK(!q.start({},90,0,100,0)&&!q.start(std::vector<int>(17,60),90,0,100,0)&&!q.start({128},90,0,100,0)&&!q.start({-1},90,0,100,0));
 CHECK(!q.start({60},0,0,100,0)&&!q.start({60},128,0,100,0)&&!q.start({60,61},90,100,100,0)&&!q.start({60},90,0,0,0));
 CHECK(!q.start({60},90,nan,100,0)&&!q.start({60},90,0,nan,0)&&!q.start({60},90,0,100,nan)&&!q.start({60},90,-1,100,0));CHECK(q.finished());
 std::cout<<"Chord note queue passed "<<checks<<" checks\n";
}
