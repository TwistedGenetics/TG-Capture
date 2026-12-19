const assert=require('assert'),fs=require('fs'),vm=require('vm')
const html=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8')
let modal,events=[]
const c={S:{state:'READY',ready:true,duration:500,start:10,end:490},tabDefs:[['map','Map'],['capture','Capture'],['slice','Slice'],['playback','Playback']],groupChoice:{},send:(...args)=>events.push(args),showTab:n=>events.push(['tab',n]),modal8:(t,m,a)=>modal=a}
vm.createContext(c)
vm.runInContext(html.slice(html.indexOf('function locked8'),html.indexOf('function autoPanel8')),c)
for(const mode of ['map','slice','playback']){
 for(const target of ['map','slice','playback','capture']){
  c.S.instrumentMode=mode;assert.equal(c.locked8(target,c.S),target!==mode)
  if(mode===target)continue
  events=[];c.navigate8(target);assert.equal(modal[0][0],'Cancel');assert.equal(events.length,0)
  modal[2][1]();assert.equal(c.S.instrumentMode,target);assert.equal(c.S.zones.length+c.S.slices.length,0)
 }
}
c.S.instrumentMode='capture';events=[];c.sendSlice8();assert.equal(events.length,0);modal[2][1]()
assert.equal(c.S.instrumentMode,'slice');assert.equal(c.S.start,10);assert.equal(c.S.end,490)
c.S.instrumentMode='capture';events=[];c.sendSlice8();modal[1][1]();assert.equal(events[0][1].start,0);assert.equal(events[0][1].end,500)
console.log('Exclusive modes and Capture to Slice passed')
