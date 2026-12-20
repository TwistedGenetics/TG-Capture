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
// Rise in stereo energy over a local background. No grid fallback.
inline std::vector<int> divisions(const std::vector<float>& l,const std::vector<float>& r,int first,int last,int count,bool transient,double rate,int sensitivity=50){
 int total=int(std::min(l.size(),r.size()));auto [a,b]=range(first,last,total);if(b-a<minFrames)return {};
 count=std::clamp(count,1,std::min(64,(b-a)/minFrames));std::vector<int> cuts{a};
 if(!transient){
  for(int i=1;i<count;i++)cuts.push_back(a+int(std::llround(double(i)*(b-a)/count)));
 }else if(count>1&&std::isfinite(rate)&&rate>0){
  const int hop=std::clamp(int(std::round(rate*.001)),1,768);
  const int gap=std::max(minFrames,std::min(25*hop,(b-a)/4));
  std::vector<double> energy;
  for(int j=a;j<b;j+=hop){
   double sum=0;int end=std::min(b,j+hop);
   for(int k=j;k<end;++k)sum+=std::max(std::abs(l[k]),std::abs(r[k]));
   energy.push_back(sum/(end-j));
  }
  const double peak=*std::max_element(energy.begin(),energy.end());
  const double threshold=std::max(1e-7,peak*.75*std::pow(.01,std::clamp(sensitivity,0,100)/100.));
  std::vector<std::pair<double,int>> candidates;
  for(int i=1;i<int(energy.size());++i){
   int pos=a+i*hop;if(pos<a+gap||pos>b-gap)continue;
   double previous=0;
   for(int k=std::max(0,i-6);k<i;++k)previous+=energy[k];
   previous/=std::min(i,6);
   double score=energy[i]-std::max(previous,energy[i-1]);
   if(score>=threshold)candidates.emplace_back(-score,pos);
  }
  std::sort(candidates.begin(),candidates.end());
  for(auto [score,pos]:candidates){
   if(std::any_of(cuts.begin(),cuts.end(),[&](int n){return std::abs(n-pos)<gap;}))continue;
   cuts.push_back(pos);if(int(cuts.size())==count)break;
  }
  std::sort(cuts.begin(),cuts.end());
 }
 cuts.push_back(b);return cuts;
}
}
