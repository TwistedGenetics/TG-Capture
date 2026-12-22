#pragma once
// J13 chord notes for one take on one MIDI output and channel. Portable and allocation-free.
// Every note is marked as owned before its note-on is sent, so whatever happens next it gets a note-off.
// The queue is the only judge of its own timing: callers ask finished() and complete(), and never compare
// the clock with a time of their own. The caller supplies the clock and does the locking.
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace tg {
class NoteQueue {
public:
 static constexpr int capacity=16;
 static constexpr double lateLimitMs=25; // for every note-on and note-off

 // All times in ms on the caller's clock. begin is the shared reference for the whole take.
 // hold runs from begin to the common note-off. Refused while notes from the previous chord are still owned.
 // late (ms) and soft (percent) are optional and per note. Without them the notes are evenly spaced at one velocity.
 bool start(const std::vector<int>& notes,int velocity,double strumMs,double holdMs,double begin,const std::vector<int>& late={},const std::vector<int>& soft={}){
  if(sounding()>0||notes.empty()||notes.size()>std::size_t(capacity)||velocity<1||velocity>127)return false;
  if(!(strumMs>=0&&holdMs>0&&strumMs*double(notes.size()-1)<holdMs)||!std::isfinite(begin)||!std::isfinite(begin+holdMs))return false;
  for(int n:notes)if(n<0||n>127)return false;
  if((!late.empty()&&late.size()!=notes.size())||(!soft.empty()&&soft.size()!=notes.size()))return false;
  for(std::size_t i=0;i<late.size();++i)if(late[i]<0||strumMs*double(i)+late[i]>=holdMs)return false;
  for(int v:soft)if(v<0||v>50)return false; // so a note-on can never become velocity 0, which is a note-off
  count_=int(notes.size());next_=sent_=released_=0;begin_=begin;end_=begin+holdMs;
  onTime_=true;state_=State::playing;
  for(std::size_t i=0;i<notes.size();++i){ // in the order they will sound; equal times keep the strum order
   const double at=strumMs*double(i)+(late.empty()?0:late[i]);
   const int v=soft.empty()?velocity:int(std::lround(velocity*(100-soft[i])/100.));
   std::size_t j=i;for(;j>0&&onset_[j-1]>at;--j){onset_[j]=onset_[j-1];notes_[j]=notes_[j-1];velocity_[j]=velocity_[j-1];}
   onset_[j]=at;notes_[j]=notes[i];velocity_[j]=v;
  }
  owned_.fill(false);return true;
 }
 // Sends everything due. clock() is read again around every message, so a slow port counts as late too.
 // send(note,velocity) returns false if there was nowhere to send it. Velocity 0 is note-off.
 template<class Clock,class Send> void service(Clock&& clock,Send&& send){
  if(state_!=State::playing)return;
  for(double now=clock();now<end_&&next_<count_&&now>=onset(next_);now=clock()){
   const int i=next_++;
   owned_[std::size_t(i)]=true;
   if(send(notes_[std::size_t(i)],velocity_[std::size_t(i)]))++sent_;
   if(clock()-onset(i)>lateLimitMs)onTime_=false;
  }
  if(clock()<end_)return;
  // The chord is over. Notes that never started stay unsent, which makes the chord incomplete.
  drop(send);
  if(clock()-end_>lateLimitMs)onTime_=false;
  state_=State::ended;
 }
 // Cancels unsent notes and releases the ones that were sent. A cancelled chord is never complete.
 // Safe to call at any time, any number of times. After a normal end it changes nothing.
 template<class Send> void release(Send&& send){
  drop(send);
  if(state_==State::playing)state_=State::cancelled;
 }
 int sounding()const{return int(std::count(owned_.begin(),owned_.end(),true));}
 bool finished()const{return state_!=State::playing;}
 // True only if the chord ran to its own end, and every intended note was sent and released on time.
 bool complete()const{return state_==State::ended&&onTime_&&sent_==count_&&released_==count_;}
 double begin()const{return begin_;}
 double end()const{return end_;}
private:
 enum class State {idle,playing,ended,cancelled};
 double onset(int i)const{return begin_+onset_[std::size_t(i)];}
 template<class Send> void drop(Send&& send){
  for(int i=0;i<next_;++i)if(owned_[std::size_t(i)]){
   if(send(notes_[std::size_t(i)],0))++released_;
   owned_[std::size_t(i)]=false;
  }
 }
 std::array<int,capacity> notes_{},velocity_{};
 std::array<double,capacity> onset_{};
 std::array<bool,capacity> owned_{};
 int count_=0,next_=0,sent_=0,released_=0;
 double begin_=0,end_=0;
 bool onTime_=true;
 State state_=State::idle;
};
}
