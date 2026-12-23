#include "LivePair.h"
#include "AutoPlan.h"
#include "ChordPlan.h"
#include "NoteQueue.h"
#include "MidiLearn.h"
#include <climits>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "BinaryData.h"
#include "Input.h"
#include "InputTrace.h"

#include "Engine.h"
#include "BankSwap.h"
#include "ProjectState.h"
#include "Editing.h"
using namespace juce;
// juce::var::operator[](int) requires a valid array and an in-range index.
static var argument(const var& message,int index){
    if(auto* values=message.getArray())
        if(isPositiveAndBelow(index,values->size()))return values->getReference(index);
    return {};
}
struct Instrument : AudioProcessor, private Timer {
    tg::Engine engine;
    tg::Recorder rec;
    AudioFormatManager formats;
    File source;
    tg::Sample originalMain; // raw unedited audio, bounded for embedded recovery
    String status="Drop a WAV or record an input";
    std::atomic<float> meter{0},cursor{-1};
    std::atomic<bool> audition{false};
    bool lastAudition=false;
    std::atomic<int> command{0},state{0},revision{0};
    tg::LearnQueue learnQueue;tg::ChordLearner learner;
    int stateLoads=0; // tells the editor to reload its own part of the project
    std::atomic<uint64_t> instrumentChanges{0}; // lets a chord run notice that another instrument was loaded
    float threshold=-24, floorDb=-48;
    bool monitor=false,monitorWasAllowed=false;
    Hardware hw;
    tg::InputTrace trace;
    var model=JSON::parse(R"tg({"skin":"ion","scope":"selection","editorTab":"capture","editorGroups":{},"embedAudio":true,"uiScale":100,"waveformHeight":250,"inputMonitoring":true,"rootNote":60,"midiChannel":0,"threshold":-24,"off":-48,"preMs":150,"tailMs":0,"hold":500,"minMs":0,"maxLength":60,"monitorDb":-12,"fadeIn":0,"fadeOut":0,"prefix":"TG","edits":[],"history":[],"historyIndex":0,"favourites":[],"start":0,"end":0,"viewA":0,"viewB":1,"duration":0,"nativeMode":true,"ready":false,"norm":true,"zones":[],"slices":[],"notes":[],"rollLimit":60,"rollNorm":true,"factoryPresets":["Clean","Reese","Jungle","Dub","Vocal"],"presetNames":[],"fxOrder":["EQ + dynamics","distortion","modulation","delay","reverb + glitch"]})tg");
    File home=File::getSpecialLocation(File::userMusicDirectory).getChildFile("TG Capture");
    File folder=home,processed;
    // Machine preference, never restored from a DAW project or instrument.
    File defaultPresets() const { return home.getChildFile("Presets"); }
    File presetRoot=defaultPresets();
    File soundFolder() const {
        return presetRoot==defaultPresets()?presetRoot:presetRoot.getChildFile("Sound Presets");
    }
    static File presetPreference(){
        return File::getSpecialLocation(File::userApplicationDataDirectory)
            .getChildFile("Application Support/Twisted Genetics/TG Capture/preset-folder.txt");
    }
    void refreshPresetFolder(){
        auto pref=presetPreference();
        auto path=pref.existsAsFile()?pref.loadFileAsString():String();
        presetRoot=File::isAbsolutePath(path)?File(path):defaultPresets();
    }
    bool rememberPresetFolder(const File& dir){
        auto pref=presetPreference();
        if(pref.getParentDirectory().createDirectory().failed()||
           !pref.replaceWithText(dir.getFullPathName()))return false;
        presetRoot=dir;
        return true;
    }
    tg::LivePair livePair;
    int midiChannel=0,hwIndex=0,hwChannel=0;
    bool resample=false,rolling=false,capturePage=true,lastMidiBlocked=false,lastExternalCapture=false;float gainIn=1,monitorGain=.25;
    std::atomic<int> midiOn{0},midiOff{0},elapsed{0};
    std::atomic<bool> changed{true},redraw{true};
    var defaults(){return JSON::parse(String::fromUTF8(BinaryData::defaults_json,BinaryData::defaults_jsonSize));}
    void set(Identifier k,var v){model.getDynamicObject()->setProperty(k,v);}
    #include "Setup.h"
    Instrument():AudioProcessor(BusesProperties().withInput("Capture",AudioChannelSet::stereo(),true)
                                  .withOutput("Main",AudioChannelSet::stereo(),true)){
        formats.registerBasicFormats();set("synth",defaults());set("folder",home.getFullPathName());configure();startTimerHz(50);
    }
    ~Instrument() override{stopTimer();noteOff();endChord();}
    const String getName()const override{return "TG Capture";}
    bool acceptsMidi()const override{return true;}
    bool producesMidi()const override{return false;}
    bool isMidiEffect()const override{return false;}
    double getTailLengthSeconds()const override{return 4;}
    int getNumPrograms()override{return 1;}
    int getCurrentProgram()override{return 0;}
    void setCurrentProgram(int)override{}
    const String getProgramName(int)override{return {};}
    void changeProgramName(int,const String&)override{}
    bool hasEditor()const override{return true;}
    AudioProcessorEditor* createEditor()override;
    bool isBusesLayoutSupported(const BusesLayout& b)const override{
        return b.getMainOutputChannelSet()==AudioChannelSet::stereo()&&b.getMainInputChannelSet().size()<=2;
    }
    void prepareToPlay(double sr,int)override{
        engine.sr=sr;engine.reset();rec.setup(sr);trace.setup(sr);configure();state=0;command=0;lastMidiBlocked=lastExternalCapture=false;
    }
    void releaseResources()override{engine.reset();}
    bool load(File path,bool keep=false){
        std::unique_ptr<AudioFormatReader> rd(formats.createReaderFor(path));
        if(!rd||rd->lengthInSamples<4||rd->lengthInSamples>30000000||rd->sampleRate<=0){
            const ScopedLock lock(getCallbackLock());status="Cannot read WAV or file exceeds 30M frames";return false;
        }
        int n=int(rd->lengthInSamples);
        AudioBuffer<float> data(2,n);
        if(!rd->read(&data,0,n,0,true,true))return false;
        tg::Sample s;s.rate=rd->sampleRate;
        s.left.assign(data.getReadPointer(0),data.getReadPointer(0)+n);
        s.right.assign(data.getReadPointer(1),data.getReadPointer(1)+n);
        if(rd->numChannels==1)s.right=s.left;
        return installSample(std::move(s),path,keep,int(rd->bitsPerSample),int(rd->numChannels));
    }
    bool installSample(tg::Sample s,File path,bool keep,int bits,int channels){
        if(s.size()<4||s.left.size()!=s.right.size()||!std::isfinite(s.rate)||s.rate<=0)return false;
        s.analyse();int n=s.size();double rate=s.rate;
        tg::Sample raw;
        if(tg::archive::valid(s)&&size_t(n)<=(tg::archive::maxBytes-32)/8)raw=s;
        const ScopedLock lock(getCallbackLock());
        ++instrumentChanges;engine.reset();std::swap(engine.wave,s);std::swap(originalMain,raw);source=path;
        double dur=1000.*n/rate;
        if(!keep){
          int i=0;while(i<n-4&&std::max(std::abs(engine.wave.left[i]),std::abs(engine.wave.right[i]))<.001f)i++;
          set("start",i>=n-4?0.:1000.*i/rate);set("end",dur);set("viewA",0);set("viewB",dur);set("original",false);set("norm",true);set("allHitDecay",0);set("slices",var(Array<var>()));set("sliceOn",false);
          auto q=model["synth"].getDynamicObject();q->setProperty("loopStart",0);q->setProperty("loopEnd",100);
          undo.clear();redo.clear();set("undoCount",0);set("redoCount",0);set("edits",var(Array<var>()));
        }
        set("path",path.getFullPathName());set("file",path.getFileName());set("duration",dur);set("rate",rate);set("bits",bits);set("channels",channels);set("ready",true);
        set("peakBefore",.966051/engine.wave.gain);set("peakAfter",.966051);
        set("processedReady",false);configure();changed=redraw=true;
        status=path.getFileName()+"    /    "+String(n/rate,3)+" s";++revision;return true;
    }
    bool readZone(File path,tg::Sample& sample){
        std::unique_ptr<AudioFormatReader> rd(formats.createReaderFor(path));
        if(!rd||rd->lengthInSamples<4||rd->lengthInSamples>30000000||rd->sampleRate<=0)return false;
        int n=int(rd->lengthInSamples);AudioBuffer<float> data(2,n);if(!rd->read(&data,0,n,0,true,true))return false;
        sample.rate=rd->sampleRate;sample.left.assign(data.getReadPointer(0),data.getReadPointer(0)+n);
        sample.right.assign(data.getReadPointer(1),data.getReadPointer(1)+n);if(rd->numChannels==1)sample.right=sample.left;
        sample.analyse();return true;
    }
    bool relinkZone(int slot,File path){
        if(slot<0||slot>=384)return false;
        auto list=model["zones"];var zone;
        for(int i=0;i<list.size();++i)if(int(list[i]["slot"])==slot){zone=list[i];break;}
        if(!zone.isObject())return false;
        tg::Sample sample;if(!readZone(path,sample)){status="Cannot open mapped WAV";changed=true;return false;}
        if((zone.hasProperty("frames")&&int(zone["frames"])!=sample.size())||(zone.hasProperty("rate")&&std::abs(double(zone["rate"])-sample.rate)>.01)){
            status="Mapped WAV length or rate differs";changed=true;return false;
        }
        const ScopedLock lock(getCallbackLock());++instrumentChanges;engine.reset();engine.zones[slot]=std::move(sample);
        auto* d=zone.getDynamicObject();d->setProperty("path",path.getFullPathName());d->setProperty("ready",true);
        d->setProperty("frames",engine.zones[slot].size());d->setProperty("rate",engine.zones[slot].rate);
        status="Relinked mapped WAV: "+path.getFileName();configure();changed=redraw=true;return true;
    }
    bool relink(File path){
        std::unique_ptr<AudioFormatReader> reader(formats.createReaderFor(path));
        const auto frames=std::llround(double(model["duration"])*double(model["rate"])*.001);
        if(!reader||reader->lengthInSamples!=frames||std::abs(reader->sampleRate-double(model["rate"]))>.01){
            const ScopedLock lock(getCallbackLock());status="Relink requires the original WAV length and sample rate";changed=true;return false;
        }
        const auto oldPath=model["path"].toString();
        if(!load(path,true))return false;
        for(auto& entry:*model["history"].getArray())if(entry.toString()==oldPath)entry=path.getFullPathName();
        auto ops=model["edits"];auto norm=model["norm"];
        if(!bool(model["original"]))for(int i=0;i<ops.size();i++){auto r=ops[i];edit(r[0].toString(),r[1],r[2],r[3],true);}
        {const ScopedLock lock(getCallbackLock());set("norm",norm);configure();status="Relinked "+path.getFileName();changed=redraw=true;}
        return true;
    }
    File originalDragFile(){
        if(source.existsAsFile())return source;
        if(originalMain.size()<4)return {};
        auto dir=File::getSpecialLocation(File::tempDirectory).getChildFile("TG Capture");
        if(!dir.createDirectory().wasOk())return {};
        auto f=dir.getChildFile("Recovered_"+Uuid().toString()+".wav");
        AudioBuffer<float> b(2,originalMain.size());
        b.copyFrom(0,0,originalMain.left.data(),originalMain.size());b.copyFrom(1,0,originalMain.right.data(),originalMain.size());
        std::unique_ptr<OutputStream> stream=f.createOutputStream();if(!stream)return {};
        WavAudioFormat wav;auto writer=wav.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(originalMain.rate).withNumChannels(2).withBitsPerSample(24));
        if(!writer||!writer->writeFromAudioSampleBuffer(b,0,b.getNumSamples()))return {};
        writer.reset();return f;
    }
    bool reloadOriginal(){
        if(originalMain.size()>=4)return installSample(originalMain,source,true,int(model["bits"]),int(model["channels"]));
        return source.existsAsFile()&&load(source,true);
    }
    void processBlock(AudioBuffer<float>& b,MidiBuffer& midi)override{
        ScopedNoDenormals quiet;
        auto out=getBusBuffer(b,false,0);
        const int inputs=resample?2:hwIndex>0?(hw.active?2:0):getTotalNumInputChannels();
        auto* L=out.getWritePointer(0);auto* R=out.getWritePointer(1);
        const int cmd=command.exchange(0);
        if(cmd==4){engine.reset();audition=false;}
        if(cmd==6&&inputs>0&&rec.mode==tg::Recorder::idle&&rec.filled>=4){
            rec.length=std::min(rec.filled,int(engine.sr*5));
            rec.first=(rec.head+int(rec.l.size())-rec.length)%int(rec.l.size());
            rec.mode=tg::Recorder::ready;
        }
        if(rec.mode!=tg::Recorder::ready){
            if(cmd==3)rec.stop();
            if(inputs>0&&(rec.mode==tg::Recorder::idle||rec.mode==tg::Recorder::armed)){
                if(cmd==1)rec.mode=tg::Recorder::armed;
                if(cmd==2)rec.begin(false);
            }
        }
        const bool externalCapture=tg::Recorder::externalCaptureActive(resample,rec.mode);
        const bool midiBlocked=tg::Recorder::blocksIncomingMidi(capturePage,resample,rec.mode);
        // Stop previous sample voices on entry; never replay blocked MIDI notes on exit.
        if((midiBlocked&&!lastMidiBlocked)||(externalCapture&&!lastExternalCapture)){
            engine.reset();audition=false;lastAudition=false;
        }
        lastMidiBlocked=midiBlocked;lastExternalCapture=externalCapture;
        if(externalCapture)audition=false;
        const bool down=audition.load();
        if(down!=lastAudition){
            if(down)engine.on(engine.p.root,1,17);else engine.off(engine.p.root,17);
            lastAudition=down;
        }
        if(cmd==5&&!externalCapture){engine.reset();engine.on(engine.p.root,1,0,true);}
        if(cmd==7&&!externalCapture&&!capturePage&&engine.p.mode){engine.reset();engine.on(engine.p.root,1,0,true,true);}
        auto it=midi.begin();float peak=0,head=-1;
        const auto high=Decibels::decibelsToGain(threshold),low=Decibels::decibelsToGain(std::min(threshold-1,floorDb));
        for(int i=0;i<b.getNumSamples();++i){
            while(it!=midi.end()&&(*it).samplePosition<=i){
                auto ev=*it++;if(ev.numBytes==2&&(ev.data[0]&240)==208)engine.pressure=ev.data[1]/127.;if(ev.numBytes<3)continue;
                auto d=ev.data;int type=d[0]&240,ch=1+(d[0]&15);
                if(d[0]==191)livePair.accept(d[0],d[1],d[2]);
                if(midiChannel>0&&midiChannel!=ch)continue;
                if(learnQueue.enabled.load(std::memory_order_relaxed))learnQueue.push(d[0],d[1],d[2]);
                if(type==224)engine.bend=((d[1]+128*d[2])-8192)/4096.;
                if(type==176&&d[1]==1)engine.wheel=d[2]/127.;
                if(type==144&&d[2]){++midiOn;if(!midiBlocked)engine.on(d[1],d[2]/127.f,ch);}
                else if(type==128||type==144){++midiOff;engine.off(d[1],ch);}
                else if(type==176&&(d[1]==123||d[1]==120))engine.reset();
            }
            float x=inputs?L[i]:0,y=inputs>1?R[i]:x;
            if(hwIndex!=0){x=y=0;if(hwIndex>0&&hw.active)hw.get(x,y);}
            else if(hwChannel==1)y=x;else if(hwChannel==2)x=y;
            x*=gainIn;y*=gainIn;
            engine.frame(L[i],R[i]);
            if(monitor&&!resample){L[i]+=x*monitorGain;R[i]+=y*monitorGain;}
            if(!engine.p.dry){
             auto& e=engine;auto& p=e.p;
             double tracking=p.key*e.lastKey+p.velocity*e.lastV+p.wheel*e.wheel+p.pressure*e.pressure;
             e.fx.tick(L[i],R[i],e.sr,tracking+4*e.m[2],tracking+4*e.m[5],e.m[6],e.m[7]);
            }
            L[i]=jlimit(-1.f,1.f,L[i]);R[i]=jlimit(-1.f,1.f,R[i]);
            if(resample){x=L[i];y=R[i];}
            trace.push(x,y);peak=std::max(peak,std::max(std::abs(x),std::abs(y)));
            if(inputs&&(rolling||rec.mode!=tg::Recorder::idle||rec.pre>0))rec.frame(x,y,high,low);
        }
        elapsed=rec.length;
        for(auto& v:engine.voices)if(v.note>=0&&v.region.zone<0&&engine.wave.size()>0)head=float(v.pos/engine.wave.size());
        cursor=head;state=int(rec.mode);meter=std::max(peak,meter.load()*.91f);midi.clear();
    }
    #include "AutoSampler.h"
    #include "ChordRun.h"
    #include "ChordLibrary.h"
    void timerCallback()override{
        if(phase!=inactive){autoTick();return;}
        if(state!=tg::Recorder::ready)return;
        int n,offset;double sr;
        {const ScopedLock lock(getCallbackLock());if(rec.mode!=tg::Recorder::ready)return;
         n=rec.length;offset=rec.first;sr=engine.sr;}
        AudioBuffer<float> data(2,n);
        {const ScopedLock lock(getCallbackLock());
         if(rec.mode!=tg::Recorder::ready||rec.length!=n||sr!=engine.sr)return;
         int a=std::min(n,int(rec.l.size())-offset);
         for(int c=0;c<2;c++){
             auto& from=c?rec.r:rec.l;data.copyFrom(c,0,from.data()+offset,a);
             if(a<n)data.copyFrom(c,a,from.data(),n-a);
         }
         rec.mode=tg::Recorder::idle;state=0;}
        if(n<sr*double(model["minMs"])*.001){status="Short take discarded";changed=true;if(bool(model["autoEnabled"]))command=1;return;}
        auto dir=folder;
        auto dest=nextFile();
        bool ok=false;
        if(dir.createDirectory().wasOk()){
            std::unique_ptr<OutputStream> stream=dest.createOutputStream();
            if(stream){
                WavAudioFormat wav;
                auto writer=wav.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(sr).withNumChannels(2).withBitsPerSample(24));
                if(writer)ok=writer->writeFromAudioSampleBuffer(data,0,n);
            }
        }
        if(ok){remember(dest);load(dest);if(bool(model["autoEnabled"]))command=1;}else{const ScopedLock lock(getCallbackLock());status="Save failed. Check Music folder permissions.";}
    }
    std::vector<tg::Sample> undo,redo;
    File nextFile(){return folder.getNonexistentChildFile(File::createLegalFileName(model["prefix"].toString())+"_Take_"+Time::getCurrentTime().formatted("%Y%m%d_%H%M%S"),".wav",false);}
    void remember(File f){auto a=model["history"].getArray();auto path=f.getFullPathName();int index=a->indexOf(var(path));if(index>=0)a->remove(index);a->insert(0,path);set("historyIndex",1);}
    void getStateInformation(MemoryBlock& bytes)override{
        bool embed;{const ScopedLock lock(getCallbackLock());embed=bool(model["embedAudio"]);}
        try{saveState(bytes,embed,false);}catch(const std::bad_alloc&){linkedFallback(bytes);}
    }
    void linkedFallback(MemoryBlock& bytes){
        const ScopedLock lock(getCallbackLock());
        auto fallback=JSON::parse(JSON::toString(model,true));fallback.getDynamicObject()->setProperty("embeddedAudioComplete",false);
        bytes.reset();MemoryOutputStream o(bytes,false);o.writeString(JSON::toString(fallback,true));
        status="Incomplete embedding. Host memory or state size exceeded. Saved references only.";changed=true;
    }
    bool saveState(MemoryBlock& bytes,bool embed,bool preset){
        bool all=true;
        std::vector<tg::archive::Entry> samples;
        std::string json;
        {
            const ScopedLock lock(getCallbackLock());
            size_t used=16;
            if(embed){
                auto add=[&](unsigned slot,const tg::Sample& sample){
                    if(!tg::archive::valid(sample)){all=false;return;}
                    auto cost=16+8*sample.left.size();
                    if(cost>tg::archive::maxBytes-used){all=false;return;}
                    if(!preset&&used+cost>size_t(INT_MAX)-tg::project::maxMetadata-20){used=size_t(INT_MAX);all=false;return;}
                    samples.push_back({slot,sample});used+=cost;
                };
                if(model["path"].toString().isNotEmpty())add(0,originalMain);
                auto zs=model["zones"];
                for(int i=0;i<zs.size();++i){
                    int slot=zs[i]["slot"];if(slot>=0&&slot<384)add(unsigned(slot+1),engine.zones[slot]);
                }
            }
            auto snapshot=JSON::parse(JSON::toString(model,true));
            if(!preset&&embed&&used>size_t(INT_MAX)-tg::project::maxMetadata-20){linkedFallback(bytes);return false;}
            auto* meta=snapshot.getDynamicObject();
            meta->setProperty("embeddedAudioComplete",embed&&all);
            meta->setProperty("autoBusy",false);meta->removeProperty("midiPorts");
            if(preset){
                if(embed&&!all)return false;
                meta->setProperty("history",var(Array<var>()));meta->setProperty("historyIndex",0);
                meta->setProperty("favourites",var(Array<var>()));meta->setProperty("embedAudio",true);
                meta->removeProperty("captureSetup"); // belongs to the project, not to the sound
                meta->setProperty("instrumentType",embed?"portable":"linked");
            }
            if(embed&&!all){status="Incomplete embedding. Check missing samples and state size.";changed=true;}
            json=JSON::toString(snapshot,true).toStdString();
        }
        std::vector<uint8_t> packed;
        if(tg::project::encode(json,samples,packed)){
            if(!preset&&packed.size()>size_t(INT_MAX)){const ScopedLock lock(getCallbackLock());linkedFallback(bytes);return false;}
            bytes.replaceAll(packed.data(),packed.size());return true;
        }else{
            if(preset)return false;
            const ScopedLock lock(getCallbackLock());status="Embedding failed. Saved references only.";changed=true;
            auto fallback=JSON::parse(String::fromUTF8(json.c_str()));
            fallback.getDynamicObject()->setProperty("embeddedAudioComplete",false);
            MemoryOutputStream o(bytes,false);o.writeString(JSON::toString(fallback,true));return false;
        }
    }
    void setStateInformation(const void* data,int size)override{
        if(size>0)readState(data,size_t(size),false);
    }
    bool readState(const void* data,size_t size,bool preset){
        std::string json;std::vector<tg::archive::Entry> samples;
        if(size<=0||!tg::project::decode(static_cast<const uint8_t*>(data),size_t(size),json,samples)){
            const ScopedLock lock(getCallbackLock());status="Invalid project state";changed=true;return false;
        }
        auto x=JSON::parse(String::fromUTF8(json.data(),int(json.size())));
        if(!x["synth"].isObject()||!x["history"].isArray()||!x["zones"].isArray()||x["fxOrder"].size()!=5)return false;
        if(x["zones"].size()>384)return false;
        std::array<bool,384> seen{};for(int i=0;i<x["zones"].size();++i){auto zone=x["zones"][i];int slot=zone["slot"];if(!zone.isObject()||!zone.hasProperty("slot")||slot<0||slot>=384||seen[slot])return false;seen[slot]=true;}
        if(!x["edits"].isArray())x.getDynamicObject()->setProperty("edits",var(Array<var>()));
        for(int i=0;i<x["edits"].size();i++)if(x["edits"][i].size()!=4)return false;
        if(!x.hasProperty("embedAudio"))x.getDynamicObject()->setProperty("embedAudio",true);
        const ScopedLock lock(getCallbackLock());
        if(preset){
            auto* obj=x.getDynamicObject();
            for(auto k:{"history","historyIndex","folder","favourites","skin","uiScale","prefix","inputMonitoring","rollActive","autoEnabled"})obj->setProperty(k,model[k]);
            obj->removeProperty("captureSetup");if(model.hasProperty("captureSetup"))obj->setProperty("captureSetup",model["captureSetup"]); // the sampler setup stays
            if(!x.hasProperty("chordCapture")&&model.hasProperty("chordCapture"))obj->setProperty("chordCapture",model["chordCapture"]); // an older preset keeps the current progression
            if(x["instrumentType"].toString()=="portable"){
                auto has=[&](unsigned slot){return std::any_of(samples.begin(),samples.end(),[slot](const auto& a){return a.slot==slot;});};
                if(x["path"].toString().isNotEmpty()&&!has(0))return false;
                for(int i=0;i<x["zones"].size();++i)if(!has(unsigned(int(x["zones"][i]["slot"])+1)))return false;
            }else if(x["instrumentType"].toString()!="linked")return false;
        }
        ++stateLoads;++instrumentChanges;undo.clear();redo.clear();redoOps.clear();engine.reset();engine.wave={};originalMain={};source=File();
        for(auto& zone:engine.zones)zone={};
        auto ports=model["midiPorts"];model=x;set("midiPorts",ports);set("autoBusy",false);beforeAB=bool(model["originalNorm"]);if(!model.hasProperty("originalNorm"))beforeAB=bool(model["norm"]);set("undoCount",0);set("redoCount",0);set("ready",false);folder=File(x["folder"].toString());
        status="Drop a WAV or record an input";
        const auto path=model["path"].toString();
        if(path.isNotEmpty()){
            bool loaded=false;
            for(auto& e:samples)if(e.slot==0){
                loaded=installSample(std::move(e.sample),File(path),true,int(model["bits"]),int(model["channels"]));
                break;
            }
            if(!loaded)loaded=load(File(path),true);
            if(!loaded){set("ready",false);status="Missing WAV - relink required";}
            else if(!File(path).existsAsFile())status="Restored embedded WAV";
        }
        restore(samples);
        if(model.hasProperty("embeddedAudioComplete")&&bool(model["embedAudio"])&&!bool(model["embeddedAudioComplete"]))status+=" | Incomplete embedding, check external WAVs";
        for(int i=0;i<model["zones"].size();++i){int slot=model["zones"][i]["slot"];if(engine.zones[slot].size()<4){status+=" | Missing mapped WAV";break;}}
        changed=redraw=true;return true;
    }
    // The instrument fields of a model, emptied. Preferences and history stay.
    static void blankModel(var& m,const String& target){
        auto set=[&](Identifier k,var v){m.getDynamicObject()->setProperty(k,v);};
        for(auto k:{"zones","slices","edits","notes"})set(k,var(Array<var>()));
        for(auto k:{"sliceOn","zoneOn","ready","processedReady","original"})set(k,false);
        for(auto k:{"allHitDecay","start","end","duration","viewA","rate","bits","channels","peakBefore","peakAfter","historyIndex","undoCount","redoCount","sliceSelected","zoneSelected","fadeIn","fadeOut"})set(k,0);
        set("viewB",1);set("path","");set("file","");set("scope","selection");set("analysisResult",var());
        set("instrumentMode",target);set("editorTab",target);
        if(auto* synth=m["synth"].getDynamicObject()){synth->setProperty("loopStart",0);synth->setProperty("loopEnd",100);}
    }
    // Called on a confirmed mode change with the audio callback lock held.
    void discardInstrument(const String& target){
        if(target!="map"&&target!="slice"&&target!="playback"&&target!="capture")return;
        ++instrumentChanges;engine.clearSamples();originalMain={};source=File();processed=File();
        undo.clear();redo.clear();redoOps.clear();beforeAB=true;
        command=0;audition=false;lastAudition=false;cursor=-1;
        blankModel(model,target);
        configure();status="Drop a WAV or record an input";++revision;changed=redraw=true;
    }
    #include "InstrumentFiles.h"
    #include "Actions.h"
};
#include "Editor.h"
AudioProcessorEditor* Instrument::createEditor(){return new AlloyEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument();}

