#pragma once
#include "SampleArchive.h"
#include <string>
namespace tg::project {
constexpr uint32_t magic=0x50534754; // TGSP
constexpr size_t maxMetadata=8u*1024u*1024u;
// Metadata is kept separate from sample data so it never enters the editor's JSON payload.
inline bool encode(const std::string& json,const std::vector<archive::Entry>& samples,std::vector<uint8_t>& result){
    if(json.empty()||json.size()>maxMetadata||json.find('\0')!=std::string::npos)return false;
    std::vector<uint8_t> audio;
    if(!archive::encode(samples,audio))return false;
    std::vector<uint8_t> out;out.reserve(20+json.size()+audio.size());
    archive::put(out,magic,4);archive::put(out,3,4);
    archive::put(out,json.size(),4);archive::put(out,audio.size()>>32,4);
    out.insert(out.end(),json.begin(),json.end());
    out.insert(out.end(),audio.begin(),audio.end());
    archive::put(out,archive::hash(out.data(),out.size()),4);
    result.swap(out);return true;
}
inline bool decode(const uint8_t* data,size_t size,std::string& json,std::vector<archive::Entry>& samples){
    if(!data||!size)return false;
    size_t pos=0;while(pos<size&&(data[pos]==' '||data[pos]=='\n'||data[pos]=='\r'||data[pos]=='\t'))++pos;
    if(pos<size&&data[pos]=='{'){
        // J05 and earlier used a NUL-terminated UTF-8 JSON stream.
        if(size>maxMetadata+1)return false;
        if(data[size-1]==0)--size;
        std::string text(reinterpret_cast<const char*>(data),size);
        if(text.find('\0')!=std::string::npos)return false;
        json.swap(text);samples.clear();return true;
    }
    if(size<20)return false;
    pos=0;auto get=[&](){uint32_t x=0;for(unsigned i=0;i<4;++i)x|=uint32_t(data[pos++])<<(8*i);return x;};
    if(get()!=magic)return false;auto version=get();if(version!=1&&version!=3)return false;
    size_t m=get(),a=get();if(m>size-20)return false;if(version==3){if(a!=((size-20-m)>>32))return false;a=size-20-m;}
    if(!m||m>maxMetadata||a>archive::maxBytes||m+a!=size-20)return false;
    pos=size-4;if(get()!=archive::hash(data,size-4))return false;
    std::string text(reinterpret_cast<const char*>(data+16),m);
    if(text.find('\0')!=std::string::npos)return false;
    std::vector<archive::Entry> payload;
    if(!archive::decode(data+16+m,a,payload))return false;
    json.swap(text);samples.swap(payload);return true;
}
}
