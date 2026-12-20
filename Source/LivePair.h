#pragma once
#include <atomic>
#include <cstdint>
namespace tg {
struct LivePair {
 std::atomic<uint64_t> endpoint{0};
 int next=0;
 uint64_t value=0;
 void accept(int status,int cc,int data) noexcept {
  if(status!=191)return;
  if(cc==80){next=data==77?81:0;value=0;return;}
  if(!next||cc!=next||(cc==81&&data!=10)||(cc==82&&data>3)){next=0;return;}
  if(cc>=82)value=(value<<7)|uint64_t(data);
  if(++next==91){if((value>>42)>=1024)endpoint.store(value);next=0;}
 }
};
}
