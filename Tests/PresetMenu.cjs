const assert=require('node:assert/strict'),fs=require('fs')
const source=fs.readFileSync(__dirname+'/../Source/Alloy.html','utf8')
const handlers={},events=[],S={factoryPresets:['Clean','Jungle'],presetNames:['My kit'],slices:[{}],file:'break.wav'}
const document={addEventListener:(k,f)=>handlers[k]=f,createElement:()=>({
 children:[],append(...args){this.children.push(...args)},replaceChildren(){this.children=[]},
 setAttribute(k,v){this[k]=v},addEventListener(){},focus(){},select(){},contains(){return false}
})}
const setup=source.slice(source.indexOf('function el('),source.indexOf('\n',source.indexOf('function btn(')))
const code=source.slice(source.indexOf('function presetHome('),source.indexOf('function samBuild('))
let confirm
const [root,home]=new Function('document','S','send','modal8','save8',setup+'\n'+code+';return [presetHeader(),presetHome]')(document,S,(...a)=>{if(a[0]!=='presetrefresh')events.push(a)},(t,m,a)=>confirm=a,linked=>events.push(['save',linked]))
const [toggle,panel]=root.children
const [,open,embed,link,,,banks,list,save,form,reset]=panel.children
for(const page of ['capture','playback','slice','map','env','filter','mod','fx']){
 S.editorTab=page;const before=JSON.stringify(S)
 toggle.onclick();assert(!panel.hidden);banks.children[0].onclick();list.children[1].onclick()
 assert.deepEqual(events.pop(),['presetload','factory','Jungle']);assert(panel.hidden)
 toggle.onclick();banks.children[1].onclick();list.children[0].onclick()
 assert.deepEqual(events.pop(),['presetload','user','My kit']);assert.equal(JSON.stringify(S),before)
}
toggle.onclick();save.onclick();form.children[0].value='my kit';form.children[1].onclick()
assert.equal(events.length,0);confirm[1][1]();assert.deepEqual(events.pop(),['presetstore','My kit',true])
embed.onclick();link.onclick();open.onclick();confirm[1][1]();reset.onclick()
assert.deepEqual(events,[['save',false],['save',true],['instrument','open'],['synthreset']])
toggle.onclick();handlers.keydown({key:'Escape',preventDefault(){}});assert(panel.hidden)
toggle.onclick();handlers.pointerdown({});assert(panel.hidden)
assert.deepEqual([{}, {ready:true},{sliceOn:true},{zoneOn:true}].map(home),['capture','playback','slice','map'])
const [folderLabel,folderPath,chooseFolder,restoreFolder]=panel.children.slice(-4)
S.customPresets=true;S.presetMissing=true;S.presetFolder='/Volumes/Studio/Kits';toggle.refresh()
assert.match(folderPath.textContent,/Unavailable.*Studio/);assert(!restoreFolder.hidden)
chooseFolder.onclick();restoreFolder.onclick()
assert.deepEqual(events.slice(-2),[['presetfolder','choose'],['presetfolder','default']])
console.log('Preset menu passed on eight pages')
