#pragma once
// J06 sample payload codec. No JUCE or filesystem dependencies.
// All numbers use explicit little-endian representation. Slot 0 is the
// original main sample; slots 1–384 are mapped sample zones.
#include "Engine.h"
#include <cstring>
#include <limits>
namespace tg::archive {
constexpr size_t maxBytes = std::numeric_limits<size_t>::max();
constexpr uint32_t maxFrames = 30000000;
constexpr uint32_t magic = 0x36304754; // TG06
static_assert(sizeof(float)==4 && sizeof(double)==8 &&
              std::numeric_limits<float>::is_iec559 && std::numeric_limits<double>::is_iec559);
struct Entry { uint32_t slot; Sample sample; };
inline void put(std::vector<uint8_t>& out,uint64_t x,unsigned n) {
    for(unsigned i=0;i<n;++i) out.push_back(uint8_t(x>>(8*i)));
}
inline uint32_t hash(const uint8_t* p,size_t n) {
    uint32_t h=2166136261u;
    for(size_t i=0;i<n;++i) h=(h^p[i])*16777619u;
    return h;
}
inline bool valid(const Sample& s) {
    return s.left.size()>=4 && s.left.size()<=maxFrames &&
        s.left.size()==s.right.size() && std::isfinite(s.rate) &&
        s.rate>=1000 && s.rate<=768000;
}
inline bool encode(const std::vector<Entry>& entries,std::vector<uint8_t>& output,size_t budget=maxBytes) {
    budget=std::min(budget,maxBytes);
    if(entries.size()>385 || budget<16) return false;
    size_t total=16; std::array<bool,385> seen{};
    std::vector<int> refs;
    for(auto& e:entries) {
        if(e.slot>384 || seen[e.slot] || !valid(e.sample)) return false;
        seen[e.slot]=true;
        int ref=-1;
        for(auto& prior:entries){
            if(&prior==&e)break;
            if(prior.sample.rate==e.sample.rate && prior.sample.left==e.sample.left && prior.sample.right==e.sample.right){ref=int(prior.slot);break;}
        }
        refs.push_back(ref);
        size_t bytes=16+(ref<0?8*e.sample.left.size():0);
        if(bytes>budget-total) return false;
        total+=bytes;
    }
    std::vector<uint8_t> out;out.reserve(total);
    put(out,magic,4);put(out,2,4);put(out,entries.size(),4);size_t index=0;
    for(auto& e:entries) {
        put(out,e.slot,4);int ref=refs[index++];if(ref>=0){put(out,0,4);put(out,ref,8);continue;}put(out,e.sample.left.size(),4);
        uint64_t rate;std::memcpy(&rate,&e.sample.rate,8);put(out,rate,8);
        for(auto* ch:{&e.sample.left,&e.sample.right}) for(float x:*ch) {
            if(!std::isfinite(x))return false;
            uint32_t bits;std::memcpy(&bits,&x,4);put(out,bits,4);
        }
    }
    put(out,hash(out.data(),out.size()),4);
    output.swap(out);return true;
}
inline bool decode(const uint8_t* data,size_t size,std::vector<Entry>& output,size_t budget=maxBytes) {
    if(!data||size<16||size>std::min(budget,maxBytes))return false;
    size_t pos=0;
    auto get=[&](unsigned n){uint64_t x=0;for(unsigned i=0;i<n;++i)x|=uint64_t(data[pos++])<<(8*i);return x;};
    pos=size-4;auto expected=get(4);
    if(hash(data,size-4)!=expected)return false;
    pos=0;
    if(get(4)!=magic)return false;auto version=get(4);if(version!=1&&version!=2)return false;
    auto count=get(4);if(count>385)return false;
    std::vector<Entry> entries;std::array<bool,385> seen{};
    for(uint64_t i=0;i<count;++i) {
        if(size-4-pos<16)return false;
        auto slot=get(4),n=get(4),bits=get(8);
        if(slot>384||seen[slot])return false;
        if(version==2&&n==0){
            auto from=std::find_if(entries.begin(),entries.end(),[bits](const Entry& x){return x.slot==bits;});
            if(from==entries.end())return false;
            Entry copy{uint32_t(slot),from->sample};entries.push_back(std::move(copy));seen[slot]=true;continue;
        }
        if(n<4||n>maxFrames||n>(size-4-pos)/8)return false;
        seen[slot]=true;
        Entry e{uint32_t(slot),{}};std::memcpy(&e.sample.rate,&bits,8);
        if(!std::isfinite(e.sample.rate)||e.sample.rate<1000||e.sample.rate>768000)return false;
        for(auto* ch:{&e.sample.left,&e.sample.right}) {
            ch->resize(size_t(n));
            for(auto& x:*ch){uint32_t v=uint32_t(get(4));std::memcpy(&x,&v,4);if(!std::isfinite(x))return false;}
        }
        e.sample.analyse();entries.push_back(std::move(e));
    }
    if(pos!=size-4)return false;
    output.swap(entries);return true;
}
}
