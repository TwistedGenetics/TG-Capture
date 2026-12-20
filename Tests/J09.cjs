const fs=require('fs'),assert=require('assert'),vm=require('vm');
const html=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8');
for(const script of html.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g))new vm.Script(script[1]);
const c={activeTab:'map',S:{start:3622,end:8123},regionView8:{z:{frames:3029,rate:1000,trimA:0,trimB:.67,ready:true}},sec:x=>x,set:(k,v)=>c[k]=v,$:k=>c[k]??={}};
vm.runInNewContext(html.slice(html.indexOf('function regionTimes9'),html.indexOf('function drawAll()')),c);
c.readouts9();assert.equal(c.startRead,0);assert.equal(c.endRead,3029*.67);assert.equal(c.durationRead,c.endRead);assert(!c.sliceExport.disabled);
c.regionView8=null;c.readouts9();assert.equal(c.durationRead,4501);assert(c.fullExport.disabled);
console.log('Editor syntax and selected zone timings passed')
