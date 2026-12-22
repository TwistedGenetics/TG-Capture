// J13 chord planner. Deterministic: fixed vectors, plus a fixed-seed sweep against a separate oracle.
#include "../Source/ChordPlan.h"
#include "../Source/AutoPlan.h"
#include "../Source/Engine.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
using namespace tg::chord;
static int checks=0;
// Not assert(): a Release build defines NDEBUG.
#define CHECK(x) do{++checks;if(!(x)){std::cerr<<"FAILED line "<<__LINE__<<": " #x "\n";std::exit(1);}}while(0)
using Notes=std::vector<int>;

static Row row(std::string name,int root,Notes notes,double hold=4,double tail=2){
 Row r;r.name=std::move(name);r.root=root;r.notes=std::move(notes);r.hold=hold;r.tail=tail;return r;
}
static std::vector<Row> bristol(){
 return {row("Dm9",62,{62,65,69,72,76}),row("Bbmaj7",58,{58,62,65,69}),row("Fmaj7",53,{53,57,60,64}),row("Cadd9",60,{60,64,67,74})};
}
static Settings golden(){Settings s;s.passes=3;s.levels={32,80,127};s.sampleRate=44100;return s;}
static Notes triggers(const Plan& p){Notes out;for(auto& k:p.keys)out.push_back(k.trigger);return out;}
static Notes offsets(const Plan& p,int rows){Notes out;for(std::size_t i=0;i<p.keys.size();i+=std::size_t(rows))out.push_back(p.keys[i].sourceOffset);return out;}
static Issue rejected(const std::vector<Row>& r,const Settings& s,Code c){
 auto p=make(r,s);
 if(p.error.code!=c)std::cerr<<"got "<<int(p.error.code)<<": "<<p.error.message<<"\n";
 CHECK(p.error.code==c);CHECK(!p.ok());CHECK(!p.error.message.empty());
 CHECK(p.keys.empty()&&p.takes.empty()&&p.layers.empty()&&p.stats.takes==0);
 return p.error;
}
static bool says(const Issue& e,const char* text){return e.message.find(text)!=std::string::npos;}

static void goldenVector(){
 const Notes expected[12]={
  {62,65,69,72,76},{58,62,65,69},{53,57,60,64},{60,64,67,74},
  {74,77,81,84,88},{70,74,77,81},{65,69,72,76},{72,76,79,86},
  {86,89,93,96,100},{82,86,89,93},{77,81,84,88},{84,88,91,98}};
 const auto p=make(bristol(),golden());
 CHECK(p.ok());CHECK(p.keys.size()==12);CHECK(p.takes.size()==36);CHECK(p.warnings.empty());
 for(int i=0;i<12;++i){
  auto& k=p.keys[std::size_t(i)];
  CHECK(k.notes==expected[i]);CHECK(k.trigger==48+i&&k.low==48+i&&k.high==48+i);
  CHECK(k.pass==i/4&&k.row==i%4);CHECK(k.playbackPitch==0);
 }
 CHECK(noteName(48)=="C2"&&noteName(59)=="B2"&&noteName(52)=="E2"&&noteName(60)=="C3"&&noteName(0)=="C-2"&&noteName(127)=="G8");
 CHECK(noteName(-1)=="B-3"&&noteName(-12)=="C-3");
 // Pass, then row, then velocity. The whole progression finishes before the pitch moves.
 for(int i=0;i<36;++i)CHECK(p.takes[std::size_t(i)].key==i/3&&p.takes[std::size_t(i)].layer==i%3);
 CHECK(p.layers.size()==3);
 CHECK(p.layers[0].velocity==32&&p.layers[0].vlo==1&&p.layers[0].vhi==56);
 CHECK(p.layers[1].velocity==80&&p.layers[1].vlo==57&&p.layers[1].vhi==103);
 CHECK(p.layers[2].velocity==127&&p.layers[2].vlo==104&&p.layers[2].vhi==127);
 CHECK(p.stats.keys==12&&p.stats.takes==36);
 CHECK(p.stats.audioSeconds==216&&p.stats.seconds==234&&p.stats.secondsWithoutLastGap==233.5);
 CHECK(p.stats.wavBytes==57155184);   // 216 s x 44100 x 6, plus 36 headers of 44 bytes
 CHECK(p.stats.memoryBytes==76204800);
}

static void passes(){
 auto s=golden();s.passes=8;s.startOctave=-3;
 auto p=make(bristol(),s);CHECK(p.ok());CHECK(p.keys.size()==32);
 CHECK((offsets(p,4)==Notes{-36,-24,-12,0,12,24,36,48}));
 CHECK(p.keys.back().trigger==79);CHECK((p.keys.back().notes==Notes{108,112,115,122}));
 // Eight passes from octave 0 fail at pass 6, row 1, note 3 (69 + 60).
 s.startOctave=0;auto e=rejected(bristol(),s,Code::sourceRange);
 CHECK(e.pass==5&&e.row==0&&e.note==2&&e.value==129&&e.fitPasses==5);
 CHECK(says(e,"Pass 6, row 1 (Dm9), note 3")&&says(e,"Reduce passes to 5"));
 s.passes=e.fitPasses;CHECK(make(bristol(),s).ok());
 s.passes=8;s.direction=Direction::descending;e=rejected(bristol(),s,Code::sourceRange);
 CHECK(e.pass==5&&e.row==1&&e.note==0&&e.value==-2);CHECK(says(e,"below MIDI 0"));
 s.direction=Direction::alternating;p=make(bristol(),s);CHECK(p.ok());
 CHECK((offsets(p,4)==Notes{0,12,-12,24,-24,36,-36,48}));
 s.passes=3;s.direction=Direction::descending;CHECK((offsets(make(bristol(),s),4)==Notes{0,-12,-24}));
 s.interval=7;CHECK((offsets(make(bristol(),s),4)==Notes{0,-7,-14}));
 // A first pass that cannot fit has no smaller pass count to suggest.
 s=golden();s.startOctave=3;s.transpose=24;e=rejected(bristol(),s,Code::sourceRange);
 CHECK(e.pass==0&&e.fitPasses==0&&!says(e,"Reduce passes"));
}

static void transposition(){
 auto s=golden();s.transpose=5;auto p=make(bristol(),s);
 CHECK((p.keys[0].notes==Notes{67,70,74,77,81}));CHECK((p.keys[4].notes==Notes{79,82,86,89,93}));
 CHECK(p.keys[0].sourceRoot==67&&p.keys[0].trigger==48);
 // Recording pitch moves the source. Compensation is a separate choice.
 s=golden();s.recordPitch=12;p=make(bristol(),s);
 CHECK((p.keys[0].notes==Notes{74,77,81,84,88}));CHECK(p.keys[0].playbackPitch==0);
 s.compensate=true;p=make(bristol(),s);CHECK(p.keys[0].playbackPitch==-12&&p.keys[11].playbackPitch==-12);
 CHECK(p.keys[4].sourceOffset==24);
 // Compensation alone does nothing, so ordinary octave passes are never corrected.
 s.recordPitch=0;p=make(bristol(),s);for(auto& k:p.keys)CHECK(k.playbackPitch==0);
 // Learned order, wide intervals and a rootless voicing survive.
 Row learned=row("Learned",60,{76,52,67,71});learned.bass=52;learned.inversion=2;s=Settings{};s.transpose=-1;
 p=make({learned},s);CHECK((p.keys[0].notes==Notes{75,51,66,70}));CHECK(p.keys[0].sourceRoot==59);
}

static void mappings(){
 auto s=golden();s.mapping=Mapping::whiteKeys;
 CHECK((triggers(make(bristol(),s))==Notes{48,50,52,53,55,57,59,60,62,64,65,67}));
 s.firstTrigger=49;CHECK(rejected(bristol(),s,Code::triggerNotWhite).value==49);
 s.firstTrigger=48;s.mapping=Mapping::octaveBanks;
 CHECK((triggers(make(bristol(),s))==Notes{48,49,50,51,60,61,62,63,72,73,74,75}));

 // The last bank may be partly filled, but not cut off.
 std::vector<Row> eight(8,row("C",60,{60,64,67})),nine(9,eight[0]),twelve(12,eight[0]),thirteen(13,eight[0]);
 s=Settings{};s.mapping=Mapping::octaveBanks;s.passes=2;s.firstTrigger=108;
 auto p=make(eight,s);CHECK(p.ok()&&p.keys.back().trigger==127);
 auto e=rejected(nine,s,Code::triggerRange);CHECK(e.pass==1&&e.row==8&&e.value==128&&e.fitPasses==1);
 s.firstTrigger=48;CHECK(make(twelve,s).ok());CHECK(rejected(thirteen,s,Code::bankTooWide).value==13);

 s=Settings{};s.firstTrigger=120;CHECK(make(eight,s).keys.back().trigger==127);
 e=rejected(nine,s,Code::triggerRange);CHECK(e.pass==0&&e.row==8&&e.value==128);CHECK(says(e,"Pass 1, row 9 (C)"));
 s.mapping=Mapping::whiteKeys;CHECK(make({5,eight[0]},s).keys.back().trigger==127);rejected({6,eight[0]},s,Code::triggerRange);

 s=golden();s.mapping=Mapping::originalRoot;
 CHECK((triggers(make(bristol(),s))==Notes{62,58,53,60,74,70,65,72,86,82,77,84}));
 // The trigger is the root as heard: 12 up while recording, back at pitch when compensated.
 s.recordPitch=12;CHECK(make(bristol(),s).keys[0].trigger==74);
 s.compensate=true;CHECK(make(bristol(),s).keys[0].trigger==62);
 auto repeat=bristol();repeat[3]=repeat[0];s=golden();s.mapping=Mapping::originalRoot;
 e=rejected(repeat,s,Code::duplicateTrigger);CHECK(e.pass==0&&e.row==3&&e.value==62);
 CHECK(says(e,"Pass 1, row 4 (Dm9)")&&says(e,"pass 1, row 1 (Dm9)"));
 s.mapping=Mapping::consecutive;CHECK(make(repeat,s).ok());
 // Octave-related roots only collide on a later pass.
 s.mapping=Mapping::originalRoot;s.levels={100};e=rejected({row("low",48,{48}),row("high",60,{60})},s,Code::duplicateTrigger);
 CHECK(e.pass==1&&e.row==0&&e.fitPasses==1);
 // A rootless chord can have valid notes and an impossible root trigger.
 s.passes=1;s.transpose=10;CHECK(rejected({row("rootless",120,{100})},s,Code::triggerRange).value==130);

 s=golden();s.passes=1;s.overrides={-1,36,-1,-1};CHECK((triggers(make(bristol(),s))==Notes{48,36,50,51}));
 s.overrides={0,-1,-1,-1};CHECK((triggers(make(bristol(),s))==Notes{0,49,50,51}));
 s.overrides={-1,48,-1,-1};e=rejected(bristol(),s,Code::duplicateTrigger);CHECK(e.row==1&&e.value==48);
 s.overrides={-1};rejected(bristol(),s,Code::setting);
 s.overrides={-1,-1,-1,128};CHECK(rejected(bristol(),s,Code::triggerRange).row==3);
}

static void ranges(){
 // Interval zones must agree with the existing Notes planner.
 for(int step=1;step<=24;++step){
  Settings s;s.mapping=Mapping::rootRange;s.low=24;s.high=96;s.step=step;s.levels={32,80,127};
  auto p=make({row("m",60,{60,63,67})},s);const auto old=tg::plan(24,96,step,{32,80,127});
  CHECK(p.ok());CHECK(p.takes.size()==old.size());
  for(std::size_t i=0;i<old.size();++i){
   auto& k=p.keys[std::size_t(p.takes[i].key)];auto& v=p.layers[std::size_t(p.takes[i].layer)];
   CHECK(k.trigger==old[i].note&&k.low==old[i].low&&k.high==old[i].high);
   CHECK(v.velocity==old[i].velocity&&v.vlo==old[i].vlo&&v.vhi==old[i].vhi);
   CHECK((k.notes==Notes{old[i].note,old[i].note+3,old[i].note+7}));
  }
 }
 Settings s;s.mapping=Mapping::rootRange;s.low=108;s.high=127;s.step=12;
 auto e=rejected({row("m",60,{60,63,67,70})},s,Code::sourceRange);CHECK(e.note==3&&e.value==130&&says(e,"Root C8"));
 s.low=60;s.high=48;rejected({row("m",60,{60})},s,Code::triggerRange);
 s.low=48;s.high=60;rejected(bristol(),s,Code::setting);
 s.passes=2;rejected({row("m",60,{60})},s,Code::setting);

 s=Settings{};s.mapping=Mapping::acrossKeys;s.low=36;s.high=84;s.firstTrigger=60;
 auto p=make({bristol()[0]},s);CHECK(p.ok()&&p.keys.size()==1);
 CHECK(p.keys[0].low==36&&p.keys[0].high==84&&p.keys[0].trigger==60);CHECK((p.keys[0].notes==bristol()[0].notes));
 s.firstTrigger=85;rejected({bristol()[0]},s,Code::triggerRange);
}

// Review 1: an override must obey its mapping. Only custom mapping is free-form.
static void overrideRules(){
 auto s=golden();s.mapping=Mapping::whiteKeys;Notes none(12,-1);
 // Every key, in every position: white is accepted where free, black never.
 const Notes automatic{48,50,52,53,55,57,59,60,62,64,65,67},blacks{1,3,6,8,10};
 for(int at=0;at<12;++at)for(int key=0;key<128;++key){
  s.overrides=none;s.overrides[std::size_t(at)]=key;const auto p=make(bristol(),s);
  bool black=false,taken=false;for(int b:blacks)black|=key%12==b;
  for(int i=0;i<12;++i)taken|=i!=at&&automatic[std::size_t(i)]==key;
  CHECK(p.error.code==(black?Code::triggerNotWhite:taken?Code::duplicateTrigger:Code::none));
  if(black)CHECK(p.keys.empty()&&p.takes.empty()&&p.error.pass==at/4&&p.error.row==at%4&&p.error.value==key&&p.error.fitPasses==0);
  if(p.ok()){auto want=automatic;want[std::size_t(at)]=key;CHECK(triggers(p)==want);} // others do not move
 }
 s.overrides=none;s.overrides[5]=49;auto e=rejected(bristol(),s,Code::triggerNotWhite);
 CHECK(says(e,"Pass 2, row 2 (Bbmaj7)")&&says(e,"C#2 (MIDI 49)")&&says(e,"custom mapping"));

 s=golden();s.mapping=Mapping::octaveBanks;
 for(int at=0;at<12;++at)for(int key=0;key<128;++key){
  s.overrides=none;s.overrides[std::size_t(at)]=key;const auto p=make(bristol(),s);
  const int start=48+12*(at/4);const bool inside=key>=start&&key<start+12;
  bool taken=false;for(int i=0;i<4;++i)taken|=i!=at%4&&start+i==key;
  CHECK(p.error.code==(!inside?Code::triggerOutsideBank:taken?Code::duplicateTrigger:Code::none));
  if(!inside)CHECK(p.keys.empty()&&p.takes.empty()&&p.error.pass==at/4&&p.error.row==at%4&&p.error.value==key);
 }
 s.overrides=none;s.overrides[4]=59;e=rejected(bristol(),s,Code::triggerOutsideBank);
 CHECK(says(e,"Pass 2, row 1 (Dm9)")&&says(e,"C3 to B3")&&says(e,"custom mapping"));
 // A bank starts at the first trigger, not at the nearest C.
 s.firstTrigger=53;s.overrides=none;s.overrides[0]=64;CHECK(make(bristol(),s).keys[0].trigger==64);
 s.overrides[0]=52;rejected(bristol(),s,Code::triggerOutsideBank);s.overrides[0]=65;rejected(bristol(),s,Code::triggerOutsideBank);

 // The same escapes are legal once custom is chosen.
 s=golden();s.passes=1;s.mapping=Mapping::custom;s.overrides={49,127,0,63};
 CHECK((triggers(make(bristol(),s))==Notes{49,127,0,63}));
 // Custom ignores the first trigger and still rejects gaps, repeats and bad keys.
 s.firstTrigger=1;CHECK((triggers(make(bristol(),s))==Notes{49,127,0,63}));
 s.overrides={49,-1,0,63};e=rejected(bristol(),s,Code::triggerMissing);CHECK(e.pass==0&&e.row==1&&says(e,"Pass 1, row 2"));
 s.overrides={};rejected(bristol(),s,Code::triggerMissing);
 s.overrides={49,127,0,49};CHECK(rejected(bristol(),s,Code::duplicateTrigger).row==3);
 s.overrides={49,128,0,63};rejected(bristol(),s,Code::triggerRange);s.overrides={49,-2,0,63};rejected(bristol(),s,Code::triggerRange);
 s.overrides={49,127,0};rejected(bristol(),s,Code::setting);
 // With overrides, a suggested pass count works once the list is trimmed to match.
 {auto t=golden();t.passes=8;t.overrides.assign(32,-1);const auto x=rejected(bristol(),t,Code::sourceRange);CHECK(x.fitPasses==5);
  t.passes=5;t.overrides.resize(20);CHECK(make(bristol(),t).ok());}
 // Two passes, pitches still planned normally.
 s.passes=2;s.overrides={10,20,30,40,50,60,70,80};auto p=make(bristol(),s);CHECK(p.ok()&&p.keys[4].trigger==50);
 CHECK((p.keys[4].notes==Notes{74,77,81,84,88}));
}

// Review 3: an inversion is limited by the notes in its own chord.
static void inversions(){
 for(int size=1;size<=16;++size){
  Row r=row("x",40,{});for(int i=0;i<size;++i)r.notes.push_back(40+i*3);
  for(int inversion=-2;inversion<=17;++inversion){
   r.inversion=inversion;const bool valid=inversion>=0&&inversion<size;const auto p=make({r},Settings{});
   CHECK(p.ok()==valid);
   if(valid)CHECK(p.keys[0].notes==r.notes); // described, never applied again
   else CHECK(p.error.code==Code::voicing&&p.error.row==0&&p.error.value==inversion&&p.keys.empty());
  }
 }
 auto rows=bristol();rows[0].inversion=4;CHECK(make(rows,golden()).ok()); // five notes
 rows[1].inversion=4;auto e=rejected(rows,golden(),Code::voicing);         // four notes
 CHECK(e.row==1&&says(e,"Row 2 (Bbmaj7)")&&says(e,"has 4")&&says(e,"0-3"));
 for(int v:{std::numeric_limits<int>::max(),std::numeric_limits<int>::min()}){rows[1].inversion=v;rejected(rows,golden(),Code::voicing);}
}

static void invalid(){
 const double nan=std::numeric_limits<double>::quiet_NaN(),inf=std::numeric_limits<double>::infinity();
 const int big=std::numeric_limits<int>::max(),small=std::numeric_limits<int>::min();
 rejected({},golden(),Code::rows);rejected(std::vector<Row>(129,row("C",60,{60})),golden(),Code::rows);
 auto bad=[&](auto change,Code c,int note=-1){auto r=bristol();change(r[2]);auto e=rejected(r,golden(),c);CHECK(e.row==2&&e.note==note);};
 bad([](Row& r){r.notes={};},Code::voicing);
 bad([](Row& r){r.notes.clear();for(int i=0;i<17;++i)r.notes.push_back(40+i);},Code::voicing);
 bad([](Row& r){r.notes={60,64,60};},Code::voicing,2);
 bad([](Row& r){r.notes={60,128};},Code::voicing,1);
 bad([&](Row& r){r.notes={small};},Code::voicing,0);
 bad([](Row& r){r.root=-1;},Code::voicing);
 bad([](Row& r){r.bass=40;},Code::voicing);bad([&](Row& r){r.bass=big;},Code::voicing);
 for(double v:{0.,.09,-1.,54.,nan,inf})bad([v](Row& r){r.hold=v;},Code::duration);
 for(double v:{-.1,51.5,nan,inf})bad([v](Row& r){r.tail=v;},Code::duration);
 for(double v:{-1.,2000.,nan,inf})bad([v](Row& r){r.strumMs=v;r.notes={53,57,60};},Code::strum);
 auto fits=bristol();fits[2].strumMs=1333;CHECK(make(fits,golden()).ok());
 fits[2].strumMs=8;CHECK(make(fits,golden()).keys[2].strumMs==8&&make(fits,golden()).stats.seconds==234);

 // Humanise values: one delay and one softness for every note, inside their limits, and inside the hold.
 auto feel=[](std::vector<int> late,std::vector<int> soft){return [late,soft](Row& r){r.late=late;r.soft=soft;};}; // the third chord has four notes
 bad(feel({0,0,0},{0,0,0,0}),Code::feel);bad(feel({0,0,0,0},{}),Code::feel);bad(feel({},{0,0,0,0}),Code::feel);bad(feel({0,0,0,0,0},{0,0,0,0,0}),Code::feel);
 for(int v:{-1,201,big,small})bad(feel({0,v,0,0},{0,0,0,0}),Code::feel);for(int v:{-1,51,big,small})bad(feel({0,0,0,0},{v,0,0,0}),Code::feel);
 bad([](Row& r){r.hold=.1;r.strumMs=0;r.late={0,0,0,100};r.soft={0,0,0,0};},Code::strum);
 {auto f=bristol();f[2].late={0,200,3,0};f[2].soft={0,50,1,9};const auto p=make(f,golden()),q=make(bristol(),golden());CHECK(p.ok()&&p.stats.seconds==q.stats.seconds);
  for(std::size_t i=0;i<p.keys.size();++i){CHECK(p.keys[i].notes==q.keys[i].notes&&p.keys[i].trigger==q.keys[i].trigger);if(i%4==2)CHECK(p.keys[i].late==f[2].late&&p.keys[i].soft==f[2].soft&&p.keys[i].lastOnset()==200+f[2].strumMs);else CHECK(p.keys[i].late.empty());}
  f[2].hold=.22;f[2].strumMs=0;CHECK(make(f,golden()).warnings.size()==1&&make(f,golden()).warnings[0].code==Code::shortNote);}

 auto with=[&](auto change,Code c){auto s=golden();change(s);rejected(bristol(),s,c);};
 for(int v:{0,9,big,small})with([v](Settings& s){s.passes=v;},Code::setting);
 for(int v:{-4,4,big,small})with([v](Settings& s){s.startOctave=v;},Code::setting);
 for(int v:{0,25,big,small})with([v](Settings& s){s.interval=v;},Code::setting);
 for(int v:{49,-49,big,small}){with([v](Settings& s){s.transpose=v;},Code::setting);with([v](Settings& s){s.recordPitch=v;},Code::setting);}
 for(int v:{-1,128,big,small})with([v](Settings& s){s.firstTrigger=v;},Code::triggerRange);
 for(double v:{-.1,30.1,nan,inf})with([v](Settings& s){s.gap=v;},Code::duration);
 for(Notes v:{Notes{},Notes{0},Notes{128},Notes{80,32},Notes{64,64},Notes{1,2,3,4}})with([v](Settings& s){s.levels=v;},Code::velocity);
 for(double v:{0.,nan,inf})with([v](Settings& s){s.sampleRate=v;},Code::setting);
 with([](Settings& s){s.bitDepth=20;},Code::setting);with([](Settings& s){s.channels=3;},Code::setting);
 with([](Settings& s){s.mapping=Mapping(9);},Code::setting);with([](Settings& s){s.direction=Direction(-1);},Code::setting);
}

static void limits(){
 // 128 keys x 3 layers fills the instrument exactly.
 std::vector<Row> rows(128,row("C",60,{60},.1,0));auto s=golden();s.passes=1;s.firstTrigger=0;
 auto p=make(rows,s);CHECK(p.ok()&&p.stats.takes==384&&p.keys.back().trigger==127);
 s.freeSlots=383;CHECK(rejected(rows,s,Code::slots).value==384);
 s=golden();s.freeSlots=35;auto e=rejected(bristol(),s,Code::slots);CHECK(e.fitPasses==2);
 s.passes=e.fitPasses;CHECK(make(bristol(),s).ok());
 s=golden();s.freeBytes=57155184;CHECK(make(bristol(),s).ok());
 s.freeBytes=57155183;rejected(bristol(),s,Code::storage);s.freeBytes=0;rejected(bristol(),s,Code::storage);
 s=golden();s.channels=1;s.bitDepth=16;CHECK(make(bristol(),s).stats.wavBytes==216ull*44100*2+36*44);
 // Mixed row lengths. The largest legal job must not overflow.
 auto mixed=bristol();mixed[1].hold=1;mixed[1].tail=.5;p=make(mixed,golden());
 CHECK(p.stats.audioSeconds==3*3*(6+1.5+6+6)&&p.stats.seconds==p.stats.audioSeconds+18);
 std::vector<Row> longest(128,row("C",60,{60},54,1));s=golden();s.passes=1;s.firstTrigger=0;s.sampleRate=768000;s.bitDepth=32;
 CHECK(make(longest,s).stats.wavBytes==384ull*(55ull*768000*8+44));
 // Polyphony is advice, never a refusal.
 s=golden();s.sourcePolyphony=4;p=make(bristol(),s);CHECK(p.ok()&&p.keys.size()==12);
 CHECK(p.warnings.size()==1&&p.warnings[0].row==0&&p.warnings[0].value==5&&p.warnings[0].code==Code::polyphony);
 // A strum that ends just inside the hold is legal, with a warning.
 for(int left=1;left<=60;++left){auto slow=bristol();slow[1].hold=1;slow[1].strumMs=(1000.-left)/3;p=make(slow,golden());CHECK(p.ok());
  CHECK(p.warnings.size()==(left<25?1u:0u));if(left<25)CHECK(p.warnings[0].code==Code::shortNote&&p.warnings[0].row==1&&p.warnings[0].note==3);}
}

// Load plans into the real J12d playback engine using the same fields configure() sets.
static void playback(){
 auto install=[](tg::Engine& e,const Plan& p){
  e.reset();e.nr=0;e.mappingActive=true;
  for(auto& t:p.takes){
   auto& k=p.keys[std::size_t(t.key)];auto& v=p.layers[std::size_t(t.layer)];
   auto& w=e.zones[std::size_t(e.nr)];w.rate=e.sr;w.left.assign(64,.1f);w.right=w.left;
   auto& r=e.regions[std::size_t(e.nr)];r={};r.zone=e.nr++;r.low=k.low;r.high=k.high;r.root=k.trigger;r.vmin=v.vlo;r.vmax=v.vhi;r.tune=k.playbackPitch;
  }
 };
 auto e=std::make_unique<tg::Engine>();
 for(auto m:{Mapping::consecutive,Mapping::whiteKeys,Mapping::octaveBanks,Mapping::originalRoot}){
  auto s=golden();s.mapping=m;const auto p=make(bristol(),s);CHECK(p.ok());install(*e,p);
  std::map<int,int> at;for(int i=0;i<int(p.keys.size());++i)at[p.keys[std::size_t(i)].trigger]=i;
  for(int n=0;n<128;++n)for(int v=1;v<128;++v){
   e->reset();e->on(n,float(v)/127.f);
   int sounding=0;const tg::Voice* voice=nullptr;for(auto& x:e->voices)if(x.note>=0){++sounding;voice=&x;}
   if(!at.count(n)){CHECK(sounding==0);continue;}
   CHECK(sounding==1);
   CHECK(voice->region.zone==at[n]*3+(v<=56?0:v<=103?1:2)); // the right chord and layer
   CHECK(voice->speed==1);                                  // at unity, whatever its source root
  }
 }
 auto s=golden();s.recordPitch=12;s.compensate=true;install(*e,make(bristol(),s));e->on(48,1);CHECK(std::abs(e->voices[0].speed-.5)<1e-12);
 s=Settings{};s.mapping=Mapping::acrossKeys;s.low=36;s.high=84;s.firstTrigger=60;install(*e,make({bristol()[0]},s));
 e->on(72,1);CHECK(std::abs(e->voices[0].speed-2)<1e-12);e->reset();e->on(60,1);CHECK(e->voices[0].speed==1);
}

// A second implementation, working from the brief one take at a time.
static void sweep(){
 std::uint32_t seed=13;auto pick=[&](int lo,int hi){seed=seed*1664525u+1013904223u;return lo+int((seed>>8)%std::uint32_t(hi-lo+1));};
 int good=0,refused=0;
 for(int n=0;n<20000;++n){
  std::vector<Row> rows;const int count=pick(1,14);
  for(int i=0;i<count;++i){
   Row r=row("r",pick(24,96),{});int x=pick(12,80);
   for(int j=pick(1,6);j>0;--j){r.notes.push_back(x);x+=pick(1,9);}
   rows.push_back(r);
  }
  Settings s;s.passes=pick(1,8);s.interval=pick(1,24);s.startOctave=pick(-3,3);s.transpose=pick(-12,12);
  s.recordPitch=pick(0,3)?0:12;s.compensate=pick(0,1)==1;s.direction=Direction(pick(0,2));s.mapping=Mapping(pick(0,3));s.firstTrigger=pick(0,127);
  if(pick(0,1))s.levels={32,80,127};

  bool possible=true;std::vector<Notes> notes;Notes keys;std::map<int,int> used;
  if(s.mapping==Mapping::octaveBanks&&count>12)possible=false;
  const Notes white{0,2,4,5,7,9,11};
  Notes whites;for(int o=0;o<30;++o)for(int w:white)if(o*12+w>=s.firstTrigger)whites.push_back(o*12+w);
  if(s.mapping==Mapping::whiteKeys&&whites[0]!=s.firstTrigger)possible=false;
  const int alternate[]={0,1,-1,2,-2,3,-3,4};
  for(int pass=0;pass<s.passes;++pass)for(int i=0;i<count;++i){
   const int m=s.direction==Direction::alternating?alternate[pass]:s.direction==Direction::descending?-pass:pass;
   const int shift=s.transpose+12*s.startOctave+m*s.interval+s.recordPitch,index=pass*count+i;
   Notes sent;for(int x:rows[std::size_t(i)].notes){sent.push_back(x+shift);if(x+shift<0||x+shift>127)possible=false;}
   int key=s.mapping==Mapping::consecutive?s.firstTrigger+index:s.mapping==Mapping::whiteKeys?whites[std::size_t(index)]
    :s.mapping==Mapping::octaveBanks?s.firstTrigger+pass*12+i:rows[std::size_t(i)].root+shift-(s.compensate?s.recordPitch:0);
   if(key<0||key>127||used[key]++)possible=false;
   notes.push_back(sent);keys.push_back(key);
  }
  if(notes.size()*s.levels.size()>384)possible=false;
  const auto p=make(rows,s);CHECK(p.ok()==possible);
  if(!possible){
   ++refused;CHECK(p.keys.empty()&&p.takes.empty());
   // Every suggested pass count must clear the reported problem on its own.
   if(p.error.fitPasses){auto t=s;t.passes=p.error.fitPasses;CHECK(t.passes<s.passes);
    if(p.error.code!=Code::slots)CHECK(make(rows,t).ok());else CHECK(make(rows,t).error.code!=Code::slots);}
   continue;
  }
  ++good;CHECK(p.keys.size()==notes.size());CHECK(triggers(p)==keys);
  for(std::size_t i=0;i<notes.size();++i)CHECK(p.keys[i].notes==notes[i]);
  CHECK(p.takes.size()==notes.size()*s.levels.size());
 }
 CHECK(good>1000&&refused>1000);
}

int main(){
 goldenVector();passes();transposition();mappings();ranges();overrideRules();inversions();invalid();limits();playback();sweep();
 std::cout<<"Chord planner passed "<<checks<<" checks: Bristol Mist, passes, mapping, overrides, inversions, zones, limits, J12d engine playback and sweep\n";
}
