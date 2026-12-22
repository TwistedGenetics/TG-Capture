const fs=require('fs'),vm=require('vm'),assert=require('assert');
const lines=fs.readFileSync(__dirname+'/CheckView.h','utf8').split('\n').filter(x=>x.includes('navigate8(')&&x.includes('modal8'));
assert.equal(lines.length,4);
const calls=[];
const ctx={S:{zones:[1],slices:[1,2,3,4]},activeTab:'map',navigate8:()=>{},document:{querySelectorAll(selector){
 assert.equal(selector,'dialog.modal8[open]:not(#liveRoutes10) button');
 return ['Cancel','Save Instrument…','Discard & continue'].map(textContent=>({textContent,offsetWidth:80,click:()=>calls.push(textContent)}))
}}};
for(const line of lines){
 const expr=line.split('@"')[1].split('"))')[0];
 assert.match(vm.runInNewContext(expr,ctx),/^PASS/);
 assert.match(vm.runInNewContext(expr,{...ctx,document:{querySelectorAll:()=>[]}}),/^FAIL no visible/);
}
assert.deepEqual(calls,['Cancel','Discard & continue','Discard & continue','Discard & continue']);
console.log('All four editor actions require the visible warning and named button');
