#pragma once
// J13 MIDI Learn. Portable.
// LearnQueue carries note and sustain messages from the audio thread to the message thread without locks or allocation.
// ChordLearner turns them into one chord: every note played before the last key and the sustain pedal are up.
#include <algorithm>
#include <array>
#include <atomic>
#include <cstdint>
#include <vector>

namespace tg {
class LearnQueue {
public:
 std::atomic<bool> enabled{false};
 // Audio thread. A full queue drops the message and says so, because a guess would teach a wrong chord.
 void push(int status,int data1,int data2) noexcept{
  const int type=status&0xf0;
  if(type!=0x80&&type!=0x90&&!(type==0xb0&&(data1==64||data1==120||data1==123)))return;
  const auto w=write_.load(std::memory_order_relaxed);
  if(w-read_.load(std::memory_order_acquire)>=size){lost_.store(true);return;}
  ring_[w%size]=std::uint32_t(type<<16|(data1&127)<<8|(data2&127));
  write_.store(w+1,std::memory_order_release);
 }
 // Message thread.
 bool pop(int& type,int& data1,int& data2){
  const auto r=read_.load(std::memory_order_relaxed);
  if(r==write_.load(std::memory_order_acquire))return false;
  const auto m=ring_[r%size];read_.store(r+1,std::memory_order_release);
  type=int(m>>16);data1=int(m>>8&127);data2=int(m&127);return true;
 }
 bool takeLost(){return lost_.exchange(false);}
 void drain(){int a,b,c;while(pop(a,b,c)){}lost_.store(false);}
private:
 static constexpr std::uint32_t size=256;
 std::array<std::uint32_t,size> ring_{};
 std::atomic<std::uint32_t> write_{0},read_{0};
 std::atomic<bool> lost_{false};
};

class ChordLearner {
public:
 static constexpr int maxNotes=16; // the planner's limit
 void clear(){held_.fill(false);notes_.clear();sustain_=done_=tooMany_=false;}
 // Returns true if anything the user can see has changed.
 bool feed(int type,int data1,int data2){
  const bool on=type==0x90&&data2>0,off=type==0x80||(type==0x90&&data2==0);
  if(on){
   if(done_){notes_.clear();done_=tooMany_=false;} // a new chord replaces the last one
   held_[std::size_t(data1)]=true;
   if(std::find(notes_.begin(),notes_.end(),data1)==notes_.end()){
    if(int(notes_.size())<maxNotes)notes_.push_back(data1);else tooMany_=true;
   }
   return true;
  }
  if(off)held_[std::size_t(data1)]=false;
  else if(data1==64)sustain_=data2>=64;
  else{held_.fill(false);sustain_=false;} // all notes off
  const bool wasDone=done_;
  if(!notes_.empty()&&!sustain_&&std::none_of(held_.begin(),held_.end(),[](bool h){return h;}))done_=true;
  return off||done_!=wasDone;
 }
 const std::vector<int>& notes()const{return notes_;} // in the order they were played
 bool complete()const{return done_&&!tooMany_;}
 bool tooMany()const{return tooMany_;}
private:
 std::array<bool,128> held_{};
 std::vector<int> notes_;
 bool sustain_=false,done_=false,tooMany_=false;
};
}
