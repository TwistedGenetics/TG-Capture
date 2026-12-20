#undef NDEBUG
#include "../Source/ProjectState.h"
#include <cassert>
#include <iostream>
int main(){
 using namespace tg;
 Engine engine;engine.sr=48000;auto& sample=engine.zones[383];sample.left.assign(4800,.5f);sample.right=sample.left;sample.rate=48000;engine.nr=1;auto& q=engine.regions[0];q.zone=383;q.root=60;q.a=.25;q.b=.75;q.loop=1;q.lo=.2;q.hi=.8;engine.p.one=false;engine.on(60,1);assert(engine.voices[0].pos==1200);float l=0,r=0;for(int n=0;n<7200;n++)engine.frame(l,r);assert(engine.voices[0].note==60);engine.off(60,1);
 engine.wave=sample;engine.mappingActive=true;engine.clearSamples();
 assert(engine.wave.size()==0&&engine.zones[383].size()==0&&!engine.mappingActive&&engine.nr==0);
 engine.on(60,1);for(auto& v:engine.voices)assert(v.note<0);
 std::vector<archive::Entry> a;
 for(unsigned i=0;i<33;++i){
  Sample s;s.rate=48000;s.left.assign(265000,float(i)/34);s.right=s.left;
  a.push_back({i==32?384u:i,std::move(s)});
 }
 a.push_back({100,a[4].sample});
 std::vector<uint8_t> out;assert(project::encode("{}",a,out));assert(out.size()>67108864&&out.size()<70000000);
 std::string json;std::vector<archive::Entry> b;
 assert(project::decode(out.data(),out.size(),json,b));assert(b.size()==34);
 for(size_t i=0;i<a.size();++i)assert(a[i].slot==b[i].slot&&a[i].sample.left==b[i].sample.left&&a[i].sample.right==b[i].sample.right);
 std::cout<<"Round trip including slot 384 and duplicate passed: "<<out.size()<<" bytes\n";
}
