const vm=require('vm'),assert=require('assert'),fs=require('fs');
let outputs=1,messages=[],status,off;
const row=name=>({display_name:name,identifier:name});
function io(id,route,tap){return {id,available_routing_types:[row('Keys')],routing_type:row(route),routing_channel:row(tap),available_routing_channels:[row(tap)],get(k){return JSON.stringify({[k]:this[k]})},set(k,v){this[k]=JSON.parse(v)[k]}}}
const audio=io(30,'none','Post FX'),dest=io(40,'none','Track In');
const tracks=['TG','Keys'].map((name,i)=>({id:1+i,get(k){return k==='name'?name:1}}));
const ctx={LiveAPI:function(_,p){return ({'this_device':{getcount:k=>k==='audio_inputs'?2:outputs},'this_device canonical_parent':tracks[0],'this_device audio_inputs 1':audio,'this_device midi_outputs 0':dest,live_set:{getcount:()=>2}})[p]||tracks[p.split(' ')[2]]},Task:function(f){this.schedule=ms=>{assert.equal(ms,500);off=f}},outlet(n,v,s){if(n===5)messages.push(v);if(n===3)status=s}};
vm.createContext(ctx);vm.runInContext(fs.readFileSync('TGOne.js','utf8'),ctx);
ctx.init();ctx.target(1);ctx.apply();assert.equal(audio.routing_type.identifier,'Keys');assert.equal(dest.routing_type.identifier,'Keys');ctx.probe();ctx.probe();off();assert.deepEqual(messages,[144,60,90,128,60,0]);ctx.refresh();assert.equal(ctx.mi,1);ctx.apply();dest.routing_type=row('None');ctx.probe();assert.equal(messages.length,6);
outputs=0;ctx.refresh();assert.match(status,/MIDI outputs 0/);ctx.target(1);ctx.apply();ctx.probe();assert.equal(messages.length,6);
console.log('Mock direct routing, C3 release, stale and unavailable destinations passed')
outputs=1;ctx.refresh();let monitor=1,acks=[],scheduled=[];
tracks[1].get=k=>k==='name'?'Keys':k==='current_monitoring_state'?monitor:1;
tracks[1].set=(k,v)=>{assert.equal(k,'current_monitoring_state');monitor=v};
ctx.Task=function(f){this.schedule=ms=>scheduled.push({f,ms});this.cancel=()=>{}};
ctx.outlet=(o,k,...args)=>{if(o===5)messages.push(k);if(o===6&&k==='ack')acks.push(args)};
ctx.route10(ctx.revision11,1,1,0,1);
messages=[];let seq=0;
for(let n=48;n<=72;n+=3)for(let velocity of [32,80,127]){
 ctx.play11(++seq,ctx.revision11,n,velocity,1,2000);assert.equal(monitor,0);
 ctx.play11(++seq,ctx.revision11,n,0,1,1000);
 assert.equal(scheduled.at(-1).ms,1250);scheduled.at(-1).f();assert.equal(monitor,1);
 assert.deepEqual(messages.slice(-6),[144,n,velocity,128,n,0]);
}
assert.equal(messages.length,162);assert.equal(acks.length,54);assert(acks.every(x=>x[1]===1));
ctx.play11(++seq,ctx.revision11,51,32,2,500);ctx.panic11();assert.deepEqual(messages.slice(-3),[129,51,0]);assert.equal(monitor,1);
ctx.apply();ctx.play11(++seq,ctx.revision11,60,90,1,300);scheduled.at(-1).f();assert.deepEqual(messages.slice(-3),[128,60,0]);monitor=2;scheduled.at(-1).f();assert.equal(monitor,2);
ctx.route10(ctx.revision11,1,1,0,0);ctx.play11(++seq,ctx.revision11,60,90,1,100);assert.equal(acks.at(-1)[1],0);assert.equal(monitor,2);
console.log('27 direct notes, velocity, panic, timeout and monitor restoration passed')
