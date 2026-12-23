// J13 in the real AU on macOS, driven inside the page by MacJ13.mm. EditorHost can run it on Linux as well.
// Every line it logs starts with PASS or FAIL. One failure does not stop the rest.
(async()=>{
 let id=0,failed=0;const waiting={};window.hostAnswer=(n,x)=>{waiting[n]?.(x);delete waiting[n]};
 const host=(cmd,x={})=>new Promise(done=>{const n=++id;waiting[n]=done;window.hostAsk={cmd,id:n+'',part:0,...x}}),pause=ms=>new Promise(r=>setTimeout(r,ms));
 const check=async(ok,text)=>{if(!ok)failed++;await host('log',{text:(ok?'PASS ':'FAIL ')+text});return ok};
 const until=async(f,text,ms=20000)=>{const end=Date.now()+ms;while(!await f()){if(Date.now()>end){await check(false,'timed out: '+text+' | '+S.status);throw Error(text)}await pause(60)}};
 const q=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)],visible=e=>!!e&&e.getClientRects().length>0;
 const click=async(text,root='#chord13')=>{const b=typeof text==='string'?all(root+' button').find(b=>visible(b)&&b.textContent.includes(text)):text;if(!b||b.disabled){await check(false,'button '+text);throw Error('button '+text)}b.click();await pause(120)};
 const view=name=>click(q('#chord13 [data-k=v'+name+']')),field=label=>all('#chord13 label.c13f').find(l=>visible(l)&&l.firstChild.textContent===label)?.querySelector('input,select');
 const type=async(e,v)=>{e.value=v;(e.oninput||e.onchange)?.call(e);if(e.oninput&&e.onchange)e.onchange();await pause(160)},cell=(row,col)=>q('#chord13 tr[data-row="'+row+'"]').children[col].firstElementChild;
 const plan=()=>chords13.plan,info=x=>host('info',x),dialog=async text=>{const b=all('dialog.modal8[open] button').find(b=>b.textContent===text);if(!visible(b)){await check(false,'dialog '+text);throw Error(text)}b.click();await pause(200)};
 const problems=()=>{
  const panel=q('#chord13'),section=panel.parentElement,frame=section.getBoundingClientRect(),bad=[],keys=q('#c13keys');
  if(section.scrollHeight>section.clientHeight+1)bad.push('the panel scrolls');for(const e of [q('#c13view'),...q('#c13view').children])if(e.scrollHeight>e.clientHeight+1)bad.push('the view is cut off by '+(e.scrollHeight-e.clientHeight));
  const items=[...panel.querySelectorAll('button,input,select,canvas,h4,p,th,td.c13n,#c13msg,#c13sum')].filter(e=>visible(e)&&e.getBoundingClientRect().width>0),label=e=>(e.id||e.dataset.k||e.textContent||e.tagName).slice(0,30);
  for(const e of items){const r=e.getBoundingClientRect();if(r.left<frame.left-1||r.right>frame.right+1||r.top<frame.top-1||r.bottom>frame.bottom+1)bad.push(label(e)+' leaves the panel');if(['BUTTON','TH','H4'].includes(e.tagName)&&e.scrollWidth>e.clientWidth+1&&!e.closest('.c13lib,.c13cards'))bad.push(label(e)+' is cut short')}
  for(let i=0;i<items.length;i++)for(let j=i+1;j<items.length;j++){const a=items[i],z=items[j];if(a.contains(z)||z.contains(a)||keys.contains(a)&&keys.contains(z))continue;const x=a.getBoundingClientRect(),y=z.getBoundingClientRect();if(Math.min(x.right,y.right)-Math.max(x.left,y.left)>1&&Math.min(x.bottom,y.bottom)-Math.max(x.top,y.top)>1)bad.push(label(a)+' overlaps '+label(z))}
  return [...new Set([...bad,...window.editorErrors])]
 };
 const wavs=[];
 try{
  await until(()=>q('#bootStatus').textContent==='Engine ready','engine');groupChoice.capture=3;showTab('capture');await pause(400);
  await check(chords13.state.mode==='notes'&&visible(q('#aTest')),'Notes is the default');await click('Chords','#c13mode');await pause(400);
  await check(plan().ok&&plan().takes===36&&plan().seconds===234&&plan().keys.map(k=>k.trigger).join()==='48,49,50,51,52,53,54,55,56,57,58,59','Bristol Mist: 12 keys, 36 takes, 234 s');
  await view('library');await check(all('#c13view span').some(x=>x.textContent==='514 found'),'500 library progressions and 14 sketches');

  // MIDI through the system, to a simulated synth whose sound comes back on the AU input.
  const port=$('aPort'),synth=[...port.options].find(o=>/J13 Test Synth|^synth$/i.test(o.text));
  if(await check(synth,'the MIDI port list shows the test synth: '+[...port.options].map(o=>o.text).join(', '))){
   port.value=synth.value;port.dispatchEvent(new Event('change',{bubbles:true}));await view('rows');await info({clear:true});await click('▶ Chord');await until(async()=>(await info()).sounding===5,'five notes sounding');
   await check((await info()).notes.join()==='62,65,69,72,76','preview sends the exact chord, in order');await click('Stop');await until(async()=>!(await info()).sounding,'all notes released');await check(true,'stop releases every note');
   await view('source');await click('▶ Chord');await until(()=>S.autoBusy,'a preview');await until(()=>!S.autoBusy,'it ends');await pause(400);await check(!['aPort','aChannel','aNorm','aTrim','aLoop'].some(x=>$(x).disabled),'the Source controls work again after a preview');const looped=$('aLoop').checked;$('aLoop').click();await check($('aLoop').checked!==looped,'Auto loop switches');$('aLoop').click();await view('rows');
   for(let i=0;i<4;i++){await type(cell(i,6),.5);await type(cell(i,7),.2)}await view('keys');await type(field('Gap s'),.1);await type(field('Passes'),1);await pause(300);await info({clear:true});
   await check(plan().ok&&plan().takes===12,'short bank: 12 takes');await click('Sample all');await until(()=>S.chordRun?.mode==='recording','recording');await until(()=>S.chordRun?.mode!=='recording'||S.zones.length===12,'bank',60000);
   for(let tries=0;S.chordRun?.mode==='paused'&&tries<6;tries++){await host('log',{text:'NOTE paused and retried: '+S.status});await click('Retry');await until(()=>S.chordRun?.mode!=='recording'||S.zones.length===12,'bank after retry',60000)}
   await until(()=>S.zones.length===12,'finished bank',5000);const m=await info();await check(S.zones.filter((z,i)=>i%3===0).map(z=>z.root).join()==='48,49,50,51','finished bank: 12 zones on C2 to D#2');await check(m.notes.length>=51&&m.sounding===0,'note-ons sent: '+m.notes.length+', none left sounding');
   await pause(500);await host('shot',{name:'j13-finished-bank'});
   for(const n of [48,51]){await host('peak');await host('play',{note:n,on:true});await pause(350);const on=(await host('peak')).peak;await host('play',{note:n,on:false});await pause(1500);await host('peak');await pause(300);const off=(await host('peak')).peak;if(on!==undefined)await check(on>.002&&off<.0002,'key '+n+' plays the recorded chord and stops on note-off: '+on.toFixed(4)+' then '+off.toFixed(6))}
   // Cancelling a replacement keeps the loaded bank.
   q('.sam-tab[data-tab=capture]').click();await pause(200);await dialog('Keep it & capture chords');await pause(500);await check(S.zones.length===12&&chords13.state.mode==='chords','the bank stays loaded in Capture');
   await info({clear:true});await click('Sample all');await dialog('Sample and replace');await until(()=>S.chordRun?.take>=1||S.chordRun?.mode==='paused','second run');await click('Cancel');await until(()=>!S.autoBusy,'cancelled');await pause(400);await check(S.zones.length===12&&(await info()).sounding===0,'cancel keeps the old bank and releases every note');
   // The standard Notes sampler through the same route.
   await click('Notes','#c13mode');await dialog('Discard & continue');await pause(800);
   await check(visible(q('#aTest'))&&!S.zones.length,'back to the Notes sampler');for(const [k,v] of [['aLow',48],['aHigh',60],['aStep',12],['aHold',.5],['aTail',.2],['aGap',.1],['aPort',synth.value]]){const e=$(k);e.value=v;for(const t of ['input','change'])e.dispatchEvent(new Event(t,{bubbles:true}))}
   const box=all('.vel13').find(visible),number=async(i,v)=>{i.dispatchEvent(new MouseEvent('dblclick',{bubbles:true,cancelable:true}));i.value=v;i.dispatchEvent(new KeyboardEvent('keydown',{key:'Enter',bubbles:true}));await pause(60)};box.querySelector('select').value=2;box.querySelector('select').onchange();await number(box.querySelectorAll('input')[1],120);await number(box.querySelectorAll('input')[0],60);await check([...box.querySelectorAll('input')].map(x=>x.value).join()==='60,120','two velocity layers typed into their dials');
   await info({clear:true});await click('Start sampling','#aActions');await until(()=>S.zones.length===4&&!S.autoBusy,'Notes bank',30000);
   const n=await info();await check(S.zones.map(z=>z.root).join()==='48,48,60,60'&&n.notes.join()==='48,48,60,60'&&!n.sounding,'Notes sampler: 4 zones, notes '+n.notes.join());
  }
 }catch(e){await check(false,'stopped early: '+e)}
 // The RC2 decisions, and the Live route through the real script.

 try{
  const jump=async t=>{q('.sam-tab[data-tab='+t+']').click();await pause(300)},box=()=>q('dialog.modal8[open]');
  await check(q('.build13').textContent==='J13 RC2'&&visible(q('.build13')),'the header shows J13 RC2');
  if(S.instrumentMode==='map'&&S.zones.length){await jump('capture');await check(!!box(),'leaving a loaded instrument still asks');await dialog('Discard & continue');await until(()=>!S.zones.length,'cleared')}
  await jump('playback');await check(!box()&&activeTab==='playback','nothing loaded: Playback opens without a question');await jump('capture');await check(!box()&&activeTab==='capture','and so does Capture');
  groupChoice.capture=3;showSubgroups('capture');if(chords13.state.mode!=='notes')await click('Notes','#c13mode');await pause(300);
  if(!$('aLoop').checked)$('aLoop').click();send('synth','triggerMode','one');await until(()=>visible(q('.gateNote13[data-loop=auto]')),'One-shot explains itself');await check($('aLoop').checked,'One-shot: Auto loop stays on, with "'+q('.gateNote13[data-loop=auto]').textContent+'"');send('synth','triggerMode','gate');await until(()=>!visible(q('.gateNote13[data-loop=auto]')),'gone in Gate');

  // Native menus: one real click opens one, and the next real click works.
  const real=async e=>{const r=e.getBoundingClientRect();return host('mouse',{x:(r.left+r.width/2)/innerWidth,y:(r.top+r.height/2)/innerHeight})};
  const was=$('aTrim').checked,probe=await real($('aTrim'));
  if(probe.menus===undefined)await host('log',{text:'SKIP native menus: this host has no Mac mouse'});
  else if(await check($('aTrim').checked!==was,'a real click reaches a checkbox')){
   await real($('aTrim'));for(const e of [$('aNorm'),$('aLow'),$('aPort'),q('.vel13 select'),$('skinSelect')]){const n=(await real(e)).menus;await check(n===1,'one click opens the menu '+(e.id||'velocity layers')+': '+n)}
   const t=$('aTrim').checked;await real($('aTrim'));await check($('aTrim').checked!==t,'the first click after a menu works');await real($('aTrim'));await check(!hand13.busy,'nothing is held any more')
  }

  const line=()=>all('.routeStatus11').find(visible)?.textContent||'',row=()=>all('.route11').find(visible),sel=n=>row().querySelectorAll('select')[n],track=async n=>(await info()).live?.tracks?.[n]?.join(),on=async n=>until(async()=>line()==='Connected • '+n&&(await track(n))==='TG Capture J12,1-TG Capture,0','connected to '+n+' ('+line()+')'),free=async n=>until(async()=>(await track(n))==='All Ins,Main,1',n+' has its own routing back');
  const tone=async text=>{await info({clear:true});$('aTest').click();await until(async()=>(await info()).notes.length===1,text);await until(async()=>!(await info()).sounding&&!S.autoBusy,'and stops');await check(true,text)};
  await host('liveStart');if(sel(0).value!=='1'){sel(0).value='1';sel(0).onchange()}await until(()=>[...sel(1).options].some(o=>o.text==='Keys'),'the Live tracks');sel(1).value=[...sel(1).options].findIndex(o=>o.text==='Keys');sel(1).onchange();await on('Keys');await check($('aPort').value==='@live11','Live instrument connected');await tone('a test note reaches the Live port');
  for(const t of ['mod','env']){await jump(t);await free('Keys');await jump('capture');await on('Keys')}await check(true,'leaving Capture restores the track, returning connects again');await tone('and it plays');
  for(const [k,v] of [['aLow',48],['aHigh',48],['aHold',.5],['aTail',.2],['aGap',.1]]){$(k).value=v;$(k).dispatchEvent(new Event('change',{bubbles:true}))}const layers=setup13.levels().length;
  await info({clear:true});await click('Start sampling','#aActions');await until(()=>S.zones.length===layers&&!S.autoBusy,'sampling through Live',30000);await check(S.zones.every(z=>z.localLoop===1),'sampled through Live: '+layers+' layers, all looped');await free('Keys');await check(!(await info()).sounding,'routing restored after the run, no stuck notes');
  await pause(400);await jump('capture');if(box())await dialog('Discard & continue');groupChoice.capture=3;showSubgroups('capture');await on('Keys');
  await host('live',{do:{op:'input',name:'Keys',to:'All Ins'}});await until(()=>/changed in Live/.test(line()),'a change by hand is noticed');await jump('mod');await jump('capture');await pause(1500);await check((await track('Keys')).startsWith('All Ins'),'and kept after leaving and returning: '+line());await tone('the next note connects again');
  await host('live',{do:{op:'rename',name:'Keys',to:'Pianos'}});await until(()=>/^Not connected/.test(line()),'a missing track is reported');await info({clear:true});$('aTest').click();await pause(700);await check(!(await info()).notes.length,'nothing is sent to a missing track: '+line());
  sel(0).value='0';sel(0).onchange();const hard=[...$('aPort').options].find(o=>/J13 Test Synth|^synth$/i.test(o.text));$('aPort').value=hard.value;$('aPort').dispatchEvent(new Event('change',{bubbles:true}));await tone('hardware still works on its own');await host('live',{do:{op:'quit'}});await pause(300);
 }catch(e){await check(false,'Live and RC2 checks stopped early: '+e)}
 // Appearance, whatever happened above. Every chord view, both skins, three window sizes.
 try{
  if(!S.autoBusy){if(S.zones.length||S.slices.length)openChords13();else{showTab('capture');if(chords13.state.mode!=='chords')await click('Chords','#c13mode')}}await pause(500);
  for(const skin of ['ion','alloy']){const s=$('skinSelect');s.value=skin;s.dispatchEvent(new Event('change',{bubbles:true}));await until(()=>S.skin===skin,'skin');
   for(const percent of [100,75,125]){send('uiscale',percent);await pause(200);await host('scale',{percent});await until(()=>Math.abs(innerWidth-12.2*percent)<6,'window '+percent+'%, now '+innerWidth+' wide',5000).catch(()=>{});await pause(400);const bad=[];
    for(const v of ['rows','library','make','vary','learn','keys','source']){await view(v);await pause(300);bad.push(...problems().map(x=>v+': '+x));if(percent===100)await host('shot',{name:'j13-'+skin+'-'+v})}
    await check(!bad.length,'layout '+skin+' '+percent+'%'+(bad.length?': '+bad.slice(0,8).join(' | '):': 7 views'))}
   send('uiscale',100);await pause(200);await host('scale',{percent:100});await pause(400)}
 }catch(e){await check(false,'appearance stopped early: '+e)}
 await host('exit',{text:'J13 page checks finished, '+failed+' failed',code:failed?1:0})
})()
