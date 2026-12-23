const fs=require('fs'),vm=require('vm'),assert=require('assert');
const lines=fs.readFileSync(__dirname+'/CheckView.h','utf8').split('\n').filter(x=>x.includes('navigate8(')&&x.includes('querySelectorAll(\'dialog.modal8'));
assert.equal(lines.length,3);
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
assert.deepEqual(calls,['Cancel','Discard & continue','Discard & continue']);
// With nothing loaded the Mac test insists that no question appears.
assert.equal(fs.readFileSync(__dirname+'/CheckView.h','utf8').split('FAIL unnecessary question').length,2);
console.log('Three editor actions require the visible warning and named button, and an empty one must not ask');
