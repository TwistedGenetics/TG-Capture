// Editor only. No filesystem or socket calls on the audio thread.
std::unique_ptr<DatagramSocket> liveSocket;
int livePort=0,liveRevision=-1,liveTick=0,liveAge=0;
String liveToken;
bool owns12=false;
void liveSend(var q){
 if(!liveSocket||!q.isObject())return;
 auto* d=q.getDynamicObject();
 d->setProperty("token",liveToken);
 d->setProperty("virtual",p.virtual12!=nullptr);
 auto text=JSON::toString(q,true);
 liveSocket->write("127.0.0.1",livePort,text.toRawUTF8(),int(text.getNumBytesAsUTF8()));
}
void release12(){
 // Nothing may keep sounding on a track that gets its own MIDI input back.
 if(owns12&&p.virtual12)for(int ch=1;ch<=16;++ch)p.virtual12->sendMessageNow(MidiMessage::allNotesOff(ch));
 liveSend(JSON::parse("{\"op\":\"release\"}"));
 owns12=false;p.directRevision=-1;
}
void pollLive(){
 if(liveTick++%24==0){
  auto file=File::getSpecialLocation(File::userHomeDirectory).getChildFile("Library/Caches/TGCaptureJ12.json");
  auto cfg=file.existsAsFile()&&file.getSize()<512?JSON::parse(file.loadFileAsString()):var();
  auto token=cfg["token"].toString();
  int endpoint=int(cfg["port"]);
  if(token!=liveToken||endpoint!=livePort){
   liveSocket.reset();livePort=0;liveToken.clear();liveRevision=-1;p.directRevision=-1;owns12=false;
   emit("live10",var());
   if(token.length()==48&&endpoint>=1024&&endpoint<=65535){
    auto sock=std::make_unique<DatagramSocket>(false);
    if(sock->bindToPort(0,"127.0.0.1")){
     liveSocket=std::move(sock);livePort=endpoint;liveToken=token;
     if(!p.virtual12)p.virtual12=MidiOutput::createNewDevice("TG Capture J12");
    }
   }
  }
 }
 if(!liveSocket)return;
 if(owns12&&!p.capturePage&&!p.direct)release12();
 if(liveTick%10==1)liveSend(JSON::parse("{\"op\":\"poll\"}"));
 if(++liveAge>72&&liveRevision>=0){emit("live10",var());p.directRevision=-1;liveRevision=-1;owns12=false;}
 if(liveSocket->waitUntilReady(true,0)!=1)return;
 char data[60001];String from;int portNumber=0;
 int len=liveSocket->read(data,60000,false,from,portNumber);
 if(len<=0||from!="127.0.0.1"||portNumber!=livePort)return;
 auto msg=JSON::parse(String::fromUTF8(data,len));
 if(msg["token"].toString()!=liveToken)return;
 auto info=msg["state"];
 if(!info["audio"].isArray()||!info["midi"].isArray()||!info["taps"].isArray())return;
 liveAge=0;
 if(int(info["rev"])<liveRevision)return;
 owns12=bool(info["owned"]);
 p.directRevision=owns12&&bool(info["direct"])?int(info["rev"]):-1;
 p.midiRoute12=info["port"].toString();
 if(liveRevision!=int(info["rev"])){liveRevision=int(info["rev"]);emit("live10",info);}
}
