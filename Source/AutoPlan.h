#pragma once
#include <vector>
#include <algorithm>
namespace tg {
struct Step {int note,velocity,low,high,vlo,vhi;};
inline std::vector<Step> plan(int low,int high,int interval,const std::vector<int>& levels){
 std::vector<Step> out;
 if(low<0||high>127||low>high||interval<1||interval>127||levels.empty()||levels.size()>3)return out;
 int prev=0;
 for(int v:levels){if(v<=prev||v>127)return {};prev=v;}
 for(int n=low;n<=high;n+=interval){
  for(std::size_t j=0;j<levels.size();++j){
   int v=levels[j];
   out.push_back({n,v,n==low?low:(2*n-interval)/2+1,n+interval>high?high:n+interval/2,
    j?(levels[j-1]+v)/2+1:1,j+1==levels.size()?127:(v+levels[j+1])/2});
  }
 }
 return out;
}
}
