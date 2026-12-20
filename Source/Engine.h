#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <cstdint>
#include "DSP.h"
namespace tg {
struct Sample {
    double rate=48000;
    std::vector<float> left,right;
    float gain=1;
    int size()const{return int(left.size());}
    void analyse(){
        float peak=0;
        for(auto* channel:{&left,&right})for(float x:*channel)peak=std::max(peak,std::abs(x));
        gain=peak>1.e-7f?0.966051f/peak:1;
    }
};
// An independent, finite amplitude envelope. Zero decay bypasses shaping.
struct HitTail {
 double length=100, decayMs=0;
 int curve=0;
 bool protect=true;
 bool active()const{return length<100||decayMs>0;}
 double gain(double ms,double span)const{
  if(!active())return 1;
  const double end=span*length*.01;
  if(ms>=end)return 0;
  const double hold=protect?std::min(5.,end*.25):0.;
  double g=length<100?std::min(1.,(end-ms)/std::min(2.,end*.25)):1.;
  if(decayMs<=0||ms<=hold)return g;
  const double x=(ms-hold)/decayMs;
  if(x>=1)return 0;
  if(curve==1)return g*std::expm1(4*(1-x))/53.598150033144236;
  if(curve==2)return g*std::log1p(15*(1-x))/2.772588722239781;
  return g*(1-x);
 }
};
struct Region {double a=0,b=1,tune=0,pan=0,gain=1;int low=0,high=127,root=60,vmin=1,vmax=127,zone=-1,choke=0;bool reverse=false;float attack=0,release=20;int loop=-1,normal=-1;double lo=0,hi=1,xf=0,fadeIn=0,fadeOut=0;float decay=-1,sustain=-1;HitTail tail;};
struct Lfo {int shape=0,dest=0;double hz=1,amt=0,phase=0,offset=0,r=1,d=0;bool retrig=true;};
struct Env {
 int curve=0;double a=0,h=0,d=0,s=1,r=20,t=0,v=0,step=0,amt=0;int dest=0;bool retrig=true,held=false;
 void on(bool first){if(first||retrig)t=v=0;held=true;}
 void off(double sr){held=false;step=v/std::max(1.,sr*r*.001);}
 void tick(double sr){if(!held){v=std::max(0.,v-step);return;}t+=1000/sr;v=t<a?t/a:t<a+h?1:t<a+h+d?1+(s-1)*(t-a-h)/d:s;}
};
struct Rack {
 alloy::hqf1 f[2];alloy::fx_comp comp;alloy::fx_mod mod;alloy::fx_delay delay;alloy::fx_dist dist;alloy::fx_verb verb;
 bool parallel=false;double balance=.5;int tail=0;
 std::array<int,5> order{0,1,2,3,4};
 void tick(float& l,float& r,double sr,double m,double n,double res=0,double drive=0){
  double originalRes=f[0].resonance,originalDrive=f[0].drive;
  if(l||r)tail=int(sr*((delay.enabled||verb.enabled)?12:.1));
  if(tail<=0)return;
  --tail;float a=l,b=r;
  if(f[0].enabled){f[0].resonance=std::clamp(originalRes+res*100,0.,100.);f[0].drive=std::clamp(originalDrive+drive*24,0.,36.);f[0].tick(l,r,sr,m);f[0].resonance=originalRes;f[0].drive=originalDrive;}
  if(f[1].enabled){if(parallel){f[1].tick(a,b,sr,n);l+=(a-l)*balance;r+=(b-r)*balance;}else f[1].tick(l,r,sr,n);}
  for(int i:order)switch(i){
   case 0:if(comp.enabled)comp.tick(l,r,sr);break;
   case 1:if(dist.enabled)dist.tick(l,r,sr);break;
   case 2:if(mod.enabled)mod.tick(l,r,sr);break;
   case 3:if(delay.enabled)delay.tick(l,r,sr);break;
   case 4:if(verb.enabled)verb.tick(l,r,sr);break;
  }
  if(!std::isfinite(l))l=0;if(!std::isfinite(r))r=0;
 }
};
struct Settings {
    int curve=0;double tune=0,pan=0,vel=1,hold=0,fadeIn=0,fadeOut=0,xf=0,key=0,velocity=0,wheel=0,pressure=0;
    int limit=8,quality=1,unison=1;double detune=0;
    bool reverse=false,retrigger=true,dry=false;
    float start=0,lo=.25f,hi=.5f,end=1;
    float attack=0,decay=0,sustain=1,release=20,level=.32f;
    float cutoff=18000,res=.15f,rate=1,depth=0;
    int mode=0,root=60;
    bool through=false,one=false,norm=true,filter=false;
};
struct Voice {
    Region region;double tailTime=0;double elapsed=0;float initAmp=0;double pos=0,speed=1;
    int note=-1,channel=0,dir=1;
    uint64_t age=0,group=0;
    float amp=0,velocity=0,step=0;
    bool held=false,exitLoop=false,preview=false,loopPreview=false;
    int stage=0;
};
struct Engine {
    Sample wave;std::array<Sample,384> zones;std::array<Region,384> regions;int nr=0;bool mappingActive=false;
    Rack fx;Lfo lfos[4];Env env[3];double bend=0,wheel=0,pressure=0,lastKey=0,lastV=0,m[8]{};
    bool keys()const{for(auto& v:voices)if(v.held&&!v.preview)return true;return false;}
    Settings p;
    double sr=48000;
    static constexpr int maxVoices=32;
    std::array<Voice,maxVoices> voices{};
    uint64_t count=0,reads=0;
    double logFc=std::log(18000.),lfo=0,rate=1,depth=0,wet=0,res=.15,level=.32;
    struct SVF {
        double a=0,b=0;
        float process(float x,double g,double k){
            double v=(a+g*(x-b))/(1+g*(g+k)), y=b+g*v;
            a=2*v-a;b=2*y-b;return float(y);
        }
    } filt[2];
    void clearSamples(){
        reset();wave={};for(auto& sample:zones)sample={};
        nr=0;mappingActive=false;regions={};
    }
    void reset(){voices={};fx.tail=0;for(auto& e:env)e.v=e.step=0,e.held=false;filt[0]={};filt[1]={};}
    void on(int n,float velocity,int ch=1,bool preview=false,bool loopPreview=false,const Region* solo=nullptr){
        Region reg;reg.a=p.start;reg.b=p.end;reg.root=p.root;reg.attack=p.attack;reg.release=p.release;reg.reverse=p.reverse;
        // Resolve all layers first. No allocation, sorting or sample copies on the audio thread.
        std::array<Region,3> matches{};int layers=0;
        if(solo)matches[layers++]=*solo;else if((mappingActive||nr)&&!preview){
            for(int i=0;i<nr&&layers<3;++i){
                const auto& q=regions[i];
                if(n<q.low||n>q.high||velocity*127+.01<q.vmin||velocity*127-.01>q.vmax)continue;
                if(q.zone>=int(zones.size())||(q.zone<0?wave:zones[q.zone]).size()<4)continue;
                matches[layers++]=q;
                if(q.zone<0)break;
            }
        }else if(wave.size()>=4)matches[layers++]=reg;
        if(!layers)return;
        const int voiceLimit=std::clamp(p.limit,1,maxVoices);
        layers=std::min(layers,voiceLimit);
        const int countUnison=preview?1:std::clamp(p.unison,1,voiceLimit/layers);
        const uint64_t noteGroup=count+1;
        bool first=!keys();Voice prev;for(auto& u:voices)if(u.held&&u.age>=prev.age)prev=u;
        if(!preview){for(auto& l:lfos)if(l.retrig)l.phase=0;for(auto& e:env)e.on(first);lastKey=n-p.root;lastV=velocity;}
        for(int layer=0;layer<layers;++layer){
        reg=matches[layer];auto& sample=reg.zone<0?wave:zones[reg.zone];
        if(reg.choke)for(auto& u:voices)if(u.region.choke==reg.choke)u={};
        for(int j=0;j<countUnison;j++){
        Voice* v=nullptr;
        for(auto& x:voices){
            if(&x>=voices.data()+voiceLimit)break;if(x.note<0){v=&x;break;}
            if(!v||x.held<v->held||(x.held==v->held&&x.age<v->age))v=&x;
        }
        *v={};v->note=n;v->channel=ch;v->velocity=velocity;v->age=++count;v->group=noteGroup;v->held=true;
        v->region=reg;v->velocity=(1-p.vel+p.vel*velocity)*reg.gain/(preview?1:std::sqrt(countUnison));
        v->preview=preview;v->loopPreview=loopPreview;v->dir=reg.reverse?-1:1;v->pos=reg.reverse?sample.size()*reg.b-1:sample.size()*reg.a;
        if(loopPreview){v->pos=std::clamp((reg.a+(reg.b-reg.a)*p.lo)*sample.size(),0.,double(sample.size()-2));v->dir=1;}
        v->speed=sample.rate/sr*(preview?1:std::exp2((n-reg.root+reg.tune+(j-(countUnison-1)*.5)*p.detune*.01)/12.));
        if(!preview&&!first&&!p.retrigger){v->amp=prev.amp;v->stage=prev.stage;v->elapsed=prev.elapsed;}else if(preview||reg.attack<=0){v->amp=1;v->stage=preview?2:1;}
    }
    }
    }
    void off(int n,int ch=1){release(n,ch);if(!keys())for(auto& e:env)e.off(sr);}
    void release(int n,int ch){
        uint64_t group=0;
        for(auto& x:voices)if(x.held&&x.note==n&&x.channel==ch&&!x.preview&&(!group||x.group<group))group=x.group;
        if(!group)return;
        for(auto& v:voices)if(v.held&&v.group==group){
            v.held=false;
            if(p.one)continue;
            if((v.region.loop<0?p.mode:v.region.loop)&&p.through){v.exitLoop=true;v.dir=1;continue;}
            v.stage=3;v.step=float(v.amp/std::max(1.,v.region.release*.001*sr));
        }
    }
    static float cubic(const std::vector<float>& a,int i,float t){
        auto at=[&](int j){return a[size_t(std::clamp(j,0,int(a.size())-1))];};
        float x=at(i-1),y=at(i),z=at(i+1),w=at(i+2);
        return y+.5f*t*(z-x+t*(2*x-5*y+4*z-w+t*(3*(y-z)+w-x)));
    }
    void frame(float& L,float& R){
        L=R=0;
        double dest[8]={};double smooth=1-std::exp(-1/(sr*.012));
        for(auto& l:lfos){l.r+=smooth*(l.hz-l.r);l.d+=smooth*(l.amt-l.d);l.phase+=l.r/sr;l.phase-=std::floor(l.phase);if(l.d==0)continue;
         double x=l.phase+l.offset;x-=std::floor(x);dest[l.dest]+=l.d*(l.shape==1?1-4*std::abs(.5-x):l.shape==2?2*x-1:l.shape==3?(x<.5?1:-1):std::sin(6.2831853*x));}
        for(auto& e:env){e.tick(sr);dest[e.dest]+=(e.curve==1?e.v*e.v:e.curve==2?std::sqrt(e.v):e.v)*e.amt;}
        for(int j=1;j<8;j++)m[j]+=smooth*(dest[j]-m[j]);
        double pitch=std::exp2((p.tune+bend+(p.dry?0:m[1]*12))/12.);
        bool any=false;
        for(auto& v:voices){
            if(v.note<0)continue;
            auto& q=v.region;if(q.zone>=int(zones.size())){v={};continue;}auto& sample=q.zone<0?wave:zones[q.zone];const int N=sample.size();
        if(N<4){v={};continue;}
        const bool local=q.loop>=0;const int mode=local?q.loop:p.mode;
        const float sustain=q.sustain<0?p.sustain:q.sustain,decay=q.decay<0?p.decay:q.decay;
        const double fadeIn=local?q.fadeIn:p.fadeIn,fadeOut=local?q.fadeOut:p.fadeOut;
        const double end=std::clamp(q.b*N,2.,double(N));
        double a=std::clamp((q.a+(q.b-q.a)*(local?q.lo:p.lo))*N,0.,end-2),b=std::clamp((q.a+(q.b-q.a)*(local?q.hi:p.hi))*N,a+2,end);
            if(v.pos>=end||v.pos<0||(q.reverse&&v.pos<q.a*N)){v={};continue;}
            v.elapsed+=1000/sr;
            if(v.stage==0){v.amp+=float(1/std::max(1.,q.attack*.001*sr));if(v.amp>=1){v.amp=1;v.stage=1;}}
            if(v.stage==1&&v.elapsed>=q.attack+p.hold){v.amp=std::max(sustain,v.amp-float((1-sustain)/std::max(1.,decay*.001*sr)));if(v.amp<=sustain)v.stage=2;}
            if(v.stage==3){v.amp-=v.step;if(v.amp<=1.e-6f){v={};continue;}}
            double tailGain=1;
            if(q.tail.active()){
                tailGain=q.tail.gain(v.tailTime,(q.b-q.a)*N*1000/(v.speed*sr));
                if(tailGain<=0){v={};continue;}
                v.tailTime+=1000/sr;
            }
            any=true;++reads;
            int i=int(v.pos);float t=float(v.pos-i),gain=(p.curve==1?v.amp*v.amp:p.curve==2?std::sqrt(v.amp):v.amp)*v.velocity;
            gain*=float(tailGain);
            bool repeat=mode&&!v.exitLoop&&(v.loopPreview||(!p.one&&!v.preview));
            if(!repeat)gain*=float(std::min(1.,(q.reverse?v.pos-q.a*N:end-v.pos)/(v.speed*sr*.001)));
            auto read=[&](const std::vector<float>& data,double pos){
                int j=std::clamp(int(pos),0,N-1);float frac=pos-j;
                if(!p.quality)return float(data[j]+frac*(data[std::min(N-1,j+1)]-data[j]));
                if(p.quality==2){double sum=0,w=0,fc=1/std::max(1.,v.speed*pitch);for(int k=-7;k<=8;k++){double x=k-frac,y=3.14159265*x*fc,c=(std::abs(y)<1e-8?1:std::sin(y)/y)*(.5+.5*std::cos(.39269908*x));sum+=c*data[std::clamp(j+k,0,N-1)];w+=c;}return float(sum/w);}
                return cubic(data,j,frac);};
            double cross=repeat&&mode==1?std::min((b-a)*.45,(local?q.xf:p.xf)*.001*sample.rate):0;
            auto readX=[&](const std::vector<float>& data){float x=read(data,v.pos);if(cross>0&&v.pos>b-cross)x+=(read(data,a+v.pos-b+cross)-x)*(v.pos-b+cross)/cross;return x;};
            if(fadeIn>0)gain*=std::min(1.,v.elapsed/fadeIn);
            if(fadeOut>0)gain*=std::min(1.,(end-v.pos)*1000/sample.rate/fadeOut);
            if(q.normal<0?p.norm:q.normal)gain*=sample.gain;
            L+=gain*readX(sample.left)*std::min(1.,1-q.pan);R+=gain*readX(sample.right)*std::min(1.,1+q.pan);
            v.pos+=v.dir*v.speed*pitch;
            if(repeat&&mode==1&&v.pos>=b)v.pos=a+cross+std::fmod(v.pos-b,b-a-cross);
            if(repeat&&mode==2&&(v.pos>=b-1||(v.dir<0&&v.pos<=a))){
                double span=b-1-a, phase=std::fmod((v.dir>0?v.pos-a:2*span-(v.pos-a)),2*span);
                v.dir=phase<span?1:-1;v.pos=a+span-std::abs(phase-span);
            }
        }
        if(!any){filt[0]={};filt[1]={};return;}
        double s=1-std::exp(-1/(sr*.018));
        level+=s*(p.level-level);wet+=s*(double(p.filter)-wet);
        if(wet>.00001){
            rate+=s*(p.rate-rate);depth+=s*(p.depth-depth);res+=s*(p.res-res);
            lfo+=rate/sr;lfo-=std::floor(lfo);
            logFc+=s*(std::log(double(p.cutoff))-logFc);
            double fc=std::clamp(std::exp(logFc+depth*2.08*std::sin(lfo*6.283185307)),20.,sr*.43);
            double g=std::tan(3.141592654*fc/sr),k=1.414-1.31*res;
            L+=float(wet)*(filt[0].process(L,g,k)-L);R+=float(wet)*(filt[1].process(R,g,k)-R);
        }
        float gain=float(level)*std::clamp(1.+(p.dry?0:m[3]),0.,2.);double pan=std::clamp(p.pan+(p.dry?0:m[4]),-1.,1.);L*=std::min(1.,1-pan);R*=std::min(1.,1+pan);
        L=std::clamp(L*gain,-1.f,1.f);R=std::clamp(R*gain,-1.f,1.f);
    }
};
struct Recorder {
    std::vector<float> l,r;
    int maximum=0;int head=0,filled=0,first=0,length=0,quiet=0,pre=0,hold=0;
    enum Mode{idle,armed,manual,automatic,ready};
    Mode mode=idle;
    static constexpr bool permitsInputMonitoring(bool capturePage,bool resample){return capturePage&&!resample;}
    static constexpr bool autoInputMonitoring(bool permitted,bool wasPermitted,bool current){return permitted&&(!wasPermitted||current);}
    static constexpr bool externalCaptureActive(bool resample,Mode mode){return !resample&&mode!=idle;}
    static constexpr bool blocksIncomingMidi(bool capturePage,bool resample,Mode mode){return !resample&&(capturePage||mode!=idle);}
    void setup(double sr){
        l.assign(size_t(60*sr),0);r=l;pre=int(sr*.15);hold=int(sr*.5);
        head=filled=length=quiet=0;mode=idle;
    }
    void begin(bool automaticCapture){
        length=std::min(pre,filled);first=(head+int(l.size())-length)%int(l.size());
        quiet=0;mode=automaticCapture?automatic:manual;
    }
    void stop(){mode=(mode==manual||mode==automatic)&&length>=4?ready:idle;}
    void frame(float x,float y,float start,float stopLevel){
        if(mode==ready||l.empty())return;
        float peak=std::max(std::abs(x),std::abs(y));
        if(mode==armed&&peak>=start)begin(true);
        l[head]=x;r[head]=y;head=(head+1)%int(l.size());filled=std::min(filled+1,int(l.size()));
        if(mode==manual||mode==automatic){
            ++length;quiet=peak<stopLevel?quiet+1:0;
            if(length>=int(l.size())||(maximum>0&&length>=maximum)||(mode==automatic&&quiet>=hold))mode=ready;
        }
    }
};
}


