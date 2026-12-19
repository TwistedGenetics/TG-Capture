#include "../Source/ProjectState.h"
#include <iostream>
int main(){
 // Frozen J07b v1 project structure, one stereo float waveform.
 using namespace tg;
 std::vector<uint8_t> a,b;
 auto put=[&](auto& dst,uint32_t x){archive::put(dst,x,4);};
 for(unsigned x:{0x36304754u,1u,1u,0u,4u})put(a,x);
 double rate=48000;uint64_t bits;std::memcpy(&bits,&rate,8);archive::put(a,bits,8);
 for(int i=0;i<8;i++)put(a,i==2?0x3f000000u:0u);
 put(a,archive::hash(a.data(),a.size()));
 for(unsigned x:{0x50534754u,1u,2u,unsigned(a.size())})put(b,x);
 b.push_back('{');b.push_back('}');b.insert(b.end(),a.begin(),a.end());put(b,archive::hash(b.data(),b.size()));
 std::string json;std::vector<archive::Entry> out;
 if(!project::decode(b.data(),b.size(),json,out)||json!="{}"||out.size()!=1||out[0].sample.left[2]!=.5f)return 1;
 std::cout<<"Legacy J07b v1 audio payload passed\n";
}
