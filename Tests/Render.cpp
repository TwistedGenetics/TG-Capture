#include "../Source/Engine.h"
#include <fstream>
#include <string>
void wav(std::string file,const std::vector<float>& data){
    std::ofstream f(file,std::ios::binary);
    auto put=[&](int v,int n){while(n--){f.put(char(v&255));v>>=8;}};
    f<<"RIFF";put(int(data.size()*2+36),4);f<<"WAVEfmt ";put(16,4);put(1,2);put(1,2);
    put(48000,4);put(96000,4);put(2,2);put(16,2);f<<"data";put(int(data.size()*2),4);
    for(auto x:data)put(int(32767*x),2);
}
int main(){
    tg::Engine e;
    for(int i=0;i<8*12000;i++){
        double t=(i%12000)/48000.,f=std::array<double,8>{130.81,164.81,196,233.08,293.66,349.23,392,523.25}[i/12000];
        double a=6.283185307*f*t;
        e.wave.left.push_back(float((.63*sin(a)+.15*sin(2*a)+.08*sin(3*a))*exp(-10*t)*std::min(1.,t*300)*std::min(1.,(.25-t)*100)));
    }
    e.wave.right=e.wave.left;e.wave.analyse();wav("01_Source.wav",e.wave.left);
    e.p.hi=.75;e.p.release=1000;
    for(int mode:{1,2}){
        e.reset();e.p.mode=mode;e.p.through=mode==1;e.on(60,1);
        std::vector<float> out;
        for(int i=0;i<5*48000;i++){
            if(i==3*48000)e.off(60);
            float l,r;e.frame(l,r);out.push_back(l);
        }
        wav(mode==1?"02_Forward_through.wav":"03_PingPong_fade.wav",out);
    }
}

