tg::HitTail hitTailFor(const var& q)const{
 tg::HitTail t;
 t.length=q.hasProperty("hitLength")?jlimit(1.,100.,double(q["hitLength"])):100.;
 t.decayMs=jlimit(0.,4000.,double(q["hitDecay"]));
 const double cap=jlimit(0.,4000.,double(model["allHitDecay"]));
 if(cap>0&&(t.decayMs==0||t.decayMs>cap))t.decayMs=cap;
 t.curve=jlimit(0,2,int(q["hitCurve"]));
 t.protect=!q.hasProperty("hitProtect")||bool(q["hitProtect"]);
 return t;
}
// Called for parameter changes and session recall.
void configure(){
 auto s=model["synth"];
 auto num=[&](String k){return double(s[Identifier(k)]);};
 auto str=[&](String k){return s[Identifier(k)].toString();};
 auto pick=[&](String k,String values){return jmax(0,StringArray::fromTokens(values,",","").indexOf(str(k)));};
 auto& e=engine;auto& p=e.p;auto& fx=e.fx;
 capturePage=model["editorTab"].toString()=="capture";
 p.dry=capturePage&&!bool(model["captureFX"]);set("engineBypassed",p.dry);
 p.root=jlimit(0,127,int(model["rootNote"]));p.one=str("triggerMode")=="one";
 p.mode=pick("direction","forward,loop,pingpong");p.reverse=str("direction")=="reverse";p.through=str("loopRelease")=="through";p.xf=num("loopFade");
 p.curve=pick("ampCurve","linear,exponential,logarithmic");e.env[0].curve=pick("feCurve","linear,exponential,logarithmic");
 p.attack=num("ampAttack");p.decay=num("ampDecay");p.sustain=num("ampSustain")*.01;p.release=num("ampRelease");p.hold=num("ampHold");p.retrigger=str("ampRetrigger")=="on";
 p.tune=num("transpose")+num("fine")*.01;p.vel=num("vel")*.01;p.level=.32*std::pow(10.,num("level")/20);p.pan=num("pan")*.01;
 p.limit=str("voiceMode")=="mono"?1:jlimit(1,tg::Engine::maxVoices,int(num("polyphony"))>0?int(num("polyphony")):8);
 for(int i=p.limit;i<tg::Engine::maxVoices;++i)e.voices[i]={};p.unison=jlimit(1,p.limit,int(num("unison")));p.detune=num("detune");
 p.quality=pick("hqInterpolation","linear,cubic,bandlimited");
 p.norm=bool(model["norm"])&&!bool(model["original"]);
 double dur=jmax(1.,double(model["duration"]));bool full=model["scope"].toString()=="full";
 p.start=full?0:jlimit(0.,.999999,double(model["start"])/dur);p.end=full?1:jlimit(double(p.start),1.,double(model["end"])/dur);
 p.lo=num("loopStart")*.01;p.hi=num("loopEnd")*.01;p.fadeIn=model["fadeIn"];p.fadeOut=model["fadeOut"];
 threshold=model["threshold"];floorDb=model["off"];
 resample=model["resampleMode"];
 const bool canMonitor=tg::Recorder::permitsInputMonitoring(capturePage,resample);
 monitor=tg::Recorder::autoInputMonitoring(canMonitor,monitorWasAllowed,bool(model["inputMonitoring"]));
 monitorWasAllowed=canMonitor;set("inputMonitoring",monitor);gainIn=Decibels::decibelsToGain(float(model["inputGainDb"]));monitorGain=Decibels::decibelsToGain(float(model["monitorDb"]));
 rec.pre=int(engine.sr*.001*double(model["preMs"]));rec.hold=jmax(1,int(engine.sr*.001*(double(model["hold"])+double(model["tailMs"]))));rec.maximum=int(engine.sr*double(model["maxLength"]));
 midiChannel=model["midiChannel"];rolling=model["rollActive"];
 auto dest=[&](String k){return pick(k,"none,pitch,cutoff1,volume,pan,cutoff2,resonance,drive");};
 for(int i=0;i<4;i++){
  auto& l=e.lfos[i];String n(i+1);l.shape=pick("lfoShape"+n,"sine,triangle,saw,square");
  double mult[]={0,4,2,1,.5,.25,.125};int sync=pick("lfoSync"+n,"free,1/16,1/8,1/4,1/2,1 bar,2 bars");
  l.hz=sync?num("tempo")/60*mult[sync]:num("lfoRate"+n);l.amt=num("lfoAmt"+n)*.01;l.dest=dest("lfoDest"+n);l.retrig=str("lfoRetrigger"+n)=="on";l.offset=num("lfoPhase"+n)/360;
 }
 for(int i=0;i<3;i++){
  auto& u=e.env[i];String k=i==0?"fe":i==1?"aux":"pe";u.a=num(k+"Attack");u.h=num(k+"Hold");u.d=num(k+"Decay");u.s=num(k+"Sustain")*.01;u.r=i==0?num("feRelease"):p.release;u.amt=i==0?num("filterEnv")*.25:i==1?num("auxAmount")*.01:num("pitchEnv")/12;u.dest=i==0?2:i==1?dest("auxDest"):1;u.retrig=str(k+"Retrigger")!="off";
 }
 p.key=num("keyTrack")/1200;p.velocity=num("velocityFilter")*.04;p.wheel=num("wheelFilter")*.04;p.pressure=num("aftertouchFilter")*.04;
 fx.parallel=str("routing")=="parallel";fx.balance=num("filterMix")*.01;
 for(int i=0;i<2;i++){
  String k(i+1);auto& f=fx.f[i];f.enabled=str("type"+k)!="off";f.trim=0;f.model=pick("type"+k,"lp12,lp24,hp12,bp12,notch,morph,reese,jungle,vocal,ladder");f.cutoff=num("cutoff"+k);f.resonance=num("res"+k);f.drive=num("drive"+k);f.colour=num("morph"+k);
 }
 auto& c=fx.comp;c.trim=0;c.model=9;c.eql=num("eqLow");c.eqm=num("eqMid");c.eqh=num("eqHigh");c.trans=num("transient");c.lim=num("limit");c.wetpct=c.character=num("compress");c.enabled=c.eql||c.eqm||c.eqh||c.trans||c.lim||c.character;
 auto& d=fx.dist;d.trim=0;d.model=7+pick("distType","soft,fold,unused,hard,crush");d.character=d.wetpct=num("dist");d.enabled=str("distType")!="off"&&d.wetpct;
 auto& m=fx.mod;m.trim=0;m.model=str("modType")=="ring"?10:4+pick("modType","chorus,flanger,phaser");m.ringhz=num("ringHz");m.time=100*std::log(jmax(.05,num("modRate"))/.05)/std::log(200.);m.wetpct=num("modMix");m.enabled=str("modType")!="off"&&m.wetpct;
 auto& t=fx.delay;t.trim=0;t.model=jmin(2,pick("delayType","stereo,pingpong,dub,tape"));t.tapeon=str("delayType")=="tape";t.wetpct=num("delayMix");t.enabled=t.wetpct>0;t.feedback=num("delayFB");t.time=100*std::log(jmax(10.,num("delayTime"))/10)/std::log(150.);
 auto& v=fx.verb;v.trim=0;v.model=3;v.wetpct=num("verb");v.character=num("verbSize");v.feedback=str("verbType")=="hall"?70:str("verbType")=="plate"?48:25;v.gatedrv=str("verbType")=="gated";v.glitchmode=pick("glitchType","off,stutter,reverse-grain,freeze");v.glitchmix=v.glitchmode?num("glitch"):0;v.grainms=num("grain");v.enabled=v.wetpct||v.glitchmix;
 StringArray blocks{"EQ + dynamics","distortion","modulation","delay","reverb + glitch"};
 for(int i=0;i<5;i++)fx.order[i]=jmax(0,blocks.indexOf(model["fxOrder"][i].toString()));
 e.nr=0;bool zone=model["zoneOn"];e.mappingActive=zone||bool(model["sliceOn"]);auto list=zone?model["zones"]:model["slices"];
 if(zone||bool(model["sliceOn"]))for(int i=0;i<jmin(zone?384:64,list.size());i++){
  auto q=list[i];int z=q["slot"];if(zone&&(z<0||z>=384||e.zones[z].size()<4||int(q["low"])<0||int(q["high"])>127||int(q["low"])>int(q["high"])||int(q["root"])<0||int(q["root"])>127||int(q["vlo"])<1||int(q["vhi"])>127||int(q["vlo"])>int(q["vhi"])))continue;
  if(!zone&&(p.root+i>127||double(q["start"])<0||double(q["end"])<=double(q["start"])||double(q["end"])>dur))continue;
  auto& r=e.regions[e.nr++];r={};r.zone=zone?z:-1;r.low=zone?int(q["low"]):jmin(127,p.root+i);r.high=zone?int(q["high"]):r.low;r.root=zone?int(q["root"]):r.low;
  r.attack=p.attack;r.release=p.release;
  if(zone){r.vmin=q["vlo"];r.vmax=q["vhi"];}else{r.a=double(q["start"])/dur;r.b=double(q["end"])/dur;r.tune=q["pitch"];r.pan=double(q["pan"])*.01;r.gain=std::pow(10.,double(q["level"])/20);r.reverse=q["reverse"];r.attack=double(q["attack"])<0?p.attack:double(q["attack"]);r.release=double(q["release"])<0?p.release:double(q["release"]);r.choke=q["choke"];r.tail=hitTailFor(q);}
  auto value=[&](const char* k,double def,double low,double high){return q.hasProperty(k)?jlimit(low,high,double(q[k])):def;};
  const double start=r.a,span=r.b-start;
  r.a=start+span*value("trimA",0,0,.999999);r.b=start+span*value("trimB",1,0,1);
  if(r.b<=r.a){--e.nr;continue;}
  if(zone){
    r.tune=value("pitch",0,-48,48);r.reverse=q["reverse"];r.gain=std::pow(10.,value("level",0,-90,90)/20);
    r.attack=value("attack",p.attack,0,30000);r.release=value("release",p.release,0,30000);
  }
  r.decay=value("decay",-1,0,30000);r.sustain=value("sustain",-1,0,1);
  r.loop=int(value("localLoop",-1,0,2));r.lo=value("braceA",0,0,.999);r.hi=value("braceB",1,r.lo+.001,1);
  r.xf=value("xf",0,0,2000);r.fadeIn=value("inMs",0,0,30000);r.fadeOut=value("outMs",0,0,30000);
  if(q.hasProperty("localNorm"))r.normal=bool(q["localNorm"]);

 }
}

