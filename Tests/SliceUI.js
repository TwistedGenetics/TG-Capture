// Regression for J06: native slices use start/end milliseconds, while legacy
// waveform snapshots had a = frame. Also verify pads in the generation group.
const assert=require('assert'),fs=require('fs'),vm=require('vm'),path=require('path');
const src=fs.readFileSync(path.join(__dirname,'../Source/Alloy.html'),'utf8');
const actions=fs.readFileSync(path.join(__dirname,'../Source/Actions.h'),'utf8');
const sliceFunctions=src.slice(src.indexOf('function sliceStartMs('),src.indexOf('function draw(c,mini)'));
const samSync=src.slice(src.indexOf('function samSync(){'),src.indexOf("if($('samTabs'))samBuild();"));
const node=()=>({dataset:{},children:[],replaceChildren(...children){this.children=children;}});
const nodes={slicePads:node(),slicePadsQuick:node(),sliceCountStatus:{},zoneCountStatus:{}};
const events=[];
const S={synth:{},slices:[{start:0,end:250},{start:250,end:500},{start:500,end:1000}],sliceSelected:1,rootNote:60,sliceOn:true,zones:[]};
const env={S,$:id=>nodes[id],set:(id,text)=>{if(nodes[id])nodes[id].textContent=text;},fields:new Map(),document:{querySelectorAll:()=>[],querySelector:()=>null},vset:()=>{},drawRoll:()=>{},drawAmp:()=>{},btn:(text,click,cls)=>({text,click,cls}),send:(...args)=>events.push(args)};
vm.createContext(env);vm.runInContext(src.match(/function note8.*\n/)[0]+sliceFunctions+'\n'+samSync,env);
const marks=vm.runInContext('sliceMarkerPositions(S.slices,48000,0,1000,30,1030)',env);
assert.equal(JSON.stringify(marks.map(m=>m.x)),JSON.stringify([30,280,530]));
const zoom=vm.runInContext('sliceMarkerPositions(S.slices,48000,200,600,0,400)',env);
assert.equal(JSON.stringify(zoom.map(m=>m.x)),JSON.stringify([50,300]));
assert.equal(vm.runInContext('sliceStartMs({a:24000},48000)',env),500);
assert.equal(vm.runInContext('sliceStartMs({start:125,a:24000},48000)',env),125);
vm.runInContext('samSync()',env);
assert.equal(nodes.slicePads.children.length,3);assert.equal(nodes.slicePadsQuick.children.length,3);
assert.equal(nodes.slicePadsQuick.children[1].text,'02 · C♯3');assert.equal(nodes.slicePadsQuick.children[1].cls,'active');
nodes.slicePadsQuick.children[1].click();assert.deepEqual(events.at(-1),['sliceselect',1]);
assert(nodes.sliceCountStatus.textContent.includes('3 slices · Slice mode ON'));
S.slices=[];S.sliceOn=false;vm.runInContext('samSync()',env);assert.equal(nodes.slicePadsQuick.children.length,0);
assert(src.includes("g.append(quickPads,btn('Preview selected'"));
assert(src.includes("sliceMarkerPositions(movingCut?.next?.slices||S.slices,S.rate,v0,v1,l,r)"));
assert(actions.includes('set("sliceOn",!list.isEmpty());set("zoneOn",false)'));
console.log('Slice UI regression checks passed: native/legacy marker schema, zoom, visible pads, selection, mode feedback');

const layout=src.slice(src.indexOf('function markerLayout('),src.indexOf('\n}',src.indexOf('function markerLayout('))+2);
vm.runInContext(layout,env);env.activeTab='slice';
assert.equal(env.markerLayout({},false,null).flags.length,0);
assert.equal(env.markerLayout({},false,null).loopVisible,false);
assert.equal(env.note8(60),'C3');assert.equal(env.note8(75),'D♯4');
