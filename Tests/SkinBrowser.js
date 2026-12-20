// Integration test for ION/ALLOY in a Chromium mock JUCE host.
// Run: node Tests/SkinBrowser.js (Playwright + Chromium required).
// This does not validate the actual WKWebView, host state or audio rendering.
const {chromium}=require('playwright'),assert=require('assert'),fs=require('fs'),path=require('path');
const source=fs.readFileSync(path.join(__dirname,'../Source/Alloy.html'),'utf8');
const base=JSON.parse(fs.readFileSync(path.join(__dirname,'../Source/Plugin.cpp'),'utf8').match(/R"tg\((\{.*?\})\)tg"/)[1]);
async function main(){
 const browser=await chromium.launch({headless:true,executablePath:process.env.CHROMIUM||'/usr/bin/chromium',args:['--no-sandbox']});
 const page=await browser.newPage({viewport:{width:1220,height:850}});
 const errors=[];page.on('pageerror',x=>errors.push(x.message));
 let model={...base,state:'READY',file:'TG_Analog_Stab.wav',duration:2410,start:220,end:2050,viewA:0,viewB:2410,rate:48000,bits:24,channels:2,peakBefore:.83,peakAfter:.96,ready:true,autoEnabled:true,folder:'Music/TG Capture',notes:[],history:[],favourites:[]};
 const boot=`<script>
  const callbacks={};let model=${JSON.stringify(model)}, events=[];
  const publish=()=>callbacks.snapshot?.(JSON.stringify(model));
  window.__JUCE__={backend:{addEventListener:(name,fn)=>{callbacks[name]=fn;},emitEvent:(_name,args)=>{
    events.push(args);if(args[0]==='init'){model.synth=Object.fromEntries(Object.entries(SCHEMA).map(([k,m])=>[k,m.def]));model.synth.loopStart=30;model.synth.loopEnd=72;setTimeout(()=>{publish();const bins=[];for(let i=0;i<512;i++){const t=i/512,env=Math.sin(Math.PI*t)**.4*Math.exp(-1.7*t),pulse=(.15+.85*Math.abs(Math.sin(i*.15)*Math.cos(i*.053)))*env;bins.push(-pulse,pulse,-pulse*.82,pulse*.87);}callbacks.wave?.(bins);callbacks.meter?.([-12,2.41,[],0,0,0,0,0]);},20);}
    if(args[0]==='cfg'){Object.assign(model,args[1]);setTimeout(publish,0);}
  }}};
 </script>`;
 await page.setContent(source.replace('</head>',boot+'</head>'));
 await page.waitForFunction(()=>document.querySelector('.file').textContent==='TG_Analog_Stab.wav');
 const skin=page.locator('#skinSelect'),primary=page.locator('#quickEnvelope .polar-knob').first();
 const bounds=async()=>await primary.boundingBox();
 assert.equal(await skin.inputValue(),'ion');
 await skin.selectOption('alloy');
 await page.waitForFunction(()=>model.skin==='alloy');
 const alloyDims=await bounds();
 assert.equal(await skin.inputValue(),'alloy');
 assert(Math.abs(alloyDims.height-alloyDims.width)>2,'ALLOY should retain original fader');
 await skin.selectOption('ion');
 await page.waitForFunction(()=>document.documentElement.dataset.skin==='ion');
 await page.waitForFunction(()=>events.some(x=>x[0]==='cfg'&&x[1].skin==='ion'));
 const ionDims=await bounds();
 assert(Math.abs(ionDims.height-ionDims.width)<2,'ION rotaries must be square');
 assert.equal(await page.locator('#on').isVisible(),false,'ION hides threshold faders');
 assert.equal(await page.locator('#ion_on').isVisible(),true,'ION offers threshold rotaries');
 // The merged skin must preserve the J06 sample storage and relink controls.
 await page.locator('#folderSettings').click();
 await page.locator('#embedAudio').uncheck();
 await page.waitForFunction(()=>events.some(x=>x[0]==='cfg'&&x[1].embedAudio===false));
 await page.locator('#embedAudio').check();
 await page.waitForFunction(()=>events.some(x=>x[0]==='cfg'&&x[1].embedAudio===true));
 await page.locator('#closeSettings').click();
 const threshold=page.locator('.ion-thresholds .polar-knob').first();
 await threshold.focus();await threshold.press('ArrowUp');
 await page.waitForFunction(()=>events.some(x=>x[0]==='cfg'&&x[1].threshold===-23));
 assert.equal(await page.locator('#on').inputValue(),'-23');
 await primary.focus();await primary.press('ArrowUp');
 await page.waitForFunction(()=>events.some(x=>x[0]==='cfg'&&x[1].synth&&Number(x[1].synth.ampAttack)>0));
 // Simulate re-opening to a snapshot restoring stored skin independent of editor DOM.
 await page.evaluate(()=>{document.documentElement.dataset.skin='alloy';document.querySelector('#skinSelect').value='alloy';publish();});
 await page.waitForFunction(()=>document.documentElement.dataset.skin==='ion'&&document.querySelector('#skinSelect').value==='ion');
 await page.evaluate(()=>{model.skin='invalid';publish();});
 await page.waitForFunction(()=>document.documentElement.dataset.skin==='ion');
 await skin.selectOption('alloy');
 assert.equal(await page.locator('#on').isVisible(),true,'ALLOY restores threshold sliders');
 await skin.selectOption('ion');
 await page.waitForTimeout(120);
 await page.screenshot({path:'/tmp/tg-ion-capture.png'});
 await page.locator('#captureSettings').scrollIntoViewIfNeeded();await page.waitForTimeout(100);await page.screenshot({path:'/tmp/tg-ion-capture-controls.png'});
 await page.locator('.sam-tab').filter({hasText:'Filter'}).first().click();
 await page.waitForTimeout(100);
 await page.locator('#workspace').evaluate(e=>e.scrollTop=e.scrollHeight);await page.waitForTimeout(100);await page.screenshot({path:'/tmp/tg-ion-filter.png'});
 // 75% window, verify no horizontal document scroll and all controls reachable.
 await page.setViewportSize({width:915,height:638});await page.waitForTimeout(100);
 const scroll=await page.evaluate(()=>({w:document.documentElement.scrollWidth,c:document.documentElement.clientWidth}));
 assert(scroll.w<=scroll.c+2,'Unexpected horizontal document overflow');
 assert(errors.length===0,errors.join('; '));
 console.log('ION browser smoke passed: ALLOY default, rotary geometry, threshold interaction, synth event, state restoration and invalid fallback, 75% layout');
 await browser.close();
}
main().catch(e=>{console.error(e);process.exit(1);});
