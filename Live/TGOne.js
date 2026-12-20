// Max js, low priority only. Route dedicated tracks only on explicit Apply.
inlets=1; outlets=7;
var reason="";var audio=[],midi=[],taps=[],ai=0,mi=0,ti=0,host,dest,owner;
function api(p){return new LiveAPI(null,p)}
function val(t,k){return [].concat(t.get(k)).join(" ")}
function status(s){report11(String(s));outlet(3,"set",String(s))}
function check(x,s){if(!x)throw Error(s)}
function read(t,k){
 var raw=[].concat(t.get(k)), v=raw[0]==="dictionary"?JSON.parse(new Dict(raw[1]).stringify()):JSON.parse(raw.join(" "));
 return v[k]===undefined?v:v[k]
}
function choose(t,k,item){
 check(item&&item.identifier!==undefined,"Missing "+k);
 var obj={};obj[k]=item;
 for(var j=0;j<2;j++){
  try{t.set(k,JSON.stringify(j?item:obj));if(String(read(t,k).identifier)===String(item.identifier))return}catch(e){}
 }
 throw Error("Live refused "+item.display_name+" / "+k)
}
function menu(n,a,i){outlet(n,"clear");for(var j=0;j<a.length;j++)outlet(n,"append",a[j].name);outlet(n,"set",i)}
function match(items,name,index){
 var hits=items.filter(function(o){return o.display_name===name||o.display_name===index+"-"+name||o.display_name===index+" "+name});
 return hits.length===1?hits[0]:null
}
function scan(){
 reason="";
 owner=api("this_device canonical_parent");
 check(+val(owner,"has_midi_input"),"Use a MIDI track");
 var countInputs=api("this_device").getcount("audio_inputs");
 check(countInputs>0,"Playback ready • No device audio inputs");
 var pair=countInputs>1?1:0;
 host=api("this_device audio_inputs "+pair);outlet(4,pair+1);
 check(+host.id,"Playback ready • Live has not exposed stereo input 3/4");
 var set=api("live_set"), tracks=[];
 for(var i=0;i<set.getcount("tracks");i++){
  var t=api("live_set tracks "+i),name=val(t,"name");
  tracks.push({id:t.id,name:name,index:i+1,a:+val(t,"has_audio_output"),m:+val(t,"has_midi_input")});
 }
 var outputs=api("this_device").getcount("midi_outputs");
 dest=outputs===1?api("this_device midi_outputs 0"):null;
 reason=dest?"":"Live reports "+outputs+" MIDI outputs • need one";
 var ins=read(host,"available_routing_types"),outs=dest?read(dest,"available_routing_types"):[];
 audio=[{name:"Choose audio source"}];midi=[{name:"Audio only"}];
 tracks.forEach(function(r){
  if(!r.a||r.id==owner.id||tracks.filter(function(q){return q.name===r.name}).length!==1)return;
  r.input=match(ins,r.name,r.index);r.output=match(outs,r.name,r.index);
  if(r.input)audio.push(r);
  if(r.m)midi.push(r)
 })
}
function restoreMenus(){
 var input=read(host,"routing_type").identifier;
 for(var i=1;i<audio.length;i++)if(audio[i].input.identifier==input)ai=i;
 menu(0,audio,ai);updateTap();
 if(ai){
  var tapId=read(host,"routing_channel").identifier;
  for(var j=1;j<taps.length;j++)if(taps[j].item.identifier==tapId)ti=j;
  menu(2,taps,ti)
 }
 if(ai&&dest){
  var selectedDest=read(dest,"routing_type").identifier;
  for(var k=1;k<midi.length;k++)if(midi[k].id==audio[ai].id&&midi[k].output&&midi[k].output.identifier==selectedDest)mi=k;
  menu(1,midi,mi)
 }
}
function init(){refresh()}
function refresh(){if(held11||playing)return;armed=null;
 try{
  scan();ai=mi=ti=0;menu(0,audio,0);menu(1,midi,0);updateTap();
  restoreMenus();diagnose()
 }catch(e){status(e)}
}
function updateTap(){
 taps=[{name:"Live default"}];ti=0;
 if(ai&&read(host,"routing_type").identifier==audio[ai].input.identifier)
 read(host,"available_routing_channels").forEach(function(c){taps.push({name:c.display_name,item:c})});
 menu(2,taps,0)
}
function source(i){if(held11||playing)return;armed=null;ai=i;try{updateTap();status("Apply to connect audio and load tap options")}catch(e){status(e)}}
function target(i){if(held11||playing)return;
 mi=i;if(i){ai=0;menu(0,audio,0);updateTap()}if(i)for(var j=1;j<audio.length;j++)if(audio[j].id==midi[i].id){source(j);menu(0,audio,j);break}
 status(i&&reason?reason:i&&!midi[i].output?"Live MIDI To route unavailable":i&&!ai?"Select an audio return":"Apply when sampling is stopped")
}
function tap(i){if(held11||playing)return;armed=null;ti=i;status("Apply to change tap")}
function resolve(a,r){
 var m=a.filter(function(x){return x.id==r.id&&x.name===r.name});
 check(m.length===1,"Tracks changed • Refresh");return m[0]
}
function apply(){
 if(playing||held11)return status("Wait for note release");armed=null;
 try{
  check(!mi||dest,reason||"Refresh Live ports");
  check(ai,"Choose audio first");
  var a=audio[ai],m=midi[mi],old=dest&&dest.id,c=taps[ti];
  scan();a=resolve(audio,a);ai=audio.indexOf(a);
  check(!old||dest&&dest.id==old,"MIDI dest changed • Refresh");
  if(mi){check(dest&&old,"Refresh Live ports");m=resolve(midi,m);check(m.output,"Live MIDI To route unavailable");mi=midi.indexOf(m)}
  menu(0,audio,ai);menu(1,midi,mi);


  
  if(read(host,"routing_type").identifier!=a.input.identifier)choose(host,"routing_type",a.input);
  if(c&&c.item)choose(host,"routing_channel",c.item);
  updateTap();var chosen=read(host,"routing_channel").identifier;for(var ix=1;ix<taps.length;ix++)if(taps[ix].item.identifier==chosen)ti=ix;menu(2,taps,ti);
  var msg="Audio • "+a.name+" / "+read(host,"routing_channel").display_name;
  if(mi){
   choose(dest,"routing_type",m.output);
   var channels=read(dest,"available_routing_channels");
   var trackIn=channels.filter(function(x){return /^track in$/i.test(x.display_name)});
   if(trackIn.length===1)choose(dest,"routing_channel",trackIn[0]);
   check(read(host,"routing_type").identifier==a.input.identifier,"Live changed the audio return");
   armed={track:api("live_set tracks "+(m.index-1)),tap:chosen,m:m.id,a:a.id,output:m.output.identifier,input:a.input.identifier};
   msg=m.name+" → "+read(dest,"routing_channel").display_name+" • "+msg;
  }
  status(msg)
 }catch(e){refresh();status(e)}
}
var playing=false,armed=null,offTask;
function diagnose(){
 status("Audio inputs "+api("this_device").getcount("audio_inputs")+" • MIDI outputs "+api("this_device").getcount("midi_outputs")+" • "+midi.filter(function(r){return r.output}).length+" synth routes")
}
function stopnote(){
 if(!playing)return;
 outlet(5,128);outlet(5,60);outlet(5,0);playing=false
}
function probe(){
 try{
  if(playing||held11)return;
  check(armed&&ai&&mi&&midi[mi].id==armed.m&&audio[ai].id==armed.a,"Choose a synth and Apply first");
  check(read(dest,"routing_type").identifier==armed.output&&read(host,"routing_type").identifier==armed.input,"Routes changed • Apply again");
  offTask=new Task(stopnote,this);playing=true;offTask.schedule(500);
  outlet(5,144);outlet(5,60);outlet(5,90);
  status("Sent C3 • Check synth and both input meters")
 }catch(e){status(e)}
}
function notifydeleted(){panic11()}

var revision11=0,held11=null,monitor11=null,watch11=null,restore11=null,autoMonitor11=false;
function report11(message){
 function names(rows){return rows.map(function(r){return r.name})}
 var info={rev:++revision11,audio:names(audio),midi:names(midi),taps:names(taps),a:ai,m:mi,t:ti,message:message,direct:!!armed,one:true,autoMonitor:autoMonitor11};
 outlet(6,"snapshot",encodeURIComponent(JSON.stringify(info)))
}
function route10(rev,a,m,t,monitor){
 if(playing||held11||rev!==revision11||!audio[a]||!a||!midi[m]||!taps[t]||(a!==ai&&t!==0))return;
 restoreMonitor11();autoMonitor11=monitor===1;ai=a;mi=m;ti=t;apply()
}
function restoreMonitor11(){
 if(restore11)restore11.cancel();restore11=null;
 var r=monitor11;monitor11=null;
 if(r)try{if(r.track.id==r.id&&+val(r.track,"current_monitoring_state")===0)r.track.set("current_monitoring_state",r.before)}catch(e){status("Check source monitor manually")}
}
function release11(tail){
 if(watch11)watch11.cancel();watch11=null;
 if(held11){var h=held11;held11=null;outlet(5,128+h.ch);outlet(5,h.note);outlet(5,0)}
 if(monitor11){if(restore11)restore11.cancel();restore11=new Task(restoreMonitor11,this);restore11.schedule((tail||0)+250)}
}
function panic11(){stopnote();release11();restoreMonitor11();armed=null;status("Stopped • Apply before sampling")}
function play11(seq,rev,n,v,ch,limit){
 try{
  if(!v){release11(limit);outlet(6,"ack",seq,1);return}
  check(!playing&&!held11&&armed&&rev===revision11,"Apply the Live route again");
  check(armed.track.id==armed.m&&read(dest,"routing_type").identifier==armed.output&&read(host,"routing_type").identifier==armed.input&&read(host,"routing_channel").identifier==armed.tap,"Route changed • Apply again");
  if(restore11)restore11.cancel();
  var before=+val(armed.track,"current_monitoring_state");
  if(before!==0){
   check(autoMonitor11,"Set source Monitor In or enable temporary monitoring");
   monitor11={track:armed.track,id:armed.m,before:before};
   armed.track.set("current_monitoring_state",0);
   check(+val(armed.track,"current_monitoring_state")===0,"Cannot set Monitor In")
  }
  held11={ch:ch-1,note:n};watch11=new Task(function(){release11();status("Note timeout • sampling stopped")},this);
  watch11.schedule(limit+750);
  outlet(5,143+ch);outlet(5,n);outlet(5,v);outlet(6,"ack",seq,1)
 }catch(e){release11();restoreMonitor11();outlet(6,"ack",seq,0);status(String(e))}
}
