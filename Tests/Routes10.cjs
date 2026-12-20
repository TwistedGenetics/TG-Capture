const vm=require('vm'),assert=require('assert'),fs=require('fs');
const html=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8');
const src=html.slice(html.indexOf('let liveInfo10='),html.indexOf("drawAll();post('init');"));
const elements={},log=[],selects=[];
function obj(tag){const e={value:'',dataset:{},parentElement:{},children:[],onclick(){},add(v){this.options??=[];this.options.push(v)},append(...v){this.children.push(...v)},prepend(){},closest(){return this},querySelector(){},replaceChildren(...v){this.options=v}};if(tag==='select')selects.push(e);return e}
const $=id=>elements[id]??=obj();
$('aActions').firstElementChild=obj();$('aTitle').value='Instrument';
const S={state:'IDLE'},context={window:{},$,S,el:obj,btn:(text,onclick)=>({text,onclick}),Option:function(text,value){return {text,value}},setTimeout(){},post:(...v)=>log.push(v),send:(...v)=>log.push(v),bus:{addEventListener:(k,f)=>context.update=f}};
vm.runInNewContext(src,context);
const info={one:true,rev:1,audio:['Choose','Keys','FX'],midi:['Audio only','Keys'],taps:['Default'],a:0,m:0,t:0,message:'Ready'};
context.update(info);
const [mode,m,a,t,normal,returnTrack]=selects;
assert.equal(mode.value,1);m.value=1;m.onchange();assert.equal(a.value,1);assert.equal(log.at(-1)[1].m,1);assert.ok(m.disabled);
context.update({...info,rev:2,a:1,m:1,direct:true,message:'Keys → Track In • Audio • Keys'});
assert.equal($('aPort').value,'@live11');assert.equal($('aTitle').value,'Keys');assert.deepEqual(log.at(-1),['inputtype',0]);assert(!m.disabled);
mode.value='0';mode.onchange();$('aPort').value='peak';returnTrack.value=2;returnTrack.onchange();
assert.equal(log.at(-1)[1].m,0);context.update({...info,rev:3,a:2,message:'Audio • FX'});assert.equal($('aPort').value,'peak');
mode.value='1';mode.onchange();mode.value='0';mode.onchange();assert.equal($('aPort').value,'peak');
const count=log.length;S.autoBusy=true;returnTrack.onchange();assert.equal(log.length,count);
context.update(null);assert.equal($('aPort').value,'peak');
console.log('Inline Live sequencing, return matching, external hardware, busy and disconnect passed')
