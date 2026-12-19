#include "../Source/ProjectState.h"
#include <iostream>
#include <cstdlib>
#define EQ(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";std::exit(1);}}while(false)
int main(){
 using namespace tg;
 std::string json="{\"file\":\"take.wav\",\"editorTab\":\"playback\"}",result;
 archive::Entry e{0,{}};e.sample.left={0,.1f,-.2f,.3f};e.sample.right={.4f,-.2f,.3f,0};
 std::vector<uint8_t> bytes;std::vector<archive::Entry> samples;
 EQ(project::encode(json,{e},bytes));EQ(project::decode(bytes.data(),bytes.size(),result,samples));
 EQ(result==json);EQ(samples.size()==1);EQ(samples[0].sample.left==e.sample.left);EQ(samples[0].sample.right==e.sample.right);
 EQ(!project::decode(bytes.data(),bytes.size()-1,result,samples));EQ(result==json&&samples.size()==1);
 auto damaged=bytes;damaged[16]^=1;EQ(!project::decode(damaged.data(),damaged.size(),result,samples));
 damaged=bytes;damaged[4]=2;EQ(!project::decode(damaged.data(),damaged.size(),result,samples));
 const std::string old=" {\"file\":\"old.wav\"}";
 EQ(project::decode(reinterpret_cast<const uint8_t*>(old.c_str()),old.size()+1,result,samples));EQ(result==old&&samples.empty());
 EQ(project::encode(json,{},bytes));EQ(project::decode(bytes.data(),bytes.size(),result,samples));EQ(result==json&&samples.empty());
 std::cout<<"Project state envelope checks passed\n";
}
