// Included by AlloyEditor. All socket work runs on the UI thread.
std::unique_ptr<DatagramSocket> liveSocket;
uint64_t liveEndpoint=0;
int liveRevision=-1,liveTick=0,liveAge=0;
String liveToken;
void liveSend(var q){
 if(!liveSocket||!q.isObject())return;
 q.getDynamicObject()->setProperty("token",liveToken);
 auto text=JSON::toString(q,true);
 liveSocket->write("127.0.0.1",int(liveEndpoint>>42),text.toRawUTF8(),int(text.getNumBytesAsUTF8()));
}
void pollLive(){
 const auto id=p.livePair.endpoint.load();
 if(!id)return;
 if(id!=liveEndpoint){
  p.directRevision=-1;liveEndpoint=id;liveRevision=-1;liveAge=0;emit("live10",var());
  liveToken=String(int64(id&((uint64_t(1)<<42)-1)));
  liveSocket=std::make_unique<DatagramSocket>(false);
  if(!liveSocket->bindToPort(0,"127.0.0.1")){liveSocket.reset();return;}
 }
 if(!liveSocket)return;
 if(liveTick++%10==0)liveSend(JSON::parse("{\"op\":\"poll\"}"));
 if(++liveAge>84&&liveRevision>=0){emit("live10",var());p.directRevision=-1;liveRevision=-1;}
 if(liveSocket->waitUntilReady(true,0)!=1)return;
 char data[60001];String from;int portNumber=0;
 int len=liveSocket->read(data,60000,false,from,portNumber);
 if(len<=0||from!="127.0.0.1"||portNumber!=int(id>>42))return;
 auto msg=JSON::parse(String::fromUTF8(data,len));
 if(msg["token"].toString()!=liveToken)return;
 if(msg.hasProperty("ack")){
  if(p.direct&&p.pendingAck&&p.pendingAck==int(msg["ack"])){
   p.pendingAck=0;p.ackFailed=!bool(msg["ok"]);
   if(p.phase==Instrument::holding||p.phase==Instrument::testing||p.phase==Instrument::releasing)
    p.due=Time::getMillisecondCounterHiRes()+(p.phase==Instrument::testing?500.:1000.*double(p.recipe[p.phase==Instrument::holding?"hold":"tail"]));
  }
  return;
 }
 auto info=msg["state"];
 if(!info["audio"].isArray()||!info["midi"].isArray()||!info["taps"].isArray())return;
 liveAge=0;p.directRevision=bool(info["one"])&&bool(info["direct"])?int(info["rev"]):-1;
 if(liveRevision!=int(info["rev"])){liveRevision=int(info["rev"]);emit("live10",info);}
}
