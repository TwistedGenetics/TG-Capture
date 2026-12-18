#pragma once
struct Hardware : juce::AudioIODeviceCallback {
 std::unique_ptr<juce::AudioIODeviceType> type;
 std::unique_ptr<juce::AudioIODevice> device;
 juce::StringArray names,channels;
 juce::String error;
 int index=0,pair=0;
 std::atomic<bool> active{false};
 juce::AbstractFifo fifo{32768};
 float l[32768]{},r[32768]{};
 int a=0,b=0;
 ~Hardware()override{close();}
 void close(){active=false;if(device){device->stop();device->close();device.reset();}}
 void scan(){
 #if JUCE_MAC
 if(!type)type.reset(juce::AudioIODeviceType::createAudioIODeviceType_CoreAudio());
 #endif
 names.clear();names.add("AU input (host routing)");
 if(type){type->scanForDevices();names.addArray(type->getDeviceNames(true));}
 }
 void choose(int i,int j,double sr){
 close();fifo.reset();error.clear();index=i;pair=j;channels.clear();
 if(i<=0){channels.add("Stereo");channels.add("Left");channels.add("Right");return;}
 if(!type||i>=names.size()||!(device.reset(type->createDevice({},names[i])),device)){error="Input unavailable";return;}
 auto n=device->getInputChannelNames();int count=n.size();
 for(int k=0;k+1<count;k+=2)channels.add("Stereo "+juce::String(k+1)+"/"+juce::String(k+2));
 for(int k=0;k<count;k++)channels.add(juce::String(k+1)+"  "+n[k]);
 if(j<0||j>=channels.size()){error="No input channels";return;}
 a=j<count/2?2*j:j-count/2;b=j<count/2?a+1:a;
 juce::BigInteger mask;mask.setBit(a);mask.setBit(b);
 auto current=device->getCurrentSampleRate();
 if(current>0&&current!=sr){error="Match device sample rate to Live";return;}
 error=device->open(mask,{},sr,device->getCurrentBufferSizeSamples());
 if(error.isEmpty()){device->start(this);active=true;}
 }
 void audioDeviceIOCallbackWithContext(const float*const* in,int n,float*const*,int,int frames,const juce::AudioIODeviceCallbackContext&)override{
 if(n<1)return;
 auto write=fifo.write(frames);int k=0;
 write.forEach([&](int i){l[i]=in[0][k];r[i]=in[n-1][k++];});
 }
 void audioDeviceAboutToStart(juce::AudioIODevice*)override{}
 void audioDeviceStopped()override{active=false;}
 bool get(float& x,float& y){
 auto read=fifo.read(1);if(!read.blockSize1)return false;x=l[read.startIndex1];y=r[read.startIndex1];return true;
 }
};
