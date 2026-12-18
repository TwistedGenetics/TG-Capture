#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
using namespace juce;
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
    bool monitor=false;
    Instrument():AudioProcessor(BusesProperties().withInput("Capture",AudioChannelSet::stereo(),true)
                                  .withOutput("Main",AudioChannelSet::stereo(),true)){
        formats.registerBasicFormats();startTimerHz(10);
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
        engine.sr=sr;engine.reset();rec.setup(sr);state=0;command=0;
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
        if(!keep){engine.p.start=0;engine.p.lo=.25;engine.p.hi=.5;engine.p.end=1;}
        status=path.getFileName()+"    /    "+String(n/rd->sampleRate,3)+" s";++revision;return true;
    }
    void processBlock(AudioBuffer<float>& b,MidiBuffer& midi)override{
        ScopedNoDenormals quiet;
        auto out=getBusBuffer(b,false,0);
        const int inputs=getTotalNumInputChannels();
        auto* L=out.getWritePointer(0);auto* R=out.getWritePointer(1);
        const int cmd=command.exchange(0);
        if(cmd==4){engine.reset();audition=false;}
        if(cmd==6&&inputs>0&&rec.mode==tg::Recorder::idle&&rec.filled>=4){
            rec.length=std::min(rec.filled,int(engine.sr*5));
            rec.first=(rec.head+int(rec.l.size())-rec.length)%int(rec.l.size());
            rec.mode=tg::Recorder::ready;
        }
        const bool down=audition.load();
        if(down!=lastAudition){
            if(down)engine.on(engine.p.root,1,17);else engine.off(engine.p.root,17);
            lastAudition=down;
        }
        if(cmd==5){engine.reset();engine.on(engine.p.root,1,0,true);}
        if(rec.mode!=tg::Recorder::ready){
            if(cmd==3)rec.stop();
            if(inputs>0&&(rec.mode==tg::Recorder::idle||rec.mode==tg::Recorder::armed)){
                if(cmd==1)rec.mode=tg::Recorder::armed;
                if(cmd==2)rec.begin(false);
            }
        }
        auto it=midi.begin();float peak=0,head=-1;
        const auto high=Decibels::decibelsToGain(threshold),low=Decibels::decibelsToGain(std::min(threshold-1,floorDb));
        for(int i=0;i<b.getNumSamples();++i){
            while(it!=midi.end()&&(*it).samplePosition<=i){
                auto ev=*it++;if(ev.numBytes<3)continue;
                auto d=ev.data;int type=d[0]&240,ch=1+(d[0]&15);
                if(type==144&&d[2])engine.on(d[1],d[2]/127.f,ch);
                else if(type==128||type==144)engine.off(d[1],ch);
                else if(type==176&&(d[1]==123||d[1]==120))engine.reset();
            }
            float x=inputs?L[i]:0,y=inputs>1?R[i]:x;
            peak=std::max(peak,std::max(std::abs(x),std::abs(y)));
            rec.frame(x,y,high,low);
            engine.frame(L[i],R[i]);
            if(monitor){L[i]+=x*.25f;R[i]+=y*.25f;}
        }
        for(auto& v:engine.voices)if(v.note>=0)head=float(v.pos/engine.wave.size());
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
        auto dir=File::getSpecialLocation(File::userMusicDirectory).getChildFile("TG Capture JUCE");
        auto dest=dir.getChildFile("TG_"+Uuid().toString()+".wav");
        bool ok=false;
        if(dir.createDirectory().wasOk()){
            std::unique_ptr<OutputStream> stream=dest.createOutputStream();
            if(stream){
                WavAudioFormat wav;
                auto writer=wav.createWriterFor(stream,AudioFormatWriterOptions{}.withSampleRate(sr).withNumChannels(2).withBitsPerSample(24));
                if(writer)ok=writer->writeFromAudioSampleBuffer(data,0,n);
            }
        }
        if(ok)load(dest);else{const ScopedLock lock(getCallbackLock());status="Save failed. Check Music folder permissions.";}
    }
    void getStateInformation(MemoryBlock& bytes)override{
        const ScopedLock lock(getCallbackLock());auto& p=engine.p;
        XmlElement x("TGCapture");
        x.setAttribute("file",source.getFullPathName());
#define SAVE(k) x.setAttribute(#k,double(p.k))
        SAVE(start);SAVE(lo);SAVE(hi);SAVE(end);SAVE(mode);SAVE(one);SAVE(through);SAVE(norm);SAVE(root);
        SAVE(attack);SAVE(decay);SAVE(sustain);SAVE(release);SAVE(level);SAVE(filter);SAVE(cutoff);SAVE(res);SAVE(rate);SAVE(depth);
#undef SAVE
        x.setAttribute("threshold",double(threshold));x.setAttribute("floor",double(floorDb));copyXmlToBinary(x,bytes);
    }
    void setStateInformation(const void* bytes,int size)override{
        auto x=getXmlFromBinary(bytes,size);if(!x||!x->hasTagName("TGCapture"))return;
        auto path=x->getStringAttribute("file");
        if(path.isNotEmpty()&&File::isAbsolutePath(path))load(File(path),true);
        const ScopedLock lock(getCallbackLock());auto& p=engine.p;
#define GET(k,a,b) p.k=static_cast<decltype(p.k)>(jlimit(double(a),double(b),x->getDoubleAttribute(#k,p.k)))
        GET(start,0,.997);GET(lo,p.start,.998);GET(hi,p.lo+.001,1);GET(end,p.hi,1);
        GET(mode,0,2);GET(root,0,127);GET(through,0,1);GET(one,0,1);GET(norm,0,1);GET(filter,0,1);
        GET(attack,0,4000);GET(decay,0,4000);GET(sustain,0,1);GET(release,0,4000);GET(level,0,1);
        GET(cutoff,20,20000);GET(res,0,1);GET(rate,.05,25);GET(depth,0,1);
#undef GET
        threshold=float(x->getDoubleAttribute("threshold",-24));floorDb=float(x->getDoubleAttribute("floor",-48));++revision;
    }
};
struct Editor : AudioProcessorEditor,FileDragAndDropTarget,private Timer {
    Instrument& dev;
    Colour ivory{0xffeae6d5},gold{0xfff1c97b},mint{0xff93dfc7},panel{0xff282a26};
    std::array<TextButton,14> keys;
    TextButton hold{"Hold C3"},grab{"Last 5 s"},listen{"Monitor"};
    std::array<Slider,11> faders;
    const char* names[11]={"Attack ms","Decay ms","Sustain","Release ms","Cutoff Hz","Resonance","LFO Hz","Depth","Output","Start dB","Stop dB"};
    std::unique_ptr<FileChooser> browser;
    Rectangle<int> wave;
    int drag=-1,seen=-1;
    std::array<float,1024> peaks{};
    tg::Settings& p;
    float* values[11];
    explicit Editor(Instrument& d):AudioProcessorEditor(d),dev(d),p(d.engine.p),
      values{&p.attack,&p.decay,&p.sustain,&p.release,&p.cutoff,&p.res,&p.rate,&p.depth,&p.level,&dev.threshold,&dev.floorDb}{
        for(auto* btn:{&hold,&grab,&listen}){addAndMakeVisible(btn);btn->setWantsKeyboardFocus(false);}
        hold.onStateChange=[this]{dev.audition=hold.isDown();};
        grab.onClick=[this]{dev.command=6;};
        listen.setClickingTogglesState(true);listen.setToggleState(dev.monitor,dontSendNotification);
        listen.onClick=[this]{const ScopedLock lock(dev.getCallbackLock());dev.monitor=listen.getToggleState();};
        const char* titles[]={"Open WAV","Arm","Record","Stop rec","Play once","Panic","Gate","One-shot","Loop off","Forward loop","Ping-pong","Release in loop","Normalise","LP filter"};
        for(int i=0;i<14;i++){
            auto& b=keys[i];addAndMakeVisible(b);b.setButtonText(titles[i]);b.setWantsKeyboardFocus(false);
            b.setColour(TextButton::buttonColourId,Colour(0xff41433c));
            b.setColour(TextButton::buttonOnColourId,Colour(0xff806338));
            b.setColour(TextButton::textColourOffId,ivory);
            b.onClick=[this,i]{
                if(i==0){
                    browser=std::make_unique<FileChooser>("Choose a WAV",File{},"*.wav");
                    browser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,
                       [safe=Component::SafePointer<Editor>(this)](const FileChooser& b){
                          if(safe&&b.getResult().existsAsFile())safe->dev.load(b.getResult());});
                    return;
                }
                const ScopedLock lock(dev.getCallbackLock());
                if(i>=1&&i<=3)dev.command=i;
                if(i==4)dev.command=5;
                if(i==5)dev.command=4;
                if(i>=6&&i<=10){dev.engine.reset();if(i<8)p.one=i==7;else{p.mode=i-8;p.one=false;}}
                if(i==11)p.through=!p.through;
                if(i==12)p.norm=!p.norm;
                if(i==13)p.filter=!p.filter;
                sync();
            };
        }
        const double low[]={0,0,0,0,20,0,.05,0,0,-80,-90};
        const double high[]={4000,4000,1,4000,20000,1,25,1,1,0,-1};
        for(int i=0;i<11;i++){
            auto& f=faders[i];addAndMakeVisible(f);
            f.setSliderStyle(Slider::LinearVertical);f.setTextBoxStyle(Slider::TextBoxBelow,true,70,22);
            f.setRange(low[i],high[i],high[i]>=4000||i>=9?1:.01);
            if(high[i]==4000||i==4||i==6)f.setSkewFactor(.35);
            f.setColour(Slider::thumbColourId,ivory);f.setColour(Slider::trackColourId,i>=9?mint:gold);
            f.setColour(Slider::textBoxTextColourId,gold);
            f.onValueChange=[this,i]{const ScopedLock lock(dev.getCallbackLock());
                *values[i]=float(faders[i].getValue());
                if(i>=9&&dev.floorDb>=dev.threshold){dev.floorDb=dev.threshold-1;faders[10].setValue(dev.floorDb,dontSendNotification);}
            };
        }
        setResizable(true,true);setResizeLimits(880,540,1700,1100);
        setSize(1060,650);sync();startTimerHz(24);
    }
    ~Editor()override{dev.audition=false;}
    void sync(){
        const ScopedLock lock(dev.getCallbackLock());
        for(int i=0;i<11;i++)faders[i].setValue(*values[i],dontSendNotification);
        for(int i=6;i<14;i++)keys[i].setToggleState(i==6?!p.one:i==7?p.one:i<=10?i-8==p.mode&&!p.one:i==11?p.through:i==12?p.norm:p.filter,dontSendNotification);
        keys[11].setButtonText(p.through?"Play through":"Release in loop");
    }
    void timerCallback()override{
        if(seen!=dev.revision){
            sync();seen=dev.revision;
            auto& a=dev.engine.wave;peaks.fill(0);
            for(int j=0;j<1024;j++){
                const ScopedLock lock(dev.getCallbackLock());
                int n=a.size();
                for(int i=int(int64_t(j)*n/1024);i<int(int64_t(j+1)*n/1024);i++)
                    peaks[j]=std::max({peaks[j],std::abs(a.left[i]),std::abs(a.right[i])});
            }
        }
        repaint();
    }
    void resized()override{
        int w=getWidth(),h=getHeight(),y=h*53/100;
        wave={18,100,w-36,y-110};
        hold.setBounds(w-289,h-33,89,29);grab.setBounds(w-195,h-33,84,29);listen.setBounds(w-106,h-33,89,29);
        for(int i=0;i<6;i++)keys[i].setBounds(w-566+i*92,13,88,32);
        int unit=(w-32)/9;
        for(int i=6;i<14;i++){
            int k=i-6;keys[i].setBounds(16+(k+(i>11?1:0))*unit,y,unit*(i==11?2:1)-4,34);
        }
        for(int i=0;i<11;i++)faders[i].setBounds(16+i*(w-32)/11,y+89,(w-32)/11-4,h-y-133);
    }
    std::array<float,4> marks()const{return {p.start,p.lo,p.hi,p.end};}
    void paint(Graphics& g)override{
        String message;std::array<float,4> m;bool loop;float gain;
        {const ScopedLock lock(dev.getCallbackLock());message=dev.status;m=marks();loop=p.mode!=0&&!p.one;gain=p.norm?dev.engine.wave.gain:1;}
        int w=getWidth(),h=getHeight(),y=h*53/100;
        g.fillAll(panel);g.setGradientFill(ColourGradient(ivory,0,0,Colour(0xff989b92),0,59,false));g.fillRect(0,0,w,59);
        g.setColour(panel);g.setFont(FontOptions(22,Font::bold));g.drawText("TG  CAPTURE",18,8,200,27,Justification::centredLeft);
        g.setFont(12);g.drawText("TWISTED GENETICS    /    ALLOY   J01",19,33,290,18,Justification::centredLeft);
        g.setColour(gold);g.setFont(15);g.drawFittedText(message,18,65,w-350,27,Justification::centredLeft,1);
        const char* states[]={"INPUT","ARMED","REC","AUTO REC","SAVING"};
        g.setColour(dev.state>0?gold:mint);
        g.drawText(dev.getTotalNumInputChannels()?states[dev.state.load()]:"NO INPUT",w-325,65,95,27,Justification::centred);
        auto db=Decibels::gainToDecibels(dev.meter.load(),-90.f);
        for(int i=0;i<45;i++){g.setColour(float(i*2)-90<db?(i>40?gold:mint):Colour(0xff484a45));g.fillRect(w-213+i*4,72,3,14);}
        g.setColour(Colour(0xff171914));g.fillRect(wave);
        auto x=[&](float t){return wave.getX()+int(t*(wave.getWidth()-1));};
        g.setColour(gold.withAlpha(.1f));g.fillRect(x(m[0]),wave.getY(),x(m[3])-x(m[0]),wave.getHeight());
        if(loop){g.setColour(mint.withAlpha(.12f));g.fillRect(x(m[1]),wave.getY(),x(m[2])-x(m[1]),wave.getHeight());}
        g.setColour(gold);
        for(int i=0;i<wave.getWidth();i++){
            int r=int(peaks[i*1024/wave.getWidth()]*gain*(wave.getHeight()-54)*.49);
            g.fillRect(wave.getX()+i,wave.getCentreY()+9-r,1,1+2*r);
        }
        String labels[]={"S","L START","L END","E"};
        for(int i=0;i<4;i++){
            bool inner=i==1||i==2;int top=wave.getY()+(inner?22:0);
            g.setColour(inner?(loop?mint:Colour(0xff909486)):gold);
            g.drawVerticalLine(x(m[i]),float(top),float(wave.getBottom()));
            g.drawText(labels[i],x(m[i])+(i>1?-68:4),top,65,20,i>1?Justification::centredRight:Justification::centredLeft);
        }
        if(dev.cursor>=0){g.setColour(Colours::white);g.drawVerticalLine(x(dev.cursor),wave.getY(),wave.getBottom());}
        g.setColour(ivory);g.setFont(13);
        for(int i=0;i<11;i++)g.drawText(names[i],faders[i].getX(),y+62,faders[i].getWidth(),22,Justification::centred);
        g.setColour(mint);g.drawText("Drag markers   /   Hold a note to loop   /   Root C3 (60)",16,h-33,w-320,23,Justification::centredLeft);
    }
    void mouseDown(const MouseEvent& e)override{
        drag=-1;if(!wave.contains(e.getPosition()))return;
        const ScopedLock lock(dev.getCallbackLock());auto m=marks();float dist=12;
        for(int i=0;i<4;i++){float d=std::abs(e.x-wave.getX()-m[i]*(wave.getWidth()-1));if(d<dist){drag=i;dist=d;}}
    }
    void mouseDrag(const MouseEvent& e)override{
        if(drag<0||e.getDistanceFromDragStart()<4)return;
        const ScopedLock lock(dev.getCallbackLock());float z=float(e.x-wave.getX())/(wave.getWidth()-1);
        if(drag==0){p.start=jlimit(0.f,p.hi-.001f,z);p.lo=std::max(p.lo,p.start);}
        if(drag==1)p.lo=jlimit(p.start,p.hi-.001f,z);
        if(drag==2)p.hi=jlimit(p.lo+.001f,p.end,z);
        if(drag==3){p.end=jlimit(p.lo+.001f,1.f,z);p.hi=std::min(p.hi,p.end);}
        repaint();
    }
    void mouseUp(const MouseEvent&)override{drag=-1;}
    bool isInterestedInFileDrag(const StringArray& paths)override{return paths.size()>0&&paths[0].endsWithIgnoreCase(".wav");}
    void filesDropped(const StringArray& paths,int,int)override{if(isInterestedInFileDrag(paths))dev.load(File(paths[0]));}
};
AudioProcessorEditor* Instrument::createEditor(){return new Editor(*this);}
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new Instrument;}
