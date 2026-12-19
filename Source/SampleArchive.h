#pragma once
// J06 sample payload codec. No JUCE or filesystem dependencies.
// All numbers use explicit little-endian representation. Slot 0 is the
// original main sample; slots 1–16 are mapped sample zones.
#include "Engine.h"
#include <cstring>
#include <limits>
namespace tg::archive {
constexpr size_t maxBytes = 64u * 1024u * 1024u;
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
    if(entries.size()>17 || budget<16) return false;
    size_t total=16; uint32_t seen=0;
    for(auto& e:entries) {
        if(e.slot>16 || (seen&(1u<<e.slot)) || !valid(e.sample)) return false;
        seen|=1u<<e.slot;
        size_t bytes=16+8*e.sample.left.size();
        if(bytes>budget-total) return false;
        total+=bytes;
    }
    std::vector<uint8_t> out;out.reserve(total);
    put(out,magic,4);put(out,1,4);put(out,entries.size(),4);
    for(auto& e:entries) {
        put(out,e.slot,4);put(out,e.sample.left.size(),4);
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
    if(get(4)!=magic||get(4)!=1)return false;
    auto count=get(4);if(count>17)return false;
    std::vector<Entry> entries;uint32_t seen=0;
    for(uint64_t i=0;i<count;++i) {
        if(size-4-pos<16)return false;
        auto slot=get(4),n=get(4),bits=get(8);
        if(slot>16||(seen&(1u<<slot))||n<4||n>maxFrames||n>(size-4-pos)/8)return false;
        seen|=1u<<slot;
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
