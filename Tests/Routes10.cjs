// The Live routing row, without a browser or Live. A small stand-in answers like the Remote Script. EditorHost runs the real script.
const vm=require('vm'),assert=require('assert'),fs=require('fs');
const html=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8');
const src=html.slice(html.indexOf('let liveInfo10='),html.indexOf("drawAll();post('init');"));
function make(saved={}){
 const elements={},log=[],selects=[],timers=[],on={};
 const obj=tag=>{const e={value:'',dataset:{},options:[],children:[],hidden:false,disabled:false,parentElement:{},onclick(){},add(v){this.options.push(v)},append(...v){this.children.push(...v)},prepend(){},closest(){return this},querySelector(){return null},replaceChildren(...v){this.options=v},setAttribute(){},addEventListener(){}};if(tag==='select')selects.push(e);return e};
 const $=id=>{if(!elements[id]){elements[id]=obj();elements[id].parentElement=obj();elements[id].parentElement.parentElement=obj()}return elements[id]};
 const go={test:0,run:0};$('aTest').onclick=()=>go.test++;$('aActions').firstElementChild=obj();$('aActions').firstElementChild.onclick=()=>go.run++;$('aTitle').value='Instrument';
 const S={state:'IDLE',routingInfo:{type:2,channel:3}},data={source:null,instrument:'',monitor:true,track:'',trackOn:null,auto:true,last:'multi',port:'',title:'Instrument',...saved};
 const window={},context={window,$,S,el:obj,hand13:{menu:null},btn:(text,onclick)=>({text,onclick}),Option:function(text,value){return {text,value}},setTimeout:(f,d)=>timers.push(f),clearTimeout:n=>{if(n)timers[n-1]=null},post:(...v)=>log.push(v),send:(...v)=>{log.push(v);if(v[0]==='inputtype')S.routingInfo.type=v[1]},
  setup13:{data,set:x=>Object.assign(data,x),showPort(){$('aPort').value=data.port}},bus:{addEventListener:(k,f)=>on[k]=f}};
 vm.runInNewContext(src,context);const [mode,m,a,,trackMode,track]=selects;
 const base={one:true,rev:1,owned:false,direct:false,audio:['Choose','Keys','FX','Pad'],midi:['Choose','Keys','Pad'],taps:['Track output'],a:0,m:0,t:0,message:'Choose a uniquely named source'};let info={...base};
 const tell=x=>{info={...info,...x,rev:info.rev+1};on.live10({...info})},applies=()=>log.filter(x=>x[1]?.op==='apply'),accept=()=>{const q=applies().at(-1)[1];tell({owned:true,direct:q.m>0,a:q.a,m:q.m,message:'Audio \u2022 '+info.audio[q.a]})};
 return {window,S,$,data,log,go,mode,m,a,trackMode,track,tell,accept,applies,on,first:()=>on.live10({...info}),gone:()=>on.live10(null),run:()=>{for(let i=0,n=timers.length;i<n;i++){const f=timers[i];timers[i]=null;f?.()}},port:()=>$('aPort').value,live:window.route13,rev:()=>info.rev};
}
// The first choice, and what connected means.
{const x=make();x.live.page('capture');x.live.sync();x.first();assert.equal(x.mode.value,'1');assert.equal(x.applies().length,0);
 x.m.value=1;x.m.onchange();assert.equal(x.data.instrument,'Keys');assert.deepEqual({...x.applies()[0][1]},{op:'apply',rev:1,a:1,m:1,t:0,monitor:true});assert(x.m.disabled);assert.notEqual(x.port(),'@live11');
 x.accept();assert(x.live.connected());assert.equal(x.port(),'@live11');assert.equal(x.$('aTitle').value,'Keys');assert(!x.m.disabled);assert.deepEqual(x.log.find(v=>v[0]==='inputtype'),['inputtype',0]);
 x.$('aTest').onclick();assert.equal(x.go.test,1);
 // Leaving gives it back, and it is not shown as connected. Returning makes it again, also when the script was a step ahead.
 x.live.page('mod');assert(!x.live.connected());assert.equal(x.port(),'');x.tell({owned:false,direct:false,message:'Routing released'});assert.equal(x.applies().length,1);
 x.live.page('capture');assert.equal(x.applies().length,2);x.accept();assert(x.live.connected());
 x.live.page('mod');x.live.page('capture');x.tell({owned:false,direct:false,message:'Routing released'});x.run();assert.equal(x.applies().at(-1)[1].rev,x.rev());x.accept();assert(x.live.connected());
 // Released without a reason that we know: again. Changed by hand in Live: not.
 let n=x.applies().length;x.tell({owned:false,direct:false,message:'Routing released'});assert.equal(x.applies().length,n+1);x.accept();
 x.tell({owned:false,direct:false,message:'Routing changed externally'});assert.equal(x.applies().length,n+1);assert(!x.live.connected());
 // It also stays after leaving Capture and returning, and after opening the editor again.
 x.live.page('mod');x.live.page('capture');x.live.sync();x.run();assert.equal(x.applies().length,n+1);assert(!x.data.auto);assert(/changed in Live/.test(x.live.badge().title));
 // The next note reconnects first, and plays only then.
 x.$('aTest').onclick();assert.equal(x.go.test,1);x.accept();assert.equal(x.go.test,2);
 // After a run the route is given back and stays so until it is needed.
 x.$('aActions').firstElementChild.onclick();assert.equal(x.go.run,1);x.S.autoBusy=true;x.live.sync();n=x.applies().length;x.tell({owned:false,direct:false,message:'Routing released'});x.S.autoBusy=false;x.live.sync();x.run();assert.equal(x.applies().length,n);assert.equal(x.port(),'');
 // A track that goes missing keeps its name and comes back.
 x.live.page('mod');x.live.page('capture');x.accept();const midi=['Choose','Pad'],audio=['Choose','FX','Pad'];x.tell({owned:false,direct:false,midi,audio,message:'Choose a uniquely named source'});assert.equal(x.m.value,-1);assert.equal(x.data.instrument,'Keys');
 let why='';x.live.start(()=>assert.fail('played into the void'),{fail:t=>why=t});assert(/Keys is missing/.test(why));x.tell({midi:['Choose','Keys','Pad'],audio:['Choose','Keys','FX','Pad']});x.accept();assert(x.live.connected());
 // Live goes away and comes back.
 x.gone();assert.equal(x.port(),'');assert(!x.live.connected());x.live.start(()=>assert.fail(),{fail:t=>why=t});assert(/disconnected/.test(why));x.first();x.run();x.accept();assert(x.live.connected())}
// No endless attempts: a lost answer is retried a few times, then reported.
{const x=make({source:1,instrument:'Keys'});x.live.recalled();x.live.page('capture');x.first();assert.equal(x.applies().length,1);for(let i=0;i<20;i++)x.run();assert.equal(x.applies().length,6);assert.equal(x.live.badge().dataset.state,'bad');assert(/did not answer/.test(x.live.badge().title))}
// Live could not put a track back: say so, and touch nothing until the user acts.
{const x=make({source:1,instrument:'Keys'});x.live.recalled();x.live.page('capture');x.first();x.accept();x.live.page('mod');x.tell({owned:false,direct:false,message:'Check original output manually'});x.live.page('capture');x.live.sync();x.run();
 assert.equal(x.applies().length,1);assert.equal(x.live.badge().dataset.state,'bad');assert(/Check original output manually/.test(x.live.badge().title));x.$('aTest').onclick();assert.equal(x.go.test,0);x.accept();assert.equal(x.go.test,1);assert(x.live.connected())}
// A refusal is reported, not repeated.
{const x=make({source:1,instrument:'Keys'});x.live.recalled();x.live.page('capture');x.first();x.tell({message:'Start with both track outputs on Main'});x.run();x.live.sync();assert.equal(x.applies().length,1);assert.equal(x.live.badge().dataset.state,'bad')}
// Restore is remembered, hardware stays hardware, and its audio return comes back.
{const x=make({source:1,instrument:'Keys',auto:false});x.live.recalled();x.live.page('capture');x.first();x.run();assert.equal(x.applies().length,0);x.$('aTest').onclick();x.accept();assert.equal(x.go.test,1);assert(x.data.auto);
 x.data.port='synth';x.mode.value='0';x.mode.onchange();assert.equal(x.port(),'synth');assert.deepEqual(x.log.filter(v=>v[0]==='inputtype').at(-1),['inputtype',2]);assert.deepEqual(x.log.filter(v=>v[0]==='inputchannel').at(-1),['inputchannel',3]);assert(x.log.some(v=>v[1]?.op==='release'));
 const n=x.applies().length;x.tell({owned:false,direct:false,message:'Routing released'});x.live.page('mod');x.live.page('capture');x.run();assert.equal(x.applies().length,n);x.$('aTest').onclick();assert.equal(x.go.test,2)}
{const x=make({port:'synth'});x.live.recalled();x.live.page('capture');x.first();assert.notEqual(x.mode.value,'1');assert.equal(x.applies().length,0)}
// An audio track for threshold capture uses no instrument, and nothing is changed while recording.
{const x=make();x.live.page('capture');x.live.sync();x.first();x.track.value=2;x.track.onchange();assert.equal(x.applies()[0][1].m,0);assert.equal(x.applies()[0][1].a,2);x.accept();assert.equal(x.port(),'');const n=x.log.length;x.S.autoBusy=true;x.live.sync();x.trackMode.value='0';x.trackMode.onchange();assert.equal(x.log.length,n);assert(x.track.disabled);x.S.autoBusy=false;x.live.sync();assert(!x.track.disabled)}
console.log('Live routing passed: remembering, reconnecting, refusing, restoring, hardware and recording');
