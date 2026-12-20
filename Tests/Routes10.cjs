const vm=require('vm'),assert=require('assert'),fs=require('fs');
const html=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8');
const src=html.slice(html.indexOf('let liveInfo10='),html.indexOf("drawAll();post('init');"));
const elements={},buttons={},log=[];
function obj(){return {add(){},dataset:{},classList:{add(){}},prepend(){},append(){},closest(){return this},showModal(){this.open=true},replaceChildren(...items){this.options=items}}}
const $=id=>elements[id]??=obj();
const S={state:'IDLE',midiPorts:[{name:'Peak',id:'peak'},{name:'IAC Driver TG Capture',id:'iac'}]};
const context={window:{},$,S,el:obj,document:{body:obj(),querySelectorAll:()=>[]},btn:(s,f)=>buttons[s]??={...obj(),click:f},Option:function(name){this.text=name},set(){},setTimeout(){},post:(...args)=>log.push(args),send:(...args)=>log.push(args),bus:{addEventListener:(k,fn)=>context.update=fn}};
vm.runInNewContext(src,context);
const info={one:true,rev:1,audio:['Choose','Synth','FX Bus'],midi:['Audio only','Synth'],taps:['Default'],a:0,m:0,t:0,message:'Ready'};
context.update(info);buttons['Live routing…'].click();
$('aPort').value='peak';$('liveAudio10').value=2;buttons.Apply.click();
assert.equal(log[0][1].m,0);context.update({...info,rev:2,a:2,message:'Audio • FX Bus'});assert.equal($('aPort').value,'peak');
const m=$('liveMidi10');m.value=1;m.onchange();assert.equal($('liveAudio10').value,1);
buttons.Apply.click();context.update({...info,rev:3,m:1,a:1,direct:true,message:'Synth → Track In • Audio • Synth'});
assert.equal($('aPort').value,'@live11');assert.deepEqual(log.at(-1),['inputtype',0]);
const count=log.length;S.autoBusy=true;buttons.Apply.click();assert.equal(log.length,count);
S.autoBusy=false;S.midiPorts.pop();buttons.Apply.click();assert.equal(log.length,count+1);
console.log('Direct MIDI retained, FX return, Live auto-match, no IAC and busy guards passed')
