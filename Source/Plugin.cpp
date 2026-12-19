#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "BinaryData.h"
#include "Input.h"

#include "Engine.h"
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
    String status="Drop a WAV or record an input";
    std::atomic<float> meter{0},cursor{-1};
    std::atomic<bool> audition{false};
    bool lastAudition=false;
    std::atomic<int> command{0},state{0},revision{0};
    float threshold=-24, floorDb=-48;
    bool monitor=false,monitorWasAllowed=false;
    Hardware hw;
    var model=JSON::parse(R"tg({"scope":"selection","editorTab":"capture","editorGroups":{},"uiScale":100,"waveformHeight":250,"inputMonitoring":true,"rootNote":60,"midiChannel":0,"threshold":-24,"off":-48,"preMs":150,"tailMs":0,"hold":500,"minMs":0,"maxLength":60,"monitorDb":-12,"fadeIn":0,"fadeOut":0,"prefix":"TG","edits":[],"history":[],"historyIndex":0,"favourites":[],"start":0,"end":0,"viewA":0,"viewB":1,"duration":0,"nativeMode":true,"ready":false,"norm":true,"zones":[],"slices":[],"notes":[],"rollLimit":60,"rollNorm":true,"factoryPresets":["Clean","Reese","Jungle","Dub","Vocal"],"presetNames":[],"fxOrder":["EQ + dynamics","distortion","modulation","delay","reverb + glitch"]})tg");
    File home=File::getSpecialLocation(File::userMusicDirectory).getChildFile("TG Capture");
    File folder=home,processed;
    int midiChannel=0,hwIndex=0,hwChannel=0;
    bool resample=false,rolling=false,capturePage=true,lastMidiBlocked=false,lastExternalCapture=false;float gainIn=1,monitorGain=.25;
    std::atomic<int> midiOn{0},midiOff{0},elapsed{0};
    std::atomic<bool> changed{true},redraw{true};
    var defaults(){return JSON::parse(String::fromUTF8(BinaryData::defaults_json,BinaryData::defaults_jsonSize));}
    void set(Identifier k,var v){model.getDynamicObject()->setProperty(k,v);}
    #include "Setup.h"
    Instrument():AudioProcessor(BusesProperties().withInput("Capture",AudioChannelSet::stereo(),true)
                                  .withOutput("Main",AudioChannelSet::stereo(),true)){
        formats.registerBasicFormats();set("synth",defaults());set("folder",home.getFullPathName());configure();startTimerHz(10);
    }
    ~Instrument() override{stopTimer();}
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
        engine.sr=sr;engine.reset();rec.setup(sr);configure();state=0;command=0;lastMidiBlocked=lastExternalCapture=false;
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
        s.analyse();
        const ScopedLock lock(getCallbackLock());
        engine.reset();std::swap(engine.wave,s);source=path;
        double dur=1000.*n/rd->sampleRate;
        if(!keep){
          int i=0;while(i<n-4&&std::max(std::abs(engine.wave.left[i]),std::abs(engine.wave.right[i]))<.001f)i++;
          set("start",i>=n-4?0.:1000.*i/rd->sampleRate);set("end",dur);set("viewA",0);set("viewB",dur);set("original",false);set("norm",true);set("slices",var(Array<var>()));set("sliceOn",false);
          auto q=model["synth"].getDynamicObject();q->setProperty("loopStart",0);q->setProperty("loopEnd",100);
          undo.clear();redo.clear();set("undoCount",0);set("redoCount",0);set("edits",var(Array<var>()));
        }
        set("path",path.getFullPathName());set("file",path.getFileName());set("duration",dur);set("rate",rd->sampleRate);set("bits",int(rd->bitsPerSample));set("channels",int(rd->numChannels));set("ready",true);
        set("peakBefore",.966051/engine.wave.gain);set("peakAfter",.966051);
        set("processedReady",false);configure();changed=redraw=true;
        status=path.getFileName()+"    /    "+String(n/rd->sampleRate,3)+" s";++revision;return true;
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
        auto it=midi.begin();float peak=0,head=-1;
        const auto high=Decibels::decibelsToGain(threshold),low=Decibels::decibelsToGain(std::min(threshold-1,floorDb));
        for(int i=0;i<b.getNumSamples();++i){
            while(it!=midi.end()&&(*it).samplePosition<=i){
                auto ev=*it++;if(ev.numBytes==2&&(ev.data[0]&240)==208)engine.pressure=ev.data[1]/127.;if(ev.numBytes<3)continue;
                auto d=ev.data;int type=d[0]&240,ch=1+(d[0]&15);
                if(midiChannel>0&&midiChannel!=ch)continue;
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
            peak=std::max(peak,std::max(std::abs(x),std::abs(y)));
            if(inputs&&(rolling||rec.mode!=tg::Recorder::idle||rec.pre>0))rec.frame(x,y,high,low);
        }
        elapsed=rec.length;
        for(auto& v:engine.voices)if(v.note>=0&&v.region.zone<0&&engine.wave.size()>0)head=float(v.pos/engine.wave.size());
        cursor=head;state=int(rec.mode);meter=std::max(peak,meter.load()*.91f);midi.clear();
    }
    void timerCallback()override{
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
    void remember(File f){auto a=model["history"].getArray();a->insert(0,f.getFullPathName());set("historyIndex",1);}
    void getStateInformation(MemoryBlock& bytes)override{
        const ScopedLock lock(getCallbackLock());MemoryOutputStream o(bytes,false);o.writeString(JSON::toString(model,true));
    }
    void setStateInformation(const void* data,int size)override{
        auto x=JSON::parse(String::fromUTF8((const char*)data,size));
        if(!x["synth"].isObject()||!x["history"].isArray()||!x["zones"].isArray()||x["fxOrder"].size()!=5)return;
        if(!x["edits"].isArray())x.getDynamicObject()->setProperty("edits",var(Array<var>()));
        for(int i=0;i<x["edits"].size();i++)if(x["edits"][i].size()!=4)return;
        undo.clear();redo.clear();redoOps.clear();
        const ScopedLock lock(getCallbackLock());model=x;set("undoCount",0);set("redoCount",0);folder=File(x["folder"].toString());configure();
        if(x["path"].toString().isNotEmpty()&&!load(File(x["path"].toString()),true)){set("ready",false);status="Missing WAV - import again";}
        restore();changed=redraw=true;
    }
    #include "Actions.h"
};
#include "Editor.h"
AudioProcessorEditor* Instrument::createEditor(){return new AlloyEditor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument();}

