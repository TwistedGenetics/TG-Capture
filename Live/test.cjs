const vm=require('vm'),fs=require('fs'),assert=require('assert');
let tracks=[],writes=[],status;
const item=name=>({identifier:name,display_name:name});
function track(name,a,m){
 let t={id:tracks.length+1,name,has_audio_input:a,has_audio_output:a,has_midi_input:m,has_midi_output:1-a,is_grouped:0,
 getcount:()=>1,get(k){return typeof this[k]=='object'?JSON.stringify({[k]:this[k]}):[this[k]]},
 set(k,v){writes.push(this.id);this[k]=typeof v==='string'?JSON.parse(v)[k]:v}};
 tracks.push(t);return t
}
let h=track('Bridge',1,1),d=track('TG MIDI',0,1),s=track('Peak',1,1),a=track('Break',1,0);
h.available_routing_types=tracks.map(t=>item(t.name));h.routing_type=item('None');
h.available_routing_channels=[item('Post FX'),item('Pre FX')];h.routing_channel=item('Post FX');
d.available_output_routing_types=[item('Peak')];d.available_input_routing_types=[];
let pairs=2,selected;
let io=Object.create(h);io.set=function(k,v){assert(['routing_type','routing_channel'].includes(k));h.set(k,v)};
let ctx={LiveAPI:function(_,p){if(p==='this_device')return {getcount:()=>pairs};
if(p.startsWith('this_device audio_inputs')){assert.equal(p,'this_device audio_inputs '+(pairs-1));return io}
return p==='live_set'?{getcount:()=>tracks.length}:p.startsWith('this_device')?h:tracks[p.split(' ')[2]]},outlet(n,_,s){if(n===3)status=s;if(n===4)selected=_}};
vm.createContext(ctx);vm.runInContext(fs.readFileSync('TGBridgeJ10.js','utf8'),ctx);
ctx.refresh();assert.equal(ctx.audio.length,3);assert.equal(ctx.midi.length,2);
ctx.target(1);ctx.apply();assert.match(status,/Test only/);assert.equal(h.routing_type.identifier,'Peak');assert.equal(d.current_monitoring_state,2);
d.available_input_routing_types=[item('IAC Driver TG Capture')];ctx.tap(2);ctx.apply();assert.match(status,/connected/);assert.equal(h.routing_channel.identifier,'Pre FX');assert.equal(d.current_monitoring_state,0);
ctx.source(2);ctx.apply();assert.equal(h.routing_type.identifier,'Break');assert.equal(d.output_routing_type.identifier,'Peak');
ctx.target(0);ctx.apply();assert.equal(d.current_monitoring_state,0);
ctx.target(1);writes.forEach(id=>assert(id<=2));writes=[];tracks.pop();tracks.pop();ctx.apply();assert(!writes.length);assert.match(status,/changed/);
tracks.push(s,a);track('Peak',1,1);ctx.refresh();assert.equal(ctx.midi.length,1);
console.log('Mock Live routing passed')
tracks.pop();d.name="2-MIDI";ctx.refresh();assert.equal(ctx.midi[1].name,"Peak");assert.match(status,/Add TG MIDI/);ctx.target(1);ctx.apply();assert.equal(writes.length,0);
const original=ctx.LiveAPI;
ctx.LiveAPI=function(_,p){if(p.endsWith('devices 0'))return {get:()=>['TG MIDI.amxd']};return new original(_,p)};
ctx.refresh();assert(ctx.helper);ctx.target(1);ctx.apply();assert.match(status,/connected/);
d.available_output_routing_types=[];writes=[];ctx.refresh();ctx.target(1);ctx.apply();assert.match(status,/unavailable/);assert.equal(writes.length,0);
console.log('Helper discovery and missing routes passed')
d.available_output_routing_types=[item('Peak')];ctx.refresh();assert.equal(ctx.mi,1);assert.equal(ctx.ai,1);assert.equal(writes.length,0);
console.log('Live route readback passed')

assert.equal(selected,2);pairs=1;ctx.refresh();assert.equal(selected,1);
pairs=0;ctx.refresh();assert.match(status,/No device audio inputs/);assert.equal(writes.length,0);
console.log('Device IO selection and playback fallback passed')
pairs=2;ctx.refresh();const rev=ctx.revision10;writes=[];ctx.route10(rev-1,1,1,0);assert(!writes.length);
ctx.route10(rev,1,1,0);assert.match(status,/connected/);assert(writes.length>0);
console.log('Editor routing and stale selection checks passed')
