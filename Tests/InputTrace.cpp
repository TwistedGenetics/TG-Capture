#include "../Source/InputTrace.h"
#include <iostream>
int main(){
 for(double rate:{44100.,48000.,96000.}){
  tg::InputTrace x;x.setup(rate);
  for(int i=0;i<513;++i){
   x.push(-.8f,.1f);x.push(.2f,-.4f);
   for(int n=2;n<x.width;++n)x.push(0,0);
  }
  const auto& p=x.columns[0];
  if(x.next!=1||p.lmin!=-.8f||p.lmax!=.2f||p.rmin!=-.4f||p.rmax!=.1f)return 1;
  x.setup(rate);if(x.columns[0].rmin||x.used||x.next)return 2;
 }
 std::cout<<"Stereo input trace passed\n";
}
