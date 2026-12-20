const assert=require('node:assert/strict'),fs=require('fs'),s=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8');
for(const m of s.matchAll(/<script>([\s\S]*?)<\/script>/g))new Function(m[1]);
const document={documentElement:{dataset:{}}},regionData8=[],readouts9=()=>{},regionView8={z:{}};
let captions=[],g={measureText:t=>({width:t.length*10}),fillRect(){},fillText(t,x,y){if(t)captions.push([x,x+this.measureText(t).width,y])}};
const c={width:1152,height:225,getContext:()=>g},$=id=>id==='regWave8'?c:null;
const paint=new Function('document','regionData8','readouts9','regionView8','$',s.slice(s.indexOf('function paint8(){'),s.indexOf('function installWave8(){'))+';paint8()');
let count=0;
for(const skin of ['ion','alloy'])for(const width of [480,1152,1600])for(let i=0;i<=100;i++)for(const delta of [.001,.095,.4,1]){
 document.documentElement.dataset.skin=skin;c.width=width;
 const a=i/100,b=Math.min(1,a+delta);
 regionView8.z={trimA:a,trimB:b,braceA:.35,braceB:.445};captions=[];
 paint(document,regionData8,readouts9,regionView8,$);
 assert.equal(captions.length,4);
 for(let k of [0,2]){const [l,r]=captions.slice(k,k+2);assert(l[0]>=0&&r[1]<=width&&r[0]-l[1]>=11.99)}
 assert.equal(regionView8.marks[0],a);assert.equal(regionView8.marks[3],b);count++;
}
const S={sliceOn:true,duration:1000,rootNote:60,slices:[{start:0,end:500},{start:500,end:1000}]};
const sync=new Function('S','$','draw',s.slice(s.indexOf('let tgHits='),s.indexOf('function sliceStartMs('))+';let activeTab;return (tab,h)=>{activeTab=tab;syncSliceHits(h);return tgHits}')(S,$,()=>{});
assert.equal(sync('slice',[60,.1,61,.7]).size,2);
assert.equal(sync('slice',[-1,.5]).get(1),500);
assert.equal(sync('map',[60,.2]).size,0);
assert.equal(sync('slice',[]).size,0);
console.log(count,'marker layouts and slice feedback passed');
