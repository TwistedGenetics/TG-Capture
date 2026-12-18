#include "../Source/Engine.h"
#include <iostream>
int main(){
 for(double sr:{44100.,48000.,96000.}){
  tg::Rack rack;
  for(int k=0;k<10;k++){
   auto& f=rack.f[0];f.enabled=1;f.model=k;f.trim=0;
   rack.comp.enabled=rack.dist.enabled=rack.mod.enabled=rack.delay.enabled=rack.verb.enabled=1;
   rack.comp.model=9;rack.dist.model=7+k%2;rack.mod.model=k==9?10:4+k%3;rack.delay.model=k%3;rack.verb.model=3;
   double sum=0;
   for(int i=0;i<32000;i++){
    float l=.2f*std::sin(i*.12),r=l;f.cutoff=30+i*.55;
    rack.tick(l,r,sr,0,0);sum+=std::abs(l)+std::abs(r);
   }
   if(!std::isfinite(sum)||sum<.001){std::cerr<<k<<" silent or invalid\n";return 1;}
  }
  std::cout<<sr<<" Hz rack smoke test passed\n";
 }
}
