#pragma once
#include <algorithm>
#include <array>
namespace tg {
// One stereo min/max column every 5 ms. Processor callback lock guards snapshots.
struct InputTrace {
    struct Peak {float lmin=0,lmax=0,rmin=0,rmax=0;};
    std::array<Peak,512> columns{};
    Peak partial{};
    int width=240, used=0, next=0;
    void setup(double sr){*this=InputTrace{};width=std::max(1,int(sr*.005+.5));}
    void push(float l,float r) noexcept {
        partial.lmin=std::min(l,partial.lmin);partial.lmax=std::max(l,partial.lmax);
        partial.rmin=std::min(r,partial.rmin);partial.rmax=std::max(r,partial.rmax);
        if(++used>=width){columns[next]=partial;next=(next+1)%512;used=0;partial={};}
    }
};
}
