#include "../Source/AutoPlan.h"
#include <iostream>
int main(){
 for(int step=1;step<=24;++step){
  auto a=tg::plan(0,127,step,{32,80,127});
  int map[128][128]={};
  for(auto z:a)for(int i=z.low;i<=z.high;++i)for(int v=z.vlo;v<=z.vhi;++v)++map[i][v];
  for(auto& key:map)for(int i=1;i<=127;++i)if(key[i]!=1)return 1;
 }
 if(!tg::plan(10,20,1,{50,20}).empty()||tg::plan(36,60,6,{36,84,120}).size()!=15)return 1;
 std::cout<<"Hardware map planner passed\n";
}
