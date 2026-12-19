#pragma once
#include <algorithm>
#include <cmath>
#include <vector>
#include <utility>
namespace tg::editing {
constexpr int minFrames=4;
inline int frame(double ms,double rate,int total){
 if(!std::isfinite(ms)||!std::isfinite(rate)||rate<=0||total<=0)return 0;
 return int(std::llround(std::clamp(ms*rate*.001,0.,double(total))));
}
inline std::pair<int,int> range(int first,int last,int total){
 if(total<minFrames)return {0,0};
 first=std::clamp(first,0,total-minFrames);last=std::clamp(last,first+minFrames,total);return {first,last};
}
// Choose a joint stereo zero crossing when available; otherwise choose the
// quietest boundary with at least one channel crossing. Never exceed bounds.
inline int snap(const std::vector<float>& l,const std::vector<float>& r,int requested,int radius,int low,int high){
 int n=int(std::min(l.size(),r.size()));if(n<2)return 0;
 low=std::clamp(low,0,n);high=std::clamp(high,low,n);
 requested=std::clamp(requested,low,high);radius=std::max(0,radius);
 if(requested==0||requested==n)return requested;
 int best=requested,bestCross=0;double bestCost=1e100;
 auto cross=[](float a,float b){return (a<=0&&b>=0)||(a>=0&&b<=0);};
 for(int i=std::max({1,low,requested-radius});i<=std::min({n-1,high,requested+radius});++i){
  int c=int(cross(l[i-1],l[i]))+int(cross(r[i-1],r[i]));if(!c)continue;
  double cost=std::abs(l[i-1])+std::abs(r[i-1])+std::abs(l[i])+std::abs(r[i])+std::abs(i-requested)*.0001;
  if(c>bestCross||(c==bestCross&&cost<bestCost)){best=i;bestCross=c;bestCost=cost;}
 }
 return best;
}
// Use full-resolution stereo energy changes, independent of display zoom.
// Search within a bounded neighbourhood of each equal division; preserve
// outer selection boundaries, order and minimum slice length.
inline std::vector<int> divisions(const std::vector<float>& l,const std::vector<float>& r,int first,int last,int count,bool transient,double rate){
 int total=int(std::min(l.size(),r.size()));auto [a,b]=range(first,last,total);if(b<=a)return {};
 count=std::clamp(count,1,std::min(64,(b-a)/minFrames));std::vector<int> cuts{a};
 double spacing=double(b-a)/count;int block=std::clamp(int(rate*.001),1,256);
 for(int i=1;i<count;i++){
  int nominal=a+int(std::llround(i*spacing));
  int low=cuts.back()+minFrames,high=b-(count-i)*minFrames,chosen=std::clamp(nominal,low,high);
  if(transient){
   int reach=int(spacing*.4),from=std::max(low,nominal-reach),to=std::min(high,nominal+reach);
   double best=1e-7;
   auto energy=[&](int start,int end){double sum=0;int n=0;for(int j=std::max(a,start);j<std::min(b,end);++j){sum+=std::abs(l[j])+std::abs(r[j]);++n;}return n?sum/n:0.;};
   for(int j=from;j<=to;j+=block){double score=energy(j,j+block)-energy(j-block,j);if(score>best){best=score;chosen=j;}}
  }
  cuts.push_back(chosen);
 }
 cuts.push_back(b);return cuts;
}
}
