// J13 chord note timing and note-offs, with a fake clock.
#include "../Source/NoteQueue.h"
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <limits>
using tg::NoteQueue;
static int checks=0;
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<": " #x "\n";std::exit(1);}}while(0)
struct Sent {double at;int note,velocity;bool operator==(const Sent& o)const{return at==o.at&&note==o.note&&velocity==o.velocity;}};
struct Bench {
 NoteQueue q;double now=0;std::vector<Sent> log;
 int sends=0,slowSend=-1,deadSend=-1;double slow=0; // one message can block the port, or have nowhere to go
 auto clock(){return [this]{return now;};}
 auto send(){return [this](int n,int v){const int i=sends++;log.push_back({now,n,v});if(i==slowSend)now+=slow;return i!=deadSend;};}
 void service(){q.service(clock(),send());}
 void to(double t,double step=1){while(now<t){now+=step;service();}}
 void at(double t){now=t;service();}
 // Every note-on has exactly one later note-off, and nothing is off without being on.
 void balanced(){
  std::array<int,128> held{};
  for(auto& m:log){held[std::size_t(m.note)]+=m.velocity?1:-1;CHECK(held[std::size_t(m.note)]==0||held[std::size_t(m.note)]==1);}
  for(int n:held)CHECK(n==0);
  CHECK(q.sounding()==0);
 }
};
int main(){
 {Bench b;CHECK(b.q.finished()&&!b.q.complete());CHECK(b.q.start({62,65,69,72,76},80,8,400,0));CHECK(b.q.begin()==0&&b.q.end()==400);b.service();CHECK(!b.q.finished()&&!b.q.complete());b.to(399);CHECK(!b.q.finished()&&!b.q.complete());b.to(500);
  const std::vector<Sent> want{{0,62,80},{8,65,80},{16,69,80},{24,72,80},{32,76,80},{400,62,0},{400,65,0},{400,69,0},{400,72,0},{400,76,0}};
  CHECK(b.log==want);CHECK(b.q.finished()&&b.q.complete());b.balanced();b.q.release(b.send());CHECK(b.q.complete()&&b.log==want);} // tidying up afterwards changes nothing
 // Strum order is the stored order. Zero strum sends together.
 {Bench b;b.q.start({76,52,67},100,5,50,0);b.service();b.to(60);CHECK(b.log[0].note==76&&b.log[1].note==52&&b.log[2].note==67);b.balanced();}
 {Bench b;b.q.start({60,64,67},100,0,50,0);b.service();CHECK(b.log.size()==3&&b.q.sounding()==3);b.to(60);b.balanced();}
 // Cancel at every millisecond, including mid-strum. Nothing is sent afterwards, and it never counts as complete.
 for(int at=0;at<50;++at){
  Bench b;b.q.start({60,64,67,71,74,77},90,7,50,0);b.service();b.to(at);
  const int on=b.q.sounding();const auto size=b.log.size();b.q.release(b.send());
  CHECK(b.log.size()==size+std::size_t(on));b.balanced();CHECK(b.q.finished()&&!b.q.complete());
  b.q.release(b.send());b.to(300);CHECK(b.log.size()==size+std::size_t(on)&&!b.q.complete());
 }

 // Review 2, case 1: a 500 ms chord released at 900 ms is not complete. Nor is any release over 25 ms late.
 {Bench b;b.q.start({60,64},90,0,500,0);b.service();b.at(900);CHECK(b.q.finished()&&!b.q.complete());b.balanced();}
 for(int late=0;late<=400;++late){Bench b;b.q.start({60,64,67},90,8,500,0);b.service();b.to(499);b.at(500+late);CHECK(b.q.finished()&&b.q.complete()==(late<=25));b.balanced();}
 // The same for each note-on.
 for(int note=0;note<4;++note)for(int late=0;late<=60;++late){
  Bench b;b.q.start({60,64,67,71},90,100,500,0);if(note){b.service();b.to(100*note-1);}b.at(100*note+late);b.to(520);CHECK(b.q.complete()==(late<=25));CHECK(b.log.size()==8);b.balanced();}
 // A port that blocks while one message is sent makes the note-on or note-off late just the same.
 for(int slow=0;slow<8;++slow)for(double ms:{0.,10.,24.,26.,90.,400.}){
  Bench b;b.slowSend=slow;b.slow=ms;b.q.start({60,64,67,71},90,30,200,0);b.service();b.to(1000);
  CHECK(b.q.complete()==(ms<=25));b.balanced();}
 // If the port blocks until the chord should be over, the remaining notes are never started.
 {Bench b;b.slowSend=0;b.slow=150;b.q.start({60,64,67},90,0,100,0);b.service();CHECK(b.log.size()==2&&b.q.finished()&&!b.q.complete());b.balanced();}
 // A message with nowhere to go means the chord was not sent.
 for(int dead=0;dead<8;++dead){Bench b;b.deadSend=dead;b.q.start({60,64,67,71},90,30,200,0);b.service();b.to(300);CHECK(b.q.finished()&&!b.q.complete());CHECK(b.q.sounding()==0);}

 // Humanise: each note has its own delay and softness. The order is the order they sound, and equal times keep the strum order.
 {Bench b;CHECK(b.q.start({60,64,67,71},100,10,200,0,{0,15,0,2},{0,20,50,7}));b.service();b.to(250);
  const std::vector<Sent> want{{0,60,100},{20,67,50},{25,64,80},{32,71,93},{200,60,0},{200,67,0},{200,64,0},{200,71,0}};CHECK(b.log==want);CHECK(b.q.complete());b.balanced();}
 {Bench b;b.q.start({76,52,67},90,5,60,0,{0,0,0},{0,0,0});b.service();b.to(80);Bench c;c.q.start({76,52,67},90,5,60,0);c.service();c.to(80);CHECK(b.log==c.log);} // all zero is the same as none
 {Bench b;b.q.start({60,64,67},90,0,60,0,{5,5,5},{});b.service();CHECK(b.log.empty());b.to(5);CHECK(b.log.size()==3&&b.log[0].note==60&&b.log[2].note==67);b.to(80);b.balanced();}
 for(int v=1;v<=127;++v)for(int soft=0;soft<=50;++soft){Bench b;CHECK(b.q.start({60},v,0,20,0,{0},{soft}));b.service();CHECK(b.log.size()==1&&b.log[0].velocity>=1&&b.log[0].velocity<=v);b.to(30);b.balanced();}
 for(int at=0;at<60;++at){Bench b;b.q.start({60,64,67,71},90,5,80,0,{0,30,2,9},{0,5,9,1});b.service();b.to(at);b.q.release(b.send());b.balanced();const auto n=b.log.size();b.to(200);CHECK(b.log.size()==n&&!b.q.complete());}
 for(int note=1;note<4;++note)for(double ms:{0.,25.,26.,200.}){Bench b;b.slowSend=note;b.slow=ms;b.q.start({60,64,67,71},90,40,400,0,{0,20,0,20},{0,0,0,0});b.service();b.to(900);CHECK(b.q.complete()==(ms<=25));b.balanced();}
 {Bench b;CHECK(!b.q.start({60,64},90,0,100,0,{0},{0,0}));CHECK(!b.q.start({60,64},90,0,100,0,{0,0},{0}));CHECK(!b.q.start({60,64},90,0,100,0,{0,100},{}));CHECK(!b.q.start({60,64},90,0,100,0,{0,-1},{}));CHECK(!b.q.start({60,64},90,0,100,0,{},{0,51}));CHECK(!b.q.start({60,64},90,0,100,0,{},{0,-1}));CHECK(b.log.empty());}

 // Review 2, case 2: ending the chord before the last strummed note must never look complete.
 // Strums that finish just inside the hold, judged from every quarter of a millisecond around the end.
 for(double strum:{90.,97.,99.,99.75})for(double stop=95;stop<=103;stop+=.25){
  Bench b;b.q.start({60,64},90,strum,100,0);b.service();b.to(stop,.25);const bool own=stop>=100;CHECK(b.q.finished()==own);
  b.q.release(b.send());CHECK(b.q.complete()==own);b.balanced();if(b.q.complete())CHECK(b.log.size()==4&&b.log[1].at==strum);}
 // If the clock skips over the last onset and the end together, that note is never started.
 for(double strum:{50.,90.,99.,99.75}){Bench b;b.q.start({60,64},90,strum,100,0);b.service();b.at(101);CHECK(b.log.size()==2&&b.q.finished()&&!b.q.complete());b.balanced();}
 // Whatever the timer does, complete means every note was on and off within 25 ms of its time.
 std::uint32_t seed=13;auto pick=[&](int n){seed=seed*1664525u+1013904223u;return int((seed>>8)%std::uint32_t(n));};int good=0,bad=0;
 for(int n=0;n<20000;++n){
  Bench b;const int notes=1+pick(16);const double strum=pick(12),hold=strum*(notes-1)+1+pick(200);std::vector<int> chord;for(int i=0;i<notes;++i)chord.push_back(40+i);
  const double begin=1000;b.now=begin+(pick(4)?0:pick(60));b.slowSend=pick(4)?-1:pick(32);b.slow=pick(80);b.q.start(chord,90,strum,hold,begin);b.service();
  const int cancel=pick(10)?100000:pick(300);for(int t=0;t<2000&&!b.q.finished();++t){b.now+=pick(30)?1:pick(80);b.service();if(b.now-begin>cancel)b.q.release(b.send());}
  CHECK(b.q.finished());b.balanced();
  bool right=b.log.size()==std::size_t(2*notes);
  if(right)for(int i=0;i<notes;++i)right=right&&b.log[std::size_t(i)].at-(begin+strum*i)<=25&&b.log[std::size_t(i)].at>=begin+strum*i&&b.log[std::size_t(notes+i)].at-(begin+hold)<=25&&b.log[std::size_t(notes+i)].at>=begin+hold;
  if(b.q.complete()){++good;CHECK(right);}else ++bad;
 }
 CHECK(good>1000&&bad>1000);
 {Bench b;b.q.start({60,64,67},90,10,100,0);b.service();b.to(100,20);CHECK(b.q.complete());b.balanced();} // 20 ms jitter is tolerated
 // The next chord may repeat notes, but cannot start while this one is held, and does not inherit its result.
 {Bench b;b.q.start({60,64},90,0,100,0);b.service();CHECK(!b.q.start({60,67},90,0,100,1));CHECK(b.q.sounding()==2);
  b.at(150);CHECK(!b.q.complete());CHECK(b.q.start({60,67},90,0,100,150)&&!b.q.complete());b.service();b.to(250);CHECK(b.q.complete());b.balanced();}
 // If the port throws, the note still counts as owned and is still released.
 {Bench b;b.q.start({60,64},90,0,100,0);bool threw=false;try{b.q.service(b.clock(),[](int,int)->bool{throw 1;});}catch(int){threw=true;}
  CHECK(threw&&b.q.sounding()==1);b.q.release(b.send());CHECK((b.log==std::vector<Sent>{{0,60,0}}));CHECK(b.q.sounding()==0&&!b.q.complete());}
 const double nan=std::numeric_limits<double>::quiet_NaN();NoteQueue q;
 CHECK(!q.start({},90,0,100,0)&&!q.start(std::vector<int>(17,60),90,0,100,0)&&!q.start({128},90,0,100,0)&&!q.start({-1},90,0,100,0));
 CHECK(!q.start({60},0,0,100,0)&&!q.start({60},128,0,100,0)&&!q.start({60,61},90,100,100,0)&&!q.start({60},90,0,0,0));
 CHECK(!q.start({60},90,nan,100,0)&&!q.start({60},90,0,nan,0)&&!q.start({60},90,0,100,nan)&&!q.start({60},90,-1,100,0));CHECK(q.finished());
 std::cout<<"Chord note queue passed "<<checks<<" checks\n";
}
