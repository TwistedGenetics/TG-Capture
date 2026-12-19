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
// Regression: J07 drew before activeTab existed, aborting the entire first script.
assert(s.indexOf("let activeTab=")<s.indexOf('function draw(c,mini)'));
assert(!s.includes('bind();drawAll();'));
assert(s.indexOf('arrangeStudio();')<s.indexOf("drawAll();post('init')"));
const boot={};vm.createContext(boot);
const state=fs.readFileSync(__dirname+'/CheckView.h','utf8');
for(const [,code] of state.matchAll(/R"JS\(([\s\S]*?)\)JS"/g))new vm.Script(code);
const wav=Buffer.alloc(96044);wav.write('RIFF');wav.write('WAVE',8);
const chunks=[],nodes={};
const env={send:(...a)=>chunks.push(a),set:()=>{},btoa:s=>Buffer.from(s,'binary').toString('base64'),setTimeout};
vm.createContext(env);
vm.runInContext(s.slice(s.indexOf('let dropInFlight='),s.indexOf("for(const id of ['wave','stripWave'])if($(id)){const w=")),env);
(async()=>{
for(const note of [-1,48]){
 chunks.length=0;
 await env.dropWav({preventDefault(){},dataTransfer:{files:[{name:'test.wav',size:wav.length,arrayBuffer:()=>wav}],getData:()=> 'file:///placeholder.wav'}},note);
 assert.equal(chunks[0][0],'dropbegin');assert.equal(chunks.at(-1)[0],'dropend');assert.equal(chunks.at(-1)[2],note);
 assert(Buffer.concat(chunks.slice(1,-1).map(a=>Buffer.from(a[3],'base64'))).equals(wav));
}
console.log('J07b startup sequence and WAV byte transfer passed');
})().catch(e=>{console.error(e);process.exitCode=1});

assert(s.indexOf("$('waveResize').after(rail)")>0);
assert(s.indexOf("$('waveResize').after(rail)")<s.indexOf("rail.append("));
