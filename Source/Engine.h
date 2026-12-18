#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>
#include <cstdint>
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
struct Settings {
    float start=0,lo=.25f,hi=.5f,end=1;
    float attack=0,decay=0,sustain=1,release=20,level=.32f;
    float cutoff=18000,res=.15f,rate=1,depth=0;
    int mode=0,root=60;
    bool through=false,one=false,norm=true,filter=false;
};
struct Voice {
    double pos=0,speed=1;
    int note=-1,channel=0,dir=1;
    uint64_t age=0;
    float amp=0,velocity=0,step=0;
    bool held=false,exitLoop=false,preview=false;
    int stage=0;
};
struct Engine {
    Sample wave;
    Settings p;
    double sr=48000;
    std::array<Voice,8> voices{};
    uint64_t count=0,reads=0;
    double logFc=std::log(18000.),lfo=0,rate=1,depth=0,wet=0,res=.15,level=.32;
    struct SVF {
        double a=0,b=0;
        float process(float x,double g,double k){
            double v=(a+g*(x-b))/(1+g*(g+k)), y=b+g*v;
            a=2*v-a;b=2*y-b;return float(y);
        }
    } filt[2];
    void reset(){voices={};filt[0]={};filt[1]={};}
    void on(int n,float velocity,int ch=1,bool preview=false){
        if(wave.size()<4)return;
        Voice* v=nullptr;
        for(auto& x:voices){
            if(x.note<0){v=&x;break;}
            if(!v||x.held<v->held||(x.held==v->held&&x.age<v->age))v=&x;
        }
        *v={};v->note=n;v->channel=ch;v->velocity=velocity;v->age=++count;v->held=true;
        v->preview=preview;v->pos=wave.size()*double(p.start);
        v->speed=wave.rate/sr*(preview?1:std::exp2((n-p.root)/12.));
        if(preview||p.attack<=0){v->amp=1;v->stage=preview?2:1;}
    }
    void off(int n,int ch=1){
        Voice* v=nullptr;
        for(auto& x:voices)if(x.held&&x.note==n&&x.channel==ch&&!x.preview&&(!v||x.age<v->age))v=&x;
        if(!v)return;
        v->held=false;
        if(p.one)return;
        if(p.mode&&p.through){v->exitLoop=true;v->dir=1;return;}
        v->stage=3;v->step=float(v->amp/std::max(1.,p.release*.001*sr));
    }
    static float cubic(const std::vector<float>& a,int i,float t){
        auto at=[&](int j){return a[size_t(std::clamp(j,0,int(a.size())-1))];};
        float x=at(i-1),y=at(i),z=at(i+1),w=at(i+2);
        return y+.5f*t*(z-x+t*(2*x-5*y+4*z-w+t*(3*(y-z)+w-x)));
    }
    void frame(float& L,float& R){
        L=R=0;
        const int N=wave.size();
        if(N<4)return;
        const double end=std::clamp(double(p.end)*N,2.,double(N));
        double a=std::clamp(double(p.lo)*N,0.,end-2),b=std::clamp(double(p.hi)*N,a+2,end);
        bool any=false;
        for(auto& v:voices){
            if(v.note<0)continue;
            if(v.pos>=end||v.pos<0){v={};continue;}
            if(v.stage==0){v.amp+=float(1/std::max(1.,p.attack*.001*sr));if(v.amp>=1){v.amp=1;v.stage=1;}}
            if(v.stage==1){v.amp=std::max(p.sustain,v.amp-float((1-p.sustain)/std::max(1.,p.decay*.001*sr)));if(v.amp<=p.sustain)v.stage=2;}
            if(v.stage==3){v.amp-=v.step;if(v.amp<=1.e-6f){v={};continue;}}
            any=true;++reads;
            int i=int(v.pos);float t=float(v.pos-i),gain=v.amp*v.velocity;
            bool repeat=p.mode&&!p.one&&!v.exitLoop&&!v.preview;
            if(!repeat)gain*=float(std::min(1.,(end-v.pos)/(v.speed*sr*.001)));
            L+=gain*cubic(wave.left,i,t);R+=gain*cubic(wave.right,i,t);
            v.pos+=v.dir*v.speed;
            if(repeat&&p.mode==1&&v.pos>=b)v.pos=a+std::fmod(v.pos-b,b-a);
            if(repeat&&p.mode==2&&(v.pos>=b-1||(v.dir<0&&v.pos<=a))){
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
        float gain=float(level)*(p.norm?wave.gain:1);
        L=std::clamp(L*gain,-1.f,1.f);R=std::clamp(R*gain,-1.f,1.f);
    }
};
struct Recorder {
    std::vector<float> l,r;
    int head=0,filled=0,first=0,length=0,quiet=0,pre=0,hold=0;
    enum Mode{idle,armed,manual,automatic,ready};
    Mode mode=idle;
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
            if(length==int(l.size())||(mode==automatic&&quiet>=hold))mode=ready;
        }
    }
};
}
