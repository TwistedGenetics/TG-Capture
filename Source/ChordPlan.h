#pragma once
// J13 chord capture planner. Pure C++17: no JUCE, MIDI, audio, clock or file access.
// Used by ChordRun.h. The Notes path (tg::plan, tg::Step) is separate and unchanged.
//
// A row stores every pitch explicitly. type, bass and inversion only describe the notes,
// so the planner never rebuilds, sorts, folds or re-inverts a voicing.
// Anything out of range is an error with a location. Nothing is clamped or dropped.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace tg::chord {

constexpr int maxRows=128,maxNotes=16,maxPasses=8,maxLayers=3,maxSlots=384;
constexpr int maxInterval=24,maxTranspose=48,maxRecordPitch=48; // Plugin.cpp limits a zone's pitch to +/-48.
constexpr int maxLateMs=200,maxSoftPercent=50;                 // Humanise limits for one note
constexpr double shortNoteMs=25; // a last note this close to the note-off gets a warning
constexpr double minHold=.1,maxTake=55,maxGap=30;               // Same limits as J12d startBank().

enum class Direction {ascending,descending,alternating};
enum class Mapping {
 consecutive,  // one semitone per chord, continuing across passes
 whiteKeys,    // as above, skipping black notes
 octaveBanks,  // each pass restarts 12 keys above the last
 originalRoot, // trigger is the chord's own root
 custom,       // every trigger is given in overrides, anywhere in MIDI 0-127
 rootRange,    // one chord sampled at several roots, with interval zones
 acrossKeys    // one take stretched over a key range
};

struct Row {
 std::string name,type;
 int root=60;
 std::vector<int> notes;      // everything sent, in strum order, including any slash bass
 int bass=-1;                 // description only; must be one of notes when set
 int inversion=0;             // description only; 0 to notes.size()-1, never applied again
 double hold=4,tail=2,strumMs=0; // hold runs from the first note-on to the common note-off
 // Humanise. Empty, or one value per note: extra delay in ms, and how much softer in percent. Every pass, velocity
 // layer, retry and preview repeats the same values, so a take can always be made again.
 std::vector<int> late,soft;
};
// When each chord's last note starts, in ms after the chord begins.
inline double lastOnsetMs(std::size_t notes,double strumMs,const std::vector<int>& late){
 double last=0;
 for(std::size_t i=0;i<notes;++i)last=std::max(last,strumMs*double(i)+(i<late.size()?late[i]:0));
 return last;
}

struct Settings {
 int transpose=0,startOctave=0,passes=1,interval=12;
 Direction direction=Direction::ascending;
 int recordPitch=0;           // extra shift while recording
 bool compensate=false;       // play the zone back at -recordPitch
 Mapping mapping=Mapping::consecutive;
 int firstTrigger=48;
 int low=36,high=60,step=12;  // rootRange uses all three; acrossKeys uses low and high
 // One trigger per pass and row in plan order, or empty. -1 keeps the automatic key.
 // whiteKeys accepts white keys only and octaveBanks only the pass's own 12 keys.
 // custom has no automatic keys, so it needs every trigger and rejects -1.
 std::vector<int> overrides;
 std::vector<int> levels{100};
 double gap=.5;
 double sampleRate=48000;
 int bitDepth=24,channels=2;
 int freeSlots=maxSlots;
 std::int64_t freeBytes=-1;   // -1 when unknown
 int sourcePolyphony=0;       // 0 when unknown
};

struct Layer {int velocity=0,vlo=0,vhi=0;};

// One mapped chord. In every mode except rootRange and acrossKeys, low==high==trigger.
struct Key {
 int pass=0,row=0;
 int sourceOffset=0,sourceRoot=0;
 std::vector<int> notes;      // exact pitches to send
 int trigger=0,low=0,high=0;  // trigger is also the zone root, so it plays at unity
 int playbackPitch=0;
 double hold=0,tail=0,strumMs=0;
 std::vector<int> late,soft;  // as in Row
 double lastOnset()const{return lastOnsetMs(notes.size(),strumMs,late);}
};
struct Take {int key=0,layer=0;};

struct Stats {
 int keys=0,takes=0;
 double audioSeconds=0,seconds=0,secondsWithoutLastGap=0;
 std::uint64_t wavBytes=0;    // nominal size, before timer overrun
 std::uint64_t memoryBytes=0; // the engine holds stereo float samples
};

enum class Code {
 none,rows,voicing,duration,strum,feel,setting,velocity,sourceRange,triggerRange,
 triggerNotWhite,triggerOutsideBank,triggerMissing,bankTooWide,duplicateTrigger,slots,storage,polyphony,shortNote
};
struct Issue {
 Code code=Code::none;
 int pass=-1,row=-1,note=-1;  // zero-based location; note is a position in the voicing
 int value=-1;                // offending pitch, trigger or count
 int fitPasses=0;             // fewer passes that would avoid this issue, or 0; trim overrides to match
 std::string message;
};

struct Plan {
 std::vector<Key> keys;
 std::vector<Layer> layers;
 std::vector<Take> takes;     // pass, then row, then ascending velocity
 Stats stats;
 std::vector<Issue> warnings;
 Issue error;
 bool ok()const{return error.code==Code::none;}
};

inline bool isBlack(int n){const int k=((n%12)+12)%12;return k==1||k==3||k==6||k==8||k==10;}
// MIDI 60 is C3, as in Live.
inline std::string noteName(int n){
 static const char* names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
 const int k=((n%12)+12)%12;
 return std::string(names[k])+std::to_string((n-k)/12-2);
}
inline int passMultiplier(Direction d,int pass){
 if(d==Direction::ascending)return pass;
 if(d==Direction::descending)return -pass;
 return pass%2?(pass+1)/2:-(pass/2);
}
// The midpoint split used by tg::plan in J12d.
inline std::vector<Layer> velocityLayers(const std::vector<int>& levels){
 std::vector<Layer> out;
 if(levels.empty()||levels.size()>std::size_t(maxLayers))return out;
 int previous=0;
 for(int v:levels){if(v<=previous||v>127)return out;previous=v;}
 for(std::size_t i=0;i<levels.size();++i)
  out.push_back({levels[i],i?(levels[i-1]+levels[i])/2+1:1,i+1==levels.size()?127:(levels[i]+levels[i+1])/2});
 return out;
}

namespace detail {
inline std::string rowLabel(const std::vector<Row>& rows,int row){
 return "row "+std::to_string(row+1)+(rows[std::size_t(row)].name.empty()?"":" ("+rows[std::size_t(row)].name+")");
}
inline std::string place(const std::vector<Row>& rows,int pass,int row){
 return "Pass "+std::to_string(pass+1)+", "+rowLabel(rows,row);
}
inline bool between(int v,int lo,int hi){return v>=lo&&v<=hi;}
inline std::string pitch(int n){return noteName(n)+" (MIDI "+std::to_string(n)+")";}
inline std::string fewer(int passes){return "Reduce passes to "+std::to_string(passes)+" or ";}

inline Issue checkRows(const std::vector<Row>& rows){
 if(rows.empty())return {Code::rows,-1,-1,-1,0,0,"Add at least one chord."};
 if(rows.size()>std::size_t(maxRows))return {Code::rows,-1,-1,-1,int(maxRows)+1,0,"Use 128 chords or fewer."};
 for(int i=0;i<int(rows.size());++i){
  const Row& r=rows[std::size_t(i)];const auto at="R"+rowLabel(rows,i).substr(1);
  if(!between(r.root,0,127))return {Code::voicing,-1,i,-1,r.root,0,at+": root must be MIDI 0-127."};
  if(r.notes.empty()||r.notes.size()>std::size_t(maxNotes))
   return {Code::voicing,-1,i,-1,-1,0,at+": use 1-16 notes in the voicing."};
  std::array<bool,128> seen{};
  for(int j=0;j<int(r.notes.size());++j){
   const int n=r.notes[std::size_t(j)];const auto noteAt=at+", note "+std::to_string(j+1);
   if(!between(n,0,127))return {Code::voicing,-1,i,j,n,0,noteAt+": pitch must be MIDI 0-127."};
   if(seen[std::size_t(n)])return {Code::voicing,-1,i,j,n,0,noteAt+": "+pitch(n)+" is already in this voicing. Remove the repeat."};
   seen[std::size_t(n)]=true;
  }
  if(r.bass!=-1&&(!between(r.bass,0,127)||!seen[std::size_t(r.bass)]))
   return {Code::voicing,-1,i,-1,r.bass,0,at+": the bass must be one of the notes sent."};
  if(!between(r.inversion,0,int(r.notes.size())-1))
   return {Code::voicing,-1,i,-1,r.inversion,0,at+": inversion "+std::to_string(r.inversion)+" needs more notes. This chord has "
    +std::to_string(r.notes.size())+", so use 0-"+std::to_string(r.notes.size()-1)+"."};
  // Written so that NaN fails too.
  if(!(r.hold>=minHold&&r.tail>=0&&r.hold+r.tail<=maxTake))
   return {Code::duration,-1,i,-1,-1,0,at+": hold must be at least 0.1 s, tail 0 s or more, and both together 55 s or less."};
  if(!(r.late.empty()&&r.soft.empty())){
   bool fits=r.late.size()==r.notes.size()&&r.soft.size()==r.notes.size();
   for(int v:r.late)fits=fits&&between(v,0,maxLateMs);
   for(int v:r.soft)fits=fits&&between(v,0,maxSoftPercent);
   if(!fits)return {Code::feel,-1,i,-1,-1,0,at+": Humanise needs one delay of 0-200 ms and one softness of 0-50% for every note. Humanise this chord again."};
  }
  if(!(r.strumMs>=0&&lastOnsetMs(r.notes.size(),r.strumMs,r.late)<r.hold*1000))
   return {Code::strum,-1,i,-1,-1,0,at+": the strum runs past the hold. Shorten the strum or extend the hold."};
 }
 return {};
}

inline Issue checkSettings(const Settings& s,int rows){
 auto bad=[](Code c,int value,const char* text){return Issue{c,-1,-1,-1,value,0,text};};
 if(!between(s.passes,1,maxPasses))return bad(Code::setting,s.passes,"Passes must be 1-8.");
 if(!between(s.startOctave,-3,3))return bad(Code::setting,s.startOctave,"Starting octave must be -3 to +3.");
 if(!between(s.interval,1,maxInterval))return bad(Code::setting,s.interval,"Pass interval must be 1-24 semitones.");
 if(!between(s.transpose,-maxTranspose,maxTranspose))return bad(Code::setting,s.transpose,"Transpose must be within 48 semitones.");
 if(!between(s.recordPitch,-maxRecordPitch,maxRecordPitch))return bad(Code::setting,s.recordPitch,"Recording pitch must be within 48 semitones.");
 if(!between(s.firstTrigger,0,127))return bad(Code::triggerRange,s.firstTrigger,"First trigger must be MIDI 0-127.");
 if(!(s.gap>=0&&s.gap<=maxGap))return bad(Code::duration,-1,"Gap must be 0-30 s.");
 if(velocityLayers(s.levels).empty())return bad(Code::velocity,-1,"Use one to three rising velocities between 1 and 127.");
 if(!(s.sampleRate>=1000&&s.sampleRate<=768000))return bad(Code::setting,-1,"Invalid sample rate.");
 if(s.bitDepth!=16&&s.bitDepth!=24&&s.bitDepth!=32)return bad(Code::setting,s.bitDepth,"Bit depth must be 16, 24 or 32.");
 if(!between(s.channels,1,2))return bad(Code::setting,s.channels,"Use mono or stereo.");
 if(!between(s.freeSlots,0,maxSlots))return bad(Code::setting,s.freeSlots,"Free slots must be 0-384.");
 if(s.freeBytes<-1||s.sourcePolyphony<0)return bad(Code::setting,-1,"Invalid storage or polyphony value.");
 if(s.direction<Direction::ascending||s.direction>Direction::alternating)return bad(Code::setting,int(s.direction),"Unknown pass direction.");
 if(s.mapping<Mapping::consecutive||s.mapping>Mapping::acrossKeys)return bad(Code::setting,int(s.mapping),"Unknown mapping.");
 if(s.mapping==Mapping::rootRange||s.mapping==Mapping::acrossKeys){
  if(rows!=1||s.passes!=1)return bad(Code::setting,-1,"This mapping uses one chord and one pass.");
  if(!s.overrides.empty())return bad(Code::setting,-1,"This mapping does not use trigger overrides.");
  if(!between(s.low,0,127)||!between(s.high,0,127)||s.low>s.high)return bad(Code::triggerRange,-1,"Choose a low key at or below the high key, within MIDI 0-127.");
  if(s.mapping==Mapping::rootRange&&!between(s.step,1,127))return bad(Code::setting,s.step,"Root step must be 1-127 semitones.");
  if(s.mapping==Mapping::acrossKeys&&!between(s.firstTrigger,s.low,s.high))return bad(Code::triggerRange,s.firstTrigger,"The unity key must be inside the key range.");
 }
 if(!s.overrides.empty()){
  if(s.overrides.size()!=std::size_t(rows)*std::size_t(s.passes))return bad(Code::setting,int(s.overrides.size()),"Trigger overrides must cover every pass and row.");
  for(std::size_t i=0;i<s.overrides.size();++i)if(!between(s.overrides[i],-1,127)){
   auto e=bad(Code::triggerRange,s.overrides[i],"Trigger overrides must be MIDI 0-127.");
   e.pass=int(i)/rows;e.row=int(i)%rows;return e;
  }
 }
 if(s.mapping==Mapping::whiteKeys&&isBlack(s.firstTrigger))
  return bad(Code::triggerNotWhite,s.firstTrigger,"White-key mapping needs a white first trigger.");
 if(s.mapping==Mapping::custom&&s.overrides.empty())return bad(Code::triggerMissing,-1,"Custom mapping needs a trigger for every pass and row.");
 if(s.mapping==Mapping::octaveBanks&&rows>12)
  return bad(Code::bankTooWide,rows,"Octave banks hold 12 chords per pass. Use consecutive mapping or fewer rows.");
 return {};
}
}

// Returns a complete plan, or an error and no keys or takes.
inline Plan make(const std::vector<Row>& rows,const Settings& s){
 using namespace detail;
 Plan out;
 auto fail=[&](Issue e){out=Plan{};out.error=std::move(e);return out;};
 if(auto e=checkRows(rows);e.code!=Code::none)return fail(std::move(e));
 const int count=int(rows.size());
 if(auto e=checkSettings(s,count);e.code!=Code::none)return fail(std::move(e));

 const bool range=s.mapping==Mapping::rootRange;
 const int total=range?(s.high-s.low)/s.step+1:count*s.passes;
 const int layers=int(s.levels.size());
 if(total*layers>s.freeSlots){
  const int fit=range?0:s.freeSlots/(count*layers);
  return fail({Code::slots,-1,-1,-1,total*layers,fit,"This needs "+std::to_string(total*layers)+" sample slots and "+std::to_string(s.freeSlots)
   +" are free. "+(fit>0?fewer(fit):std::string())+(fit>0?"use":"Use")+" fewer chords or velocity layers."});
 }

 const int base=s.transpose+12*s.startOctave+s.recordPitch;
 std::array<int,128> owner;owner.fill(-1);
 out.keys.reserve(std::size_t(total));
 int next=s.firstTrigger;
 for(int i=0;i<total;++i){
  const int pass=range?0:i/count,row=range?0:i%count;
  const Row& r=rows[std::size_t(row)];
  Key k;k.pass=pass;k.row=row;k.hold=r.hold;k.tail=r.tail;k.strumMs=r.strumMs;k.late=r.late;k.soft=r.soft;
  k.playbackPitch=s.compensate?-s.recordPitch:0;
  k.sourceOffset=base+passMultiplier(s.direction,pass)*s.interval+(range?s.low+i*s.step-r.root:0);
  k.sourceRoot=r.root+k.sourceOffset;
  const auto at=range?"Root "+noteName(s.low+i*s.step)+", "+rowLabel(rows,row):place(rows,pass,row);
  for(int j=0;j<int(r.notes.size());++j){
   const int n=r.notes[std::size_t(j)]+k.sourceOffset;
   if(!between(n,0,127)){
    const auto way=range?std::string("Narrow the root range or change the starting octave.")
     :(pass?fewer(pass):std::string())+(pass?"change":"Change")+" the starting octave or transpose.";
    return fail({Code::sourceRange,pass,row,j,n,pass,at+", note "+std::to_string(j+1)+": "+pitch(n)+(n<0?" is below MIDI 0. ":" is above MIDI 127. ")+way});
   }
   k.notes.push_back(n);
  }

  switch(s.mapping){
   case Mapping::consecutive:k.trigger=next++;break;
   case Mapping::whiteKeys:while(isBlack(next))++next;k.trigger=next++;break;
   case Mapping::octaveBanks:k.trigger=s.firstTrigger+12*pass+row;break;
   case Mapping::originalRoot:k.trigger=k.sourceRoot+k.playbackPitch;break; // the root as heard
   case Mapping::custom:k.trigger=-1;break; // always replaced below
   case Mapping::rootRange:k.trigger=s.low+i*s.step;break;
   case Mapping::acrossKeys:k.trigger=s.firstTrigger;break;
  }
  if(!s.overrides.empty()){
   const int manual=s.overrides[std::size_t(i)],bank=s.firstTrigger+12*pass;
   if(manual>=0){
    // The mapping's own rule still applies. Only custom mapping is free-form.
    if(s.mapping==Mapping::whiteKeys&&isBlack(manual))
     return fail({Code::triggerNotWhite,pass,row,-1,manual,0,at+": trigger "+pitch(manual)+" is a black key. Choose a white key or use custom mapping."});
    if(s.mapping==Mapping::octaveBanks&&!between(manual,bank,bank+11))
     return fail({Code::triggerOutsideBank,pass,row,-1,manual,0,at+": trigger "+pitch(manual)+" is outside this pass's bank, "
      +noteName(bank)+" to "+noteName(bank+11)+". Choose a key in the bank or use custom mapping."});
    k.trigger=manual;
   }else if(s.mapping==Mapping::custom)
    return fail({Code::triggerMissing,pass,row,-1,-1,0,at+": choose a trigger. Custom mapping has no automatic keys."});
  }
  if(!between(k.trigger,0,127))
   return fail({Code::triggerRange,pass,row,-1,k.trigger,pass,at+": trigger "+pitch(k.trigger)+" is outside MIDI 0-127. "
    +(pass?fewer(pass):std::string())+(pass?"change":"Change")+(s.mapping==Mapping::originalRoot?" the mapping.":" the first trigger.")});
  if(const int j=owner[std::size_t(k.trigger)];j>=0){
   const Key& other=out.keys[std::size_t(j)];
   return fail({Code::duplicateTrigger,pass,row,-1,k.trigger,pass,at+": trigger "+pitch(k.trigger)+" is already used by pass "
    +std::to_string(other.pass+1)+", "+rowLabel(rows,other.row)+". Use consecutive mapping or choose another trigger."});
  }
  owner[std::size_t(k.trigger)]=i;
  k.low=k.high=k.trigger;
  if(s.mapping==Mapping::acrossKeys){k.low=s.low;k.high=s.high;}
  if(range){ // Same zone edges as tg::plan.
   if(i)k.low=out.keys.back().high+1;
   k.high=i+1==total?s.high:k.trigger+s.step/2;
  }
  out.keys.push_back(std::move(k));
 }

 out.layers=velocityLayers(s.levels);
 out.takes.reserve(std::size_t(total*layers));
 for(int i=0;i<total;++i){
  const Key& k=out.keys[std::size_t(i)];
  const auto frames=std::uint64_t(std::llround((k.hold+k.tail)*s.sampleRate));
  for(int j=0;j<layers;++j){
   out.takes.push_back({i,j});
   out.stats.audioSeconds+=k.hold+k.tail;
   out.stats.wavBytes+=44+frames*std::uint64_t(s.channels*s.bitDepth/8);
   out.stats.memoryBytes+=frames*2*sizeof(float);
  }
 }
 out.stats.keys=total;out.stats.takes=total*layers;
 out.stats.seconds=out.stats.audioSeconds+s.gap*out.stats.takes;
 out.stats.secondsWithoutLastGap=out.stats.seconds-s.gap;
 if(s.freeBytes>=0&&out.stats.wavBytes>std::uint64_t(s.freeBytes))
  return fail({Code::storage,-1,-1,-1,-1,0,"This needs about "+std::to_string(out.stats.wavBytes/1048576+1)+" MiB and "
   +std::to_string(s.freeBytes/1048576)+" MiB is free. Choose another WAV destination or record less."});
 if(s.sourcePolyphony>0)for(int i=0;i<count;++i)if(int(rows[std::size_t(i)].notes.size())>s.sourcePolyphony)
  out.warnings.push_back({Code::polyphony,-1,i,-1,int(rows[std::size_t(i)].notes.size()),0,"R"+rowLabel(rows,i).substr(1)+" sends "
   +std::to_string(rows[std::size_t(i)].notes.size())+" notes and the source plays "+std::to_string(s.sourcePolyphony)+". Some notes may be stolen."});
 for(int i=0;i<count;++i){
  const Row& r=rows[std::size_t(i)];const double left=r.hold*1000-lastOnsetMs(r.notes.size(),r.strumMs,r.late);
  if(r.notes.size()>1&&left<shortNoteMs)out.warnings.push_back({Code::shortNote,-1,i,int(r.notes.size())-1,int(left),0,"R"+rowLabel(rows,i).substr(1)
   +": the last note starts less than 25 ms before the chord ends, so takes may be refused. Shorten the strum or extend the hold."});
 }
 return out;
}
}
