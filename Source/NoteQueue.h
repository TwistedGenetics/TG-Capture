#pragma once
// J13 chord notes for one take on one MIDI output and channel. Portable and allocation-free.
// Every note is marked as owned before its note-on is sent, so whatever happens next it gets a note-off.
// The caller supplies the clock and does the locking.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace tg {
class NoteQueue {
public:
 static constexpr int capacity=16;
 static constexpr double lateLimitMs=25; // a later note-on would record a different strum

 // All times in ms. hold runs from the first note-on to the common note-off.
 // Refused while notes from the previous chord are still owned.
 bool start(const std::vector<int>& notes,int velocity,double strumMs,double holdMs,double now){
  if(sounding()>0||notes.empty()||notes.size()>std::size_t(capacity)||velocity<1||velocity>127)return false;
  if(!(strumMs>=0&&holdMs>0&&strumMs*double(notes.size()-1)<holdMs)||!std::isfinite(now))return false;
  for(int n:notes)if(n<0||n>127)return false;
  count_=int(notes.size());next_=0;velocity_=velocity;strum_=strumMs;begin_=now;end_=now+holdMs;clean_=true;
  std::copy(notes.begin(),notes.end(),notes_.begin());owned_.fill(false);return true;
 }
 // Sends everything due. send(note,velocity) with velocity 0 for note-off.
 template<class Send> void service(double now,Send&& send){
  if(now<end_)while(next_<count_&&begin_+strum_*next_<=now){
   if(now-(begin_+strum_*next_)>lateLimitMs)clean_=false;
   const auto i=std::size_t(next_++);
   owned_[i]=true;send(notes_[i],velocity_);
  }else if(count_>0){
   if(next_<count_)clean_=false; // never start a note after the chord should have ended
   release(send);
  }
 }
 // Cancels unsent notes and releases the ones that were sent. Safe to call at any time, any number of times.
 template<class Send> void release(Send&& send){
  for(int i=0;i<count_;++i)if(owned_[std::size_t(i)]){send(notes_[std::size_t(i)],0);owned_[std::size_t(i)]=false;}
  count_=next_=0;
 }
 int sounding()const{return int(std::count(owned_.begin(),owned_.end(),true));}
 bool finished()const{return count_==0;}
 bool clean()const{return clean_;} // every note went out, close to on time
private:
 std::array<int,capacity> notes_{};
 std::array<bool,capacity> owned_{};
 int count_=0,next_=0,velocity_=0;
 double strum_=0,begin_=0,end_=0;
 bool clean_=true;
};
}
