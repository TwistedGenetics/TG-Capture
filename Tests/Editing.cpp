#include "../Source/Editing.h"
#include <iostream>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";std::exit(1);}}while(false)
int main(){
 {
  using tg::editing::divisions;
  std::vector<float> x(48000),y(48000);
  CHECK(divisions(x,y,0,48000,16,true,48000).size()==2);
  for(int i=0;i<480;++i){x[i]=1;y[i+4800]=.9f;x[i+14400]=.2f;y[i+33600]=.02f;}
  CHECK(divisions(x,y,0,48000,16,true,48000,0)==std::vector<int>({0,4800,48000}));
  CHECK(divisions(x,y,0,48000,16,true,48000,50)==std::vector<int>({0,4800,14400,48000}));
  CHECK(divisions(x,y,0,48000,16,true,48000,100)==std::vector<int>({0,4800,14400,33600,48000}));
  CHECK(divisions(x,y,0,48000,2,true,48000,100).size()==3);
 }
 using namespace tg::editing;
 CHECK(frame(1000./48000,48000,100)==1);CHECK(frame(-1,48000,100)==0);CHECK(frame(9999,48000,100)==100);
 CHECK(range(999,1000,100)==std::make_pair(96,100));CHECK(range(10,10,100)==std::make_pair(10,14));
 std::vector<float> l(1000,1),r(1000,1);l[503]=-1;l[504]=-1;r[504]=-1;
 CHECK(snap(l,r,500,10,0,1000)==505);CHECK(snap(l,r,0,10,0,1000)==0);
 CHECK(snap(l,r,1000,10,0,1000)==1000);CHECK(snap(l,r,100,10,0,1000)==100);
 auto cuts=divisions(l,r,0,1000,4,false,48000);CHECK(cuts==std::vector<int>({0,250,500,750,1000}));
 std::fill(l.begin(),l.end(),0);std::fill(r.begin(),r.end(),0);
 for(int i=440;i<490;++i)l[i]=r[i]=1;
 cuts=divisions(l,r,0,1000,2,true,48000);CHECK(cuts[1]>=400&&cuts[1]<=450);
 cuts=divisions(l,r,1,13,64,false,48000);CHECK(cuts.size()==4);CHECK(cuts.front()==1&&cuts.back()==13);
 CHECK(divisions(l,r,9,14,1,true,48000)==std::vector<int>({9,14}));
 std::cout<<"Waveform editing checks passed\n";
}
