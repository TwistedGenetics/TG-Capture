const fs=require('fs'),vm=require('vm'),assert=require('assert');
const s=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8');
for(const [,body] of s.matchAll(/<script[^>]*>([\s\S]*?)<\/script>/g)) new vm.Script(body);
const ctx={};vm.createContext(ctx);
vm.runInContext(s.slice(s.indexOf('function boundaryEdit('),s.indexOf('let keyBase=')),ctx);
for(let hz of [44100,48000,96000]){
 const op=(l,k,i,t)=>ctx.boundaryEdit(l,k,i,t,hz,hz);
 const first=op([],'add',0,hz/2);assert.equal(first.slices.length,2);
 const second=op(first.slices,'move',1,42);assert.equal(second.slices[1].a,42);assert.equal(second.slices[0].end,second.slices[1].start);
 assert.equal(first.slices[1].a,hz/2);assert.equal(op(second.slices,'remove',1,0).slices[0].end,1000);
 assert.equal(op(first.slices,'move',1,-1).slices[1].a,4);assert.equal(op(first.slices,'add',0,1),null);
 assert.equal(op(first.slices,'remove',0,0),null);
}
const zones=Array.from({length:3},()=>({low:40,high:50}));
assert(ctx.validLayers(zones));assert(!ctx.validLayers([...zones,{low:50,high:65}]));assert(ctx.validLayers([...zones,{low:51,high:65}]));
console.log('J07 scripts, manual boundaries and overlap limits passed');
