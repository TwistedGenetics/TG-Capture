#include "../../Source/ProjectState.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace tg;
 Engine a,b;
 std::vector<archive::Entry> bank;
 for(unsigned i=0;i<27;i++){
  Sample s;s.left.assign(960,i*.02f);s.right=s.left;bank.push_back({i+1,s});
 }
 std::vector<uint8_t> data;assert(project::encode("{}",bank,data));
 std::string json;std::vector<archive::Entry> out;assert(project::decode(data.data(),data.size(),json,out));
 assert(out.size()==27);
 for(size_t i=0;i<27;i++){assert(out[i].slot==i+1&&out[i].sample.left==bank[i].sample.left&&out[i].sample.right==bank[i].sample.right);}
 for(int i=0;i<3;i++){
  a.zones[i]=out[i+3].sample;auto& q=a.regions[i];q.low=50;q.root=51;q.high=52;q.zone=i;
  q.vmin=i==0?1:i==1?57:104;q.vmax=i==0?56:i==1?103:127;
 }
 a.nr=3;a.mappingActive=true;
 for(int vel:{1,32,56,57,80,103,104,127}){
  a.reset();a.on(51,vel/127.f,1);int n=0;
  for(auto& v:a.voices)if(v.note==51){++n;assert(v.region.zone==(vel<=56?0:vel<=103?1:2));}
  assert(n==1);for(auto& v:b.voices)assert(v.note<0);
 }
 std::cout<<"27 sample archive, velocity edges and independent engines passed\n";
}
