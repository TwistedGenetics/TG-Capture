#include "../Source/SampleArchive.h"
#include <iostream>
#include <cstdlib>
#define CHECK(x) do{if(!(x)){std::cerr<<"FAIL "<<__LINE__<<" "<<#x<<"\n";std::exit(1);}}while(false)
int main(){
 using namespace tg::archive;
 std::vector<Entry> src;
 for(uint32_t slot:{0u,1u,16u}){
   Entry e{slot,{}};e.sample.rate=44100+slot;
   for(int i=0;i<1024;i++){e.sample.left.push_back(float(std::sin(i*.01)));e.sample.right.push_back(float(std::cos(i*.03)*.2));}
   e.sample.analyse();src.push_back(e);
 }
 std::vector<uint8_t> data;CHECK(encode(src,data));
 std::vector<Entry> dst;
 CHECK(decode(data.data(),data.size(),dst));CHECK(dst.size()==src.size());
 for(size_t i=0;i<src.size();i++){CHECK(dst[i].slot==src[i].slot);CHECK(dst[i].sample.rate==src[i].sample.rate);CHECK(dst[i].sample.left==src[i].sample.left);CHECK(dst[i].sample.right==src[i].sample.right);CHECK(dst[i].sample.gain==src[i].sample.gain);}
 CHECK(!decode(data.data(),data.size()-1,dst));CHECK(dst.size()==3);
 CHECK(!decode(data.data(),data.size(),dst,data.size()-1));
 auto broken=data;broken[21]^=1;CHECK(!decode(broken.data(),broken.size(),dst));
 auto saved=data;CHECK(!encode(src,data,data.size()-1));CHECK(data==saved);
 src.push_back(src[0]);CHECK(!encode(src,data));src.pop_back();
 src[0].sample.left[0]=std::numeric_limits<float>::quiet_NaN();CHECK(!encode(src,data));
 src[0].sample.left[0]=0;src[0].sample.right.pop_back();CHECK(!encode(src,data));
 // Recalculate checksum on a malformed frame count so structural validation is exercised.
 broken=saved;for(int i=16;i<20;++i)broken[i]=255;auto h=hash(broken.data(),broken.size()-4);for(int i=0;i<4;++i)broken[broken.size()-4+i]=uint8_t(h>>(8*i));
 CHECK(!decode(broken.data(),broken.size(),dst));CHECK(dst.size()==3);
 CHECK(encode({},data));CHECK(decode(data.data(),data.size(),dst));CHECK(dst.empty());
 std::cout<<"Sample archive checks passed\n";
}
