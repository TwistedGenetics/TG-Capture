const assert=require('assert'),fs=require('fs'),vm=require('vm')
const html=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8')
let modal,events=[]
const c={S:{state:'READY',ready:true,duration:500,start:10,end:490},tabDefs:[['map','Map'],['capture','Capture'],['slice','Slice'],['playback','Playback']],groupChoice:{},send:(...args)=>events.push(args),showTab:n=>events.push(['tab',n]),modal8:(t,m,a)=>modal=a}
Object.assign(c,{$:()=>null});
vm.createContext(c)
vm.runInContext(html.slice(html.indexOf('function locked8'),html.indexOf('function autoPanel8')),c)
for(const mode of ['map','slice','playback','capture']){
 for(const target of ['map','slice','playback','capture']){
  Object.assign(c.S,{instrumentMode:mode,ready:true,file:'Break.wav',duration:500,history:['Break.wav'],slices:mode==='slice'?[{}]:[],zones:mode==='map'?[{}]:[]});
  c.bins=[1];c.regionData8=[1];c.cutUndo=[1];assert.equal(c.locked8(target,c.S),target!==mode)
  if(mode===target)continue
  events=[];c.navigate8(target);assert.equal(modal[0][0],'Cancel');assert.equal(events.length,0)
  assert.equal(c.S.file,'Break.wav');assert.equal(c.bins.length,1);
  modal[2][1]();assert.equal(c.S.instrumentMode,target);
  assert.deepEqual(events[0].slice(0,2),['clearBank',target]);assert(!c.S.ready&&!c.S.duration&&!c.S.file);
  assert(!c.bins.length&&!c.regionData8.length&&!c.cutUndo.length);assert.equal(c.S.history[0],'Break.wav');assert.equal(c.S.zones.length+c.S.slices.length,0)
 }
}
Object.assign(c.S,{instrumentMode:'capture',state:'READY',ready:true,file:'Break.wav',duration:500,start:10,end:490});
events=[];c.navigate8('playback',true);assert.equal(c.S.file,'Break.wav');assert(!events.some(e=>e[0]==='clearBank'));
c.S.instrumentMode='capture';events=[];c.sendSlice8();assert.equal(events.length,0);modal[2][1]()
assert.equal(c.S.instrumentMode,'slice');assert.equal(c.S.start,10);assert.equal(c.S.end,490)
c.S.instrumentMode='capture';events=[];c.sendSlice8();modal[1][1]();assert.equal(events[0][1].start,0);assert.equal(events[0][1].end,500)
// Nothing loaded: no question and nothing is cleared. Anything that could be lost still asks.
const empty={instrumentMode:'playback',state:'IDLE',ready:false,file:'',zones:[],slices:[],edits:[],undoCount:0,redoCount:0,processedReady:false};
for(const mode of ['map','slice','playback','capture'])for(const target of ['map','slice','playback','capture']){
 Object.assign(c.S,empty,{instrumentMode:mode});modal=null;events=[];assert(!c.locked8(target,c.S));c.navigate8(target);assert.equal(modal,null);assert(!events.some(e=>e[0]==='clearBank'));assert.deepEqual(events.at(-1),['tab',target]);assert.equal(c.S.instrumentMode,target)
 if(mode!==target)for(const some of [{ready:true,state:'READY'},{file:'a.wav'},{zones:[{}]},{slices:[{}]},{edits:['fade']},{undoCount:1},{redoCount:1},{processedReady:true}]){
  Object.assign(c.S,empty,{instrumentMode:mode},some);modal=null;events=[];if(mode==='capture'&&!some.ready)continue;c.navigate8(target);assert(modal,JSON.stringify(some));assert.equal(events.length,0)}
}
console.log('Exclusive modes and Capture to Slice passed')
