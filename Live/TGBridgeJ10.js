// Max js, low priority only. Route dedicated tracks only on explicit Apply.
inlets=1; outlets=6;
var reason="";var audio=[],midi=[],taps=[],ai=0,mi=0,ti=0,host,helper,owner;
function api(p){return new LiveAPI(null,p)}
function val(t,k){return [].concat(t.get(k)).join(" ")}
function status(s){report10(String(s));outlet(3,"set",String(s))}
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
 var set=api("live_set"), tracks=[],helpers=[];
 for(var i=0;i<set.getcount("tracks");i++){
  var t=api("live_set tracks "+i),name=val(t,"name");
  tracks.push({id:t.id,name:name,index:i+1,a:+val(t,"has_audio_output"),m:+val(t,"has_midi_input")});
  if(+val(t,"has_midi_output")){
   var count=t.getcount("devices");
   for(var k=0;k<count;k++){
    var device=val(api("live_set tracks "+i+" devices "+k),"name");
    if(/^\s*TG[ _-]+MIDI(?:\.amxd)?\s*$/i.test(device)){
     if(count===1)helpers.push(t);else reason="Remove extra devices from the TG MIDI track";
    }
   }
  }
 }
 helper=helpers.length===1&&!reason?helpers[0]:null;
 if(!helper&&!reason)reason=helpers.length?"Multiple TG MIDI helpers • Keep one":"Drop TG MIDI.amxd on a separate empty MIDI track and Refresh";
 var ins=read(host,"available_routing_types"),outs=helper?read(helper,"available_output_routing_types"):[];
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
 if(ai&&helper&&+val(helper,"current_monitoring_state")===0){
  var dest=read(helper,"output_routing_type").identifier;
  for(var k=1;k<midi.length;k++)if(midi[k].id==audio[ai].id&&midi[k].output&&midi[k].output.identifier==dest)mi=k;
  menu(1,midi,mi)
 }
}
function init(){refresh()}
function refresh(){
 try{
  scan();ai=mi=ti=0;menu(0,audio,0);menu(1,midi,0);updateTap();
  restoreMenus();status("Playback ready • "+(helper?"MIDI helper available":"Add TG MIDI only for auto-sampling"))
 }catch(e){status(e)}
}
function updateTap(){
 taps=[{name:"Live default"}];ti=0;
 if(ai&&read(host,"routing_type").identifier==audio[ai].input.identifier)
 read(host,"available_routing_channels").forEach(function(c){taps.push({name:c.display_name,item:c})});
 menu(2,taps,0)
}
function source(i){ai=i;try{updateTap();status("Apply to connect audio and load tap options")}catch(e){status(e)}}
function target(i){
 mi=i;if(i){ai=0;menu(0,audio,0);updateTap()}if(i)for(var j=1;j<audio.length;j++)if(audio[j].id==midi[i].id){source(j);menu(0,audio,j);break}
 status(i&&reason?reason:i&&!midi[i].output?"Live MIDI To route unavailable":i&&!ai?"Select an audio return":"Apply when sampling is stopped")
}
function tap(i){ti=i;status("Apply to change tap")}
function monitor(t,n){t.set("current_monitoring_state",n);check(+val(t,"current_monitoring_state")===n,"Check track monitoring")}
function resolve(a,r){
 var m=a.filter(function(x){return x.id==r.id&&x.name===r.name});
 check(m.length===1,"Tracks changed • Refresh");return m[0]
}
function apply(){
 var changing=false;
 try{
  check(!mi||helper,reason||"Refresh to detect TG MIDI");
  check(ai,"Choose audio first");
  var a=audio[ai],m=midi[mi],old=helper&&helper.id,c=taps[ti];
  scan();a=resolve(audio,a);ai=audio.indexOf(a);
  check(!old||helper&&helper.id==old,"MIDI helper changed • Refresh");
  if(mi){check(helper&&old,"Add TG MIDI and refresh");m=resolve(midi,m);check(m.output,"Live MIDI To route unavailable");mi=midi.indexOf(m)}
  menu(0,audio,ai);menu(1,midi,mi);
  changing=true;
  if(mi)monitor(helper,2);
  
  if(read(host,"routing_type").identifier!=a.input.identifier)choose(host,"routing_type",a.input);
  if(c&&c.item)choose(host,"routing_channel",c.item);
  updateTap();var chosen=read(host,"routing_channel").identifier;for(var ix=1;ix<taps.length;ix++)if(taps[ix].item.identifier==chosen)ti=ix;menu(2,taps,ti);
  var msg="Audio • "+a.name+" / "+read(host,"routing_channel").display_name;
  if(mi){
   choose(helper,"output_routing_type",m.output);
   var bus=read(helper,"available_input_routing_types").filter(function(p){return /IAC/i.test(p.display_name)&&/TG Capture/i.test(p.display_name)});
   if(bus.length===1){choose(helper,"input_routing_type",bus[0]);monitor(helper,0);msg+=" • IAC connected"}
   else msg+=" • Test only / enable one IAC TG Capture input"
  }
  status(msg)
 }catch(e){if(changing&&mi&&helper)try{monitor(helper,2)}catch(ignore){}refresh();status(e)}
}

var revision10=0;
function report10(message){
 function names(rows){return rows.map(function(r){return r.name})}
 var info={rev:++revision10,audio:names(audio),midi:names(midi),taps:names(taps),a:ai,m:mi,t:ti,message:message};
 outlet(5,"snapshot",encodeURIComponent(JSON.stringify(info)))
}
function route10(rev,a,m,t){
 if(rev!==revision10||!audio[a]||!a||!midi[m]||!taps[t]||(a!==ai&&t!==0))return;
 ai=a;mi=m;ti=t;apply()
}
