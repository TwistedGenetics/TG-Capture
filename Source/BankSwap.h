#pragma once
// J13 staged bank replacement. The instrument already loaded stays loaded
// until every new take is on disk, has been read back and checked, and the new bank is built.
// Used by ChordRun.h. Portable: the caller supplies file reading, assembly and the final exchange.
//
// Message thread only. This class never deletes or writes a file, and never touches the live instrument
// except through exchange(), which is the last step of a successful commit.
#include "Engine.h"
#include <cstddef>
#include <cstdint>
#include <exception>
#include <new>
#include <string>
#include <utility>
#include <vector>

namespace tg {

struct StagedTake {
 int index=0;            // position in the plan's takes
 std::string file;
 std::int64_t frames=0;  // frames recorded, compared with the file when it is read back
 double rate=0;
};
struct LoadedTake {StagedTake source;Sample sample;};

class BankSwap {
public:
 enum class State {idle,recording};
 enum class Result {
  ok,busy,notRecording,invalid,needsConfirmation,incomplete,nothingRecorded,
  instrumentChanged,unreadable,mismatch,damaged,assemblyFailed,outOfMemory
 };

 // generation identifies the live instrument. It must change whenever that instrument changes.
 Result begin(int takes,std::uint64_t generation,bool instrumentLoaded,bool replacementConfirmed){
  if(state_!=State::idle)return Result::busy;
  if(takes<1||takes>384)return Result::invalid;
  if(instrumentLoaded&&!replacementConfirmed)return Result::needsConfirmation;
  staged_.clear();total_=takes;next_=0;generation_=generation;state_=State::recording;return Result::ok;
 }
 // Call only after the file has been written and closed.
 Result accept(std::string file,std::int64_t frames,double rate){
  if(state_!=State::recording)return Result::notRecording;
  if(next_>=total_||file.empty()||frames<4||!std::isfinite(rate)||rate<=0)return Result::invalid;
  for(auto& t:staged_)if(t.file==file)return Result::invalid;
  staged_.push_back({next_,std::move(file),frames,rate});++next_;return Result::ok;
 }
 // An explicit choice by the user. A failed take must be retried, skipped or cancelled.
 Result skip(){
  if(state_!=State::recording)return Result::notRecording;
  if(next_>=total_)return Result::invalid;
  ++next_;return Result::ok;
 }
 // Cancel, recording failure, disk error, lost route or teardown. The live instrument and all WAVs stay.
 void abandon(){state_=State::idle;}

 State state()const{return state_;}
 int next()const{return next_;}
 std::uint64_t generation()const{return generation_;}
 bool complete()const{return state_==State::recording&&next_==total_;}
 const std::vector<StagedTake>& files()const{return staged_;} // kept after a failure so the WAVs can be found

 // read(const StagedTake&,Sample&) -> bool           read one WAV back
 // assemble(std::vector<LoadedTake>&&,Bank&) -> bool  build samples and mapping away from the live instrument
 // exchange(Bank&,std::uint64_t) noexcept -> bool    under the audio lock: return false if the generation differs,
 //                                                   otherwise swap. No allocation. The old bank comes back in Bank
 //                                                   and is freed here, after the lock has been released.
 template<class Bank,class Read,class Assemble,class Exchange>
 Result commit(std::uint64_t generation,Read&& read,Assemble&& assemble,Exchange&& exchange){
  static_assert(noexcept(exchange(std::declval<Bank&>(),std::uint64_t{})),"exchange must not be able to fail halfway");
  if(state_!=State::recording)return Result::notRecording;
  if(!complete())return Result::incomplete; // still recording, so nothing is abandoned
  auto stop=[&](Result r){abandon();return r;};
  if(staged_.empty())return stop(Result::nothingRecorded);
  if(generation!=generation_)return stop(Result::instrumentChanged);
  try{
   std::vector<LoadedTake> loaded;loaded.reserve(staged_.size());
   for(auto& take:staged_){
    LoadedTake item{take,{}};
    if(!read(take,item.sample))return stop(Result::unreadable);
    if(auto r=check(take,item.sample);r!=Result::ok)return stop(r);
    loaded.push_back(std::move(item));
   }
   Bank bank{};
   if(!assemble(std::move(loaded),bank))return stop(Result::assemblyFailed);
   if(!exchange(bank,generation_))return stop(Result::instrumentChanged);
  }catch(const std::bad_alloc&){return stop(Result::outOfMemory);
  }catch(const std::exception&){return stop(Result::assemblyFailed);}
  state_=State::idle;return Result::ok;
 }

private:
 static Result check(const StagedTake& t,const Sample& s){
  if(std::int64_t(s.left.size())!=t.frames||s.left.size()!=s.right.size()||!std::isfinite(s.rate)||std::abs(s.rate-t.rate)>.01)return Result::mismatch;
  float peak=0;
  for(auto* channel:{&s.left,&s.right})for(float x:*channel){if(!std::isfinite(x))return Result::damaged;peak=std::max(peak,std::abs(x));}
  // Below J12d's .0001 silence limit, so a take it just accepted cannot fail here through 24-bit rounding.
  return peak<.00005f?Result::damaged:Result::ok;
 }
 State state_=State::idle;
 int total_=0,next_=0;
 std::uint64_t generation_=0;
 std::vector<StagedTake> staged_;
};
}
