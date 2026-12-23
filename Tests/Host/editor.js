// Runs inside the real plug-in editor (see EditorHost.cpp). Uses the page the way a person would.
(async()=>{
 let id=0,checks=window.testChecks||0;const waiting={};
 window.hostAnswer=(n,x)=>{waiting[n]?.(x);delete waiting[n]};
 const host=(cmd,x={})=>new Promise(done=>{const n=++id;waiting[n]=done;window.hostAsk={cmd,id:n+'',part:window.testPart,...x}});
 const pause=ms=>new Promise(r=>setTimeout(r,ms)),log=text=>host('log',{text});
 const fail=async text=>{await host('shot',{name:'FAILED'});await host('exit',{text:'FAILED: '+text+(window.editorErrors.length?' | '+window.editorErrors.join('; '):''),code:1});await new Promise(()=>{})};
 const check=async(ok,text)=>{checks++;if(!ok)await fail(text)};
 const until=async(f,text,ms=20000)=>{const end=Date.now()+ms;while(!await f()){if(Date.now()>end)await fail('timed out: '+text+' | '+(document.querySelector('#c13msg')?.textContent||''));await pause(40)}checks++};
 const q=s=>document.querySelector(s),all=s=>[...document.querySelectorAll(s)],visible=e=>!!e&&e.getClientRects().length>0;
 const button=(text,root='#chord13')=>all(root+' button').find(b=>visible(b)&&b.textContent.includes(text));
 const click=async(text,root)=>{const b=typeof text==='string'?button(text,root):text;await check(b&&!b.disabled,'button '+(text.id||text)+' is there and enabled');b.click();await pause(60)};
 const field=label=>all('#chord13 label.c13f').find(l=>visible(l)&&l.firstChild.textContent===label)?.querySelector('input,select');
 const type=async(e,v)=>{await check(visible(e)&&!e.disabled,'field for '+v);if(e.type==='checkbox')e.checked=v;else e.value=v;(e.oninput||e.onchange)?.call(e);if(e.oninput&&e.onchange)e.onchange();await pause(140)};
 const cell=(row,col)=>q('#chord13 tr[data-row="'+row+'"]').children[col].firstElementChild;
 const view=name=>click(q('#chord13 [data-k=v'+name+']')),settled=()=>pause(260),plan=()=>chords13.plan,state=()=>chords13.state;
 const triggers=()=>plan().keys.map(k=>k.trigger).join(),message=()=>q('#c13msg').textContent,info=x=>host('info',x);
 const dialog=async text=>{const d=q('dialog.modal8[open]');await check(visible(d),'a dialog is open');const b=[...d.querySelectorAll('button')].find(b=>b.textContent===text);await check(visible(b),'dialog button '+text);b.click();await pause(100)};
 const names=()=>state().rows.map(CHORD13.chordName).join(' ');

 // Velocity layers, typed the way a person does it: double-click the number, type, Enter.
 const number=async(i,v,key='Enter')=>{i.dispatchEvent(new MouseEvent('dblclick',{bubbles:true,cancelable:true}));await check(!i.readOnly&&document.activeElement===i,'a double-click opens the number');i.value=v;if(key)i.dispatchEvent(new KeyboardEvent('keydown',{key,bubbles:true}));await pause(60)};
 const layerBox=()=>all('.vel13').find(visible),layerMenu=()=>layerBox().querySelector('select'),dials=()=>[...layerBox().querySelectorAll('input')],shownLayers=()=>dials().map(x=>x.value).join();
 const layers=async(...want)=>{layerMenu().value=want.length;layerMenu().onchange();await pause(60);for(const [i,v] of want.entries())if(+dials()[i].value!==v)await number(dials()[i],v);await check(shownLayers()===want.join(),'velocity layers '+want+': '+shownLayers())};
 const set=async(id,v)=>{const e=$(id);e.value=v;e.dispatchEvent(new Event('change',{bubbles:true}));await pause(30)};
 // Real mouse and keyboard, through the window system.
 const input=async(text,wait=120)=>{await host('input',{do:text});await pause(wait)};
 const point=(e,dx=.5,dy=.5)=>{const r=e.getBoundingClientRect();return Math.round(r.left+r.width*dx)+' '+Math.round(r.top+r.height*dy)};
 const mouse=async(e,wait)=>{await check(visible(e),'a visible target');await input('mousemove '+point(e)+' sleep .03 mousedown 1 sleep .03 mouseup 1',wait)};
 // One click on a menu, then the keyboard. If the first click did not open it, the value stays.
 const choose=async(e,steps=1)=>{const was=e.selectedIndex;await mouse(e,250);await input('key '+Array(Math.abs(steps)).fill(steps>0?'Down':'Up').join(' ')+' Return',250);return e.isConnected?e.selectedIndex-was:NaN};

 // Nothing may overlap, leave the window, be cut short or be too small to read, and nothing may need scrolling.
 async function layout(where){
  await settled();
  const zoom=parseFloat(document.body.style.zoom)||1,panel=q('#chord13'),section=panel.parentElement,frame=section.getBoundingClientRect(),bad=[];
  if(parseFloat(section.style.zoom||1)!==1)bad.push('the panel had to shrink');
  if(section.scrollHeight>section.clientHeight+1||section.scrollWidth>section.clientWidth+1)bad.push('the panel scrolls');
  for(const e of [q('#c13view'),...q('#c13view').children])if(e.scrollHeight>e.clientHeight+1)bad.push('the view is cut off by '+(e.scrollHeight-e.clientHeight));
  if(document.documentElement.scrollWidth>innerWidth+2||document.documentElement.scrollHeight>innerHeight+2)bad.push('the window scrolls');
  const items=[...panel.querySelectorAll('button,input,select,canvas,h4,p,th,td.c13n,#c13msg,#c13sum,#c13learned,#c13learnName')].filter(e=>visible(e)&&e.getBoundingClientRect().width>0);
  const label=e=>(e.id||e.dataset.k||e.textContent||e.tagName).slice(0,30);
  for(const e of items){
   const r=e.getBoundingClientRect(),size=parseFloat(getComputedStyle(e).fontSize);
   if(r.left<frame.left-1||r.right>frame.right+1||r.top<frame.top-1||r.bottom>frame.bottom+1)bad.push(label(e)+' leaves the panel');
   if(e.textContent.trim()&&size<13)bad.push(label(e)+' is '+size+' px');
   if(['BUTTON','TH','H4'].includes(e.tagName)&&e.scrollWidth>e.clientWidth+1&&!e.closest('.c13lib,.c13cards'))bad.push(label(e)+' is cut short');
  }
  const keys=q('#c13keys');
  for(let i=0;i<items.length;i++)for(let j=i+1;j<items.length;j++){
   const a=items[i],z=items[j];if(a.contains(z)||z.contains(a)||(keys.contains(a)&&keys.contains(z)))continue;
   const x=a.getBoundingClientRect(),y=z.getBoundingClientRect();
   if(Math.min(x.right,y.right)-Math.max(x.left,y.left)>1&&Math.min(x.bottom,y.bottom)-Math.max(x.top,y.top)>1)bad.push(label(a)+' overlaps '+label(z));
  }
  const m=q('#c13msg');if(m&&(m.scrollHeight>m.clientHeight+2||m.scrollWidth>m.clientWidth+1))bad.push('the message is cut short: '+m.textContent);
  if(window.editorErrors.length)bad.push(window.editorErrors.join('; '));
  await check(!bad.length,where+': '+[...new Set(bad)].slice(0,6).join(' | '));
 }

 const parts=[async()=>{
  // ---- the Notes sampler is still what you get first
  await until(()=>q('#bootStatus').textContent==='Engine ready','engine');
  await check(state().mode==='notes','Notes is the default');groupChoice.capture=3;showTab('capture');await settled();
  await check(visible(q('#aLow'))&&visible(q('#aTest'))&&!visible(q('#chord13'))&&visible(q('#wave')),'Notes controls and waveform');
  const r=q('#c13mode').getBoundingClientRect();for(const e of all('#auto8 select,#auto8 input,#auto8 button').filter(visible)){const x=e.getBoundingClientRect();await check(x.top>=r.bottom-1||x.right<=r.left,'the switch covers '+(e.id||e.textContent))}
  await host('shot',{name:'01-notes-ion'});
  await click('Chords','#c13mode');await settled();
  await check(!visible(q('#wave'))&&!visible(q('#aLow'))&&visible(q('#chord13')),'Chords replaces the waveform area');
  await check(plan().ok&&triggers()==='48,49,50,51,52,53,54,55,56,57,58,59','Bristol Mist on C2 to B2');
  await check(plan().keys[4].notes.join()==='74,77,81,84,88'&&plan().takes===36&&plan().seconds===234,'golden plan');
  await layout('progression');await host('shot',{name:'02-progression-ion'});

  // ---- editing
  await type(cell(0,1),64);await check(names().startsWith('Em9')&&plan().keys[0].notes.join()==='64,67,71,74,78','root change');
  await click('Undo');await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9','undo');await click('Redo');await check(names().startsWith('Em9'),'redo');await click('Undo');
  await type(cell(1,3),1);await check(state().rows[1].inv===1,'inversion');await type(cell(2,4),0);await check(plan().keys[2].notes.length===5||(await settled(),plan().keys[2].notes.join()==='48,53,57,60,64'),'slash bass');await click('Undo');await click('Undo');
  await click('Duplicate');await check(names()==='Dm9 Bbmaj7 Bbmaj7 Fmaj7 Cadd9'||names()==='Dm9 Dm9 Bbmaj7 Fmaj7 Cadd9'||state().rows.length===5,'duplicate');await click('Remove');await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9','remove');
  await click(cell(3,9));await check(state().rows[3].lock&&cell(3,1).disabled&&cell(3,2).disabled,'lock');
  const last=CHORD13.voicing(state().rows[3]).join();await click('Voice lead');await check(state().rows[1].inv===1&&CHORD13.voicing(state().rows[3]).join()===last,'voice lead leaves the locked chord');await click('Undo');await click('Undo');
  await type(cell(0,7),1);await check(state().rows[0].hold===4&&state().rows[0].tail===1,'per-chord tail');await click('Timing to all');await check(state().rows.every(r=>r.tail===1),'timing to all');await click('Undo');await click('Undo');
  await type(field('Transpose st'),2);await settled();await check(plan().keys[0].notes[0]===64&&triggers().startsWith('48,'),'transpose moves the notes, not the keys');await click('Undo');await settled();
  await check(JSON.stringify((await info()).saved.rows.map(r=>r.notes))==='[[62,65,69,72,76],[58,62,65,69],[53,57,60,64],[60,64,67,74]]','explicit notes are saved in the project');
  await log('  editing');

  // ---- typing is never interrupted
  const nameBox=q('#chord13 [data-k=name]');nameBox.focus();nameBox.value='Half typ';await host('nudge');await pause(300);await check(q('#chord13 [data-k=name]')===nameBox&&nameBox.value==='Half typ'&&document.activeElement===nameBox,'a refresh leaves a field alone while it is in use');nameBox.value='Bristol Mist';nameBox.blur();await pause(100);
  const tail=cell(0,7);tail.focus();tail.value=3;tail.onchange();await settled();await check(plan().seconds===243&&document.activeElement===cell(0,7),'the estimate follows, and focus stays in the field');document.activeElement.blur();await click('Undo');await settled();

  // ---- octaves and keys
  await view('keys');await layout('octaves');await host('shot',{name:'03-octaves-ion'});
  await type(field('Key mapping'),1);await settled();await check(triggers()==='48,50,52,53,55,57,59,60,62,64,65,67','white keys');
  await type(field('Key mapping'),2);await settled();await check(triggers()==='48,49,50,51,60,61,62,63,72,73,74,75','octave banks');
  await type(field('Passes'),8);await settled();await check(!plan().ok&&message().includes('Pass 6, row 1 (Dm9), note 3')&&q('#c13go').disabled,'out of range is explained and cannot start');
  await layout('octaves with an error');await host('shot',{name:'04-out-of-range-ion'});
  await type(field('Direction'),2);await settled();await check(!plan().ok&&/trigger/.test(message()),'alternate fits the notes but not eight banks');await type(field('Key mapping'),0);await settled();
  await check(plan().ok&&plan().keys.length===32&&plan().keys.filter((k,i)=>i%4===0).map(k=>k.offset).join()==='0,12,-12,24,-24,36,-36,48','alternate order');
  await layout('32 keys');await click('›');await layout('second page of keys');await click('‹');
  await type(field('Direction'),0);await type(field('Passes'),3);
  await type(field('Key mapping'),4);await settled();await check(plan().ok&&triggers()==='48,49,50,51,52,53,54,55,56,57,58,59','custom starts from the current keys');
  await click(q('.c13cards button:nth-child(2)'));const pickKey=all('#c13view .c13row select').at(-1);await type(pickKey,100);await settled();await check(plan().keys[1].trigger===100,'custom key');
  await type(field('Key mapping'),1);await settled();await check(plan().ok&&!state().rows.some(r=>Object.keys(r.keys).length),'leaving custom clears hand-picked keys');
  await click(q('.c13cards button:nth-child(2)'));await type(all('#c13view .c13row select').at(-1),49);await settled();await check(!plan().ok&&message().includes('black key'),'a black key is refused on white-key mapping');await click('Reset keys');await settled();await check(plan().ok,'reset keys');
  await type(field('Key mapping'),5);await settled();await check(plan().keys.length===3&&plan().keys[0].low===36,'root range');await layout('root range');await type(field('Key mapping'),6);await settled();await check(plan().keys.length===1&&plan().keys[0].high===60,'across keys');await layout('across keys');
  await type(field('Key mapping'),0);await settled();await check(plan().takes===36,'three layers');await layers(100);await settled();await check(plan().takes===12&&state().set.levels==='100','one velocity');await layers(32,80,127);await settled();await check(plan().takes===36,'back to three');
  await type(field('Record up st'),12);await type(field('Play at pitch'),true);await settled();await check(plan().keys[0].notes[0]===74&&state().set.comp,'record an octave up');await type(field('Record up st'),0);await settled();await check(!state().set.comp&&plan().keys[0].notes[0]===62,'and back');
  await log('  octaves and keys');

  // ---- library
  const K13=CHORD13,bank=K13.readBank($('chordBank').textContent),found=()=>+[...all('#c13view span')].find(x=>x.textContent.endsWith(' found')).textContent.split(' ')[0],cards=()=>all('.c13lib button');
  const everything=[...bank,...K13.seeds],agree=async(q,what)=>{const want=K13.search(everything,q);await check(want.length>0&&found()===want.length&&cards()[0].dataset.id===want[0].id,what+': '+found()+' found, expected '+want.length)};
  await view('library');await settled();await check(bank.length===500&&found()===514,'500 progressions and 14 sketches: '+found());await layout('library');await host('shot',{name:'05-library-ion'});
  await type(field('Search'),'m11');await agree({text:'m11'},'search by chord');await layout('library search');await type(field('Search'),'');
  for(const g of [...new Set(everything.map(x=>x.style))]){await type(field('Genre'),g);await agree({style:g},'genre '+g)}await type(field('Genre'),'');
  await type(field('Mood'),'eerie');await agree({mood:'eerie'},'mood');await type(field('Scale'),'phrygian');await agree({mood:'eerie',scale:'phrygian'},'mood and scale');await type(field('Key'),9);await agree({mood:'eerie',scale:'phrygian',key:9},'and key');await click('Clear');await check(found()===514&&button('Clear').disabled,'clear');
  await type(field('Chord'),'m7b5');await agree({chord:'m7b5'},'chord type');await type(field('Length'),6);await agree({chord:'m7b5',length:6},'and length');await type(field('Genre'),'Jazz / Neo Soul');await agree({chord:'m7b5',length:6,style:'Jazz / Neo Soul'},'and genre');await layout('library filters');await host('shot',{name:'17-library-filters-ion'});
  const inside=K13.search(everything,{chord:'m7b5',length:6,style:'Jazz / Neo Soul'}).map(x=>x.name);for(let i=0;i<4;i++){await click('Shuffle');await settled();await check(inside.includes(state().name),'shuffle stays inside the filters')}await check(plan().ok,'and can be sampled');while(!button('Undo').disabled)await click('Undo');await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9','undo shuffles');
  await click('Clear');await click('›');await layout('library page two');await type(field('Search'),'zzz');await check(!cards().length&&button('Load').disabled,'nothing found');await layout('library empty');await click('Clear');
  const first=bank[0];await click(q('.c13lib [data-id="'+first.id+'"]'));await click('Load');await settled();await check(state().name===first.name&&names()===first.rows.map(K13.chordName).join(' ')&&plan().keys[0].notes.join()===K13.voicing(first.rows[0]).join()&&state().rows[0].tail===3,'a library progression loads with its exact notes and timing');await view('rows');await layout('library progression');await click('Undo');
  await view('library');await type(field('Genre'),'Sketches');await type(field('Search'),'Basement');await click('Basement');await click('Favourite');await click('Clear');await type(field('Show'),'fav');await check(cards().length===1,'favourites');await click('Load');await check(names()==='Fm9 Bbm9 Eb13 Abmaj7'&&state().name==='Basement','load');
  await click('Undo');await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&state().name==='Bristol Mist','undo a load');await type(field('Show'),'recent');await check(cards()[0].textContent.includes('Basement'),'recents, latest first');await type(field('Show'),'');
  // the user's own banks
  const saving=async(name,to,button='Save')=>{const d=q('dialog.modal8[open]');await check(visible(d),'save dialog');if(name!==null)d.querySelector('[data-k=saveName]').value=name;d.querySelector('[data-k=saveBank]').value=to;await dialog(button)};
  await click('Save current');await host('shot',{name:'18-save-to-bank-ion'});await saving('Mist one','Rollers');await until(async()=>(await info()).status==='Saved progression Mist one','saved');await check(state().name==='Mist one','the name follows');
  await click('Save current');await check([...q('dialog.modal8[open]').querySelectorAll('button')].some(b=>b.textContent==='Rollers'),'existing banks are offered');await saving('Mist two','');await until(async()=>(await info()).status==='Saved progression Mist two','saved without a bank');
  await type(field('Show'),'mine');await until(()=>cards().length===2,'my progressions appear');await type(field('Show'),'bank:Rollers');await check(cards().length===1&&cards()[0].textContent.includes('Mist one'),'one bank');await layout('a user bank');
  await type(field('Show'),'mine');await click('Mist two');await click('Bank…');await saving(null,'Rollers','Move');await until(()=>[...field('Show').options].some(o=>o.value==='bank:Rollers')&&(cards()[1]?.textContent.includes('Rollers')),'moved');await type(field('Show'),'bank:Rollers');await check(cards().length===2,'both in the bank');
  await click('Save current');await saving('Mist one','Rollers');await dialog('Cancel');for(const n of ['Mist one','Mist two']){await click(n);await click('Delete');await dialog('Delete');await until(()=>!cards().some(x=>x.textContent.includes(n)),'deleted '+n)}await check(!cards().length,'the bank is empty');await click('Clear');while(!button('Undo').disabled)await click('Undo');
  await log('  library');

  // ---- vary
  await view('vary');await layout('vary');await host('shot',{name:'19-vary-ion'});
  const box=n=>all('.c13box')[n],press=(n,text)=>click([...box(n).querySelectorAll('button')].find(b=>b.textContent===text));
  await press(0,'Apply');await settled();await check(names()==='Dm7b5 Bbm7 Fm7 Cmadd9'&&message().includes('Darkened'),'darken: '+names());await press(0,'Apply');await check(names()==='Ddim7 Bbm7b5 Fm7b5 Cmin','darker again: '+names());await click('Undo');await click('Undo');await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9','undo');
  await type(field('Chords'),'one');await press(0,'Apply');await check(names()==='Dm9 Bbm7 Fmaj7 Cadd9','only the brightest: '+names());await click('Undo');await type(field('Chords'),'all');
  await press(1,'Apply');await settled();const felt=JSON.stringify(state().rows.map(r=>[r.late,r.soft]));await check(state().rows.every(r=>r.late&&r.late[0]===0)&&names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&plan().ok,'humanise keeps the notes');await layout('vary, humanised');await check(JSON.stringify((await info()).saved.rows.map(r=>[r.late,r.soft]))===felt,'saved with the project');
  await view('rows');await check(q('#chord13 td.c13n').textContent.includes('≈'),'marked in the table');await layout('humanised rows');await type(cell(0,2),'m7');await check(!state().rows[0].late&&state().rows[1].late,'new notes drop the old feel');await click('Undo');await view('vary');await press(1,'Remove');await check(state().rows.every(r=>!r.late),'remove');while(!button('Undo').disabled)await click('Undo');
  const wild=box(2).querySelector('.c13n').textContent;await press(2,'Apply');await settled();const once=names();await check(once!=='Dm9 Bbmaj7 Fmaj7 Cadd9'&&K13.pretty(once.replace(/ /g,''))===wild.replace(/ |\(inverted\)/g,'')&&plan().ok,'mutate does what it showed: '+once+' / '+wild);await click('Undo');await press(2,'Apply');await check(names()===once,'the same seed, the same result');await click('Undo');
  await view('rows');await click(cell(0,9));await click(cell(1,9));await click(cell(2,9));await click(cell(3,9));await view('vary');await check([0,1,2].every(n=>[...box(n).querySelectorAll('button')].find(b=>b.textContent==='Apply').disabled),'locked chords cannot be varied');await layout('vary, all locked');while(!button('Undo').disabled)await click('Undo');
  await view('rows');await type(field('Voicing'),'2');await check(CHORD13.voicing(state().rows[state().sel]).length===5&&state().rows[state().sel].drop===2&&plan(),'drop 2');await settled();await layout('drop 2');await click('Undo');await settled();await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&plan().ok&&plan().keys[0].notes.join()==='62,65,69,72,76','back to the start');
  await log('  vary');

  // ---- review 3: saved keys
  const load=async text=>{await view('library');await type(field('Show'),'mine');await type(field('Search'),text);await until(()=>all('.c13lib button').length===1,'one match for '+text);await click(q('.c13lib button'));await click('Load')},asked=()=>q('dialog.modal8[open]')?.textContent||'';
  const own='30,48,49,127,0,70,71,72,90,91,92,93';
  await view('keys');await type(field('Key mapping'),4);await settled();
  for(const [i,key] of own.split(',').entries())if(plan().keys[i].trigger!==+key){await click(q('.c13cards button:nth-child('+(i+1)+')'));await type(all('#c13view .c13row select').at(-1),key);await settled()}
  // 48 and 49 pass through a clash on the way, so set them again now that they are free
  for(const [i,key] of own.split(',').entries())if((state().rows[i%4].keys[Math.floor(i/4)])!==+key){await click(q('.c13cards button:nth-child('+(i+1)+')'));await type(all('#c13view .c13row select').at(-1),key);await settled()}
  await check(plan().ok&&triggers()===own,'custom keys set by hand: '+triggers());
  await view('rows');await type(q('#chord13 [data-k=name]'),'Own keys');await view('library');await click('Save current');await saving('Own keys','');await until(async()=>(await info()).status==='Saved progression Own keys','saved with keys');
  await type(field('Show'),'');await type(field('Search'),'Blue Horizon');await click('Blue Horizon');await click('Load');await settled();await check(!asked()&&state().set.mapping===4&&triggers()===own&&names().startsWith('Em9'),'loading another progression keeps the custom keys in use');
  await view('keys');await type(field('Key mapping'),1);await settled();const white=triggers();await check(white!==own,'now on white keys');
  await load('Own');await until(()=>asked(),'asks which keys to use');await check(asked().includes('Custom mapping, 12 keys from C-2 to G8'),'says what was saved: '+asked());await host('shot',{name:'25-saved-keys-ion'});
  await dialog('Cancel');await settled();await check(names().startsWith('Em9')&&triggers()===white,'cancel changes nothing');
  await click('Load');await until(()=>asked(),'asks again');await dialog('Keep current mapping');await settled();await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&triggers()===white&&state().set.mapping===1,'current mapping kept');await click('Undo');await settled();
  await click('Load');await until(()=>asked(),'asks once more');await dialog('Use saved keys');await settled();await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&triggers()===own&&state().set.mapping===4,'saved keys restored');
  await click('Load');await pause(400);await check(!asked()&&triggers()===own,'no question when both are the same');
  await click('Undo');await settled();await check(names().startsWith('Em9')&&triggers()===white,'one undo brings everything back');
  // A file changed outside the plug-in: first damaged, then valid values that clash with each other.
  const file=(await host('progression',{name:'Own keys'})).data,write=async change=>{const d=JSON.parse(JSON.stringify(file));change(d);await host('progression',{name:'Own keys',data:d});await view('rows');await view('library');await pause(250)};
  await write(d=>{d.rows[2].keys[1]=200});await load('Own');await until(()=>asked(),'refuses damaged keys');await check(asked().includes('cannot be used')&&asked().includes('chord 3')&&!asked().includes('Use saved keys'),'explains');await host('shot',{name:'26-saved-keys-refused-ion'});await dialog('Load with current mapping');await settled();await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&triggers()===white,'chords load, damaged keys do not');await click('Undo');await settled();
  await write(d=>{d.rows[2].keys[1]=30});await load('Own');await until(()=>asked(),'refuses clashing keys');await check(asked().includes('already used by pass 1, row 1'),'the planner finds the clash: '+asked());await dialog('Cancel');await settled();await check(triggers()===white&&names().startsWith('Em9'),'nothing changed');
  await write(d=>{d.layout.set.mapping=2;d.layout.set.first=48});await load('Own');await until(()=>asked(),'refuses keys outside their bank');await check(asked().includes('outside this pass'),'the planner checks the bank: '+asked());await dialog('Cancel');
  await write(d=>{delete d.layout});await load('Own');await pause(400);await settled();await check(!asked()&&names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&triggers()===white,'a file without saved keys just loads');
  // Review 3b: Root range samples only the selected chord, so a different selection is a different layout.
  await view('keys');await type(field('Key mapping'),5);await view('rows');await click(q('#chord13 tr[data-row="2"] .c13n'));await settled();await check(plan().ok&&plan().keys[0].row===0&&names()&&state().sel===2&&plan().keys[0].notes.length===4,'root range of Fmaj7');
  await type(q('#chord13 [data-k=name]'),'Ranged');await view('library');await click('Save current');await saving('Ranged','');await until(async()=>(await info()).status==='Saved progression Ranged','saved a root range');
  await view('rows');await click(q('#chord13 tr[data-row="0"] .c13n'));await settled();const ranged=plan().keys[0].notes.length;await check(state().sel===0&&ranged===5,'now Dm9');
  await load('Ranged');await until(()=>asked(),'asks, because another chord would be sampled');await check(asked().includes('Root range mapping of chord 3, Fmaj7'),'names it: '+asked());await dialog('Keep current mapping');await settled();await check(state().sel===0&&plan().keys[0].notes.length===5,'keeps sampling chord 1');
  await load('Ranged');await until(()=>asked(),'asks again');await dialog('Use saved keys');await settled();await check(state().sel===2&&plan().keys[0].notes.length===4,'samples chord 3');await click('Load');await pause(400);await check(!asked(),'nothing to ask now');
  await click('Delete');await dialog('Delete');await pause(200);await type(field('Search'),'Own');await until(()=>all('.c13lib button').length===1,'Own keys');await click(q('.c13lib button'));
  await click('Delete');await dialog('Delete');await pause(200);await type(field('Show'),'');await type(field('Search'),'');while(!button('Undo').disabled)await click('Undo');await settled();await check(plan().ok&&names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&state().set.mapping===0,'back to the start');
  await log('  saved keys');

  // ---- generator
  await view('make');await layout('generator');await host('shot',{name:'06-generator-ion'});
  const boxes=()=>all('.c13box');await click(([...boxes()[1].querySelectorAll('button')].find(b=>b.textContent==='Replace progression')));await settled();await check(names()==='Am7 Fmaj7 Cmaj7 G7'&&state().view==='rows','scale chords');await click('Undo');
  await view('make');await click(([...boxes()[0].querySelectorAll('button')].find(b=>b.textContent==='Add to end')));await settled();await check(state().rows.length===9,'nine chords');await layout('nine chords');await host('shot',{name:'07-nine-chords-ion'});await click('›');await layout('page two');await check(cell(8,0)&&state().sel===8,'ninth chord');await click('Undo');
  await log('  generator');

  // ---- learn
  await view('learn');await layout('learn');for(const n of [60,64,67])await click(q('#c13keys [data-n="'+n+'"]'));await check(q('#c13learned').textContent==='C3  E3  G3'&&q('#c13learnName').textContent==='Cmaj','click to learn');await click(q('#c13keys [data-n="64"]'));await check(q('#c13learned').textContent==='C3  G3','click again removes');await click('Clear');
  await click(q('#c13learnOn'));await until(async()=>(await info()).learning,'MIDI Learn on');
  await host('midi',{list:[[0x90,67,90],[0x90,50,80],[0x90,60,99]]});await until(()=>q('#c13learned').textContent==='G3  D2  C3','played notes show in order');await check(button('Add after').disabled,'cannot add while keys are held');
  await host('midi',{list:[[0xb0,64,127],[0x80,67,0],[0x80,50,0],[0x80,60,0]]});await pause(300);await check(button('Add after').disabled,'the pedal still holds the chord');await layout('learning');
  await host('midi',{list:[[0x90,65,70],[0x90,65,0],[0xb0,64,0]]});await until(()=>!button('Add after').disabled,'releasing the pedal finishes the chord');await host('shot',{name:'08-learn-ion'});
  await click('Add after');await settled();const learnt=state().sel;await check(CHORD13.voicing(state().rows[learnt]).join()==='67,50,60,65','learned pitches and order are kept');
  await host('midi',{list:[[0x90,40,90]]});await pause(200);await click(q('#c13learnOn'));await until(async()=>!(await info()).learning,'MIDI Learn off');await view('rows');await click('Voice lead');await check(CHORD13.voicing(state().rows[learnt]).join()==='67,50,60,65','voice lead leaves a learned chord');await layout('learned chord');await host('shot',{name:'09-learned-row-ion'});while(!button('Undo').disabled)await click('Undo');
  await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9','undo everything');await log('  learn');

  // ---- source and preview
  await click('▶ Chord');await check(state().view==='source'&&message().includes('Choose where'),'no port yet: goes to Source');await layout('source');await host('shot',{name:'10-source-ion'});
  await set('aPort','synth');await view('rows');await info({clear:true});
  await click('▶ Chord');await until(async()=>(await info()).sounding===5,'preview plays the chord');await click('Stop');await until(async()=>{const x=await info();return !x.sounding&&!x.phase},'stop');
  await info({clear:true});await type(all('#chord13 .c13row select').at(-1),.5);await type(q('#chord13 .c13row input[max="250"]'),240);await click('▶ Sequence');await until(()=>S.chordRun?.mode==='preview'&&S.chordRun.key>=2,'sequence moves on');await check(q('#c13keys .hit'),'the playing key is lit');
  await until(async()=>!(await info()).phase,'sequence ends',12000);const played=(await info()).notes;await check(played.length===51&&played.slice(0,5).join()==='62,65,69,72,76'&&played.slice(17,22).join()==='74,77,81,84,88'&&(await info()).zones===0,'whole sequence, all three passes');
  // A strum too slow for the beat: the beat grows, and the user is told, also after it has finished.
  await view('rows');await type(cell(0,8),200);await settled();await info({clear:true});await click('▶ Chord');await until(()=>S.chordRun?.extended,'the preview is lengthened');await settled();await check(message()==='Preview lengthened to 0.90 s per chord, so strums play as recorded','says so: '+message());await layout('lengthened preview');await host('shot',{name:'27-preview-lengthened-ion'});
  await until(async()=>!(await info()).phase,'preview over');await settled();await check((await info()).notes.join()==='62,65,69,72,76'&&message().startsWith('Preview lengthened'),'every note, and the message stays');await click('Undo');await settled();await check(!message().startsWith('Preview'),'until the next edit');
  // Humanise is heard in the preview exactly as stored.
  await view('vary');await click([...all('.c13box')[1].querySelectorAll('button')].find(b=>b.textContent==='Apply'));await settled();await info({clear:true});await click('▶ Chord');await until(async()=>(await info()).sounding===5,'humanised chord');await click('Stop');await until(async()=>!(await info()).phase,'stopped');
  const order=state().rows[0].late.map((x,i)=>[x+i*state().rows[0].strum,i]).sort((a,b)=>a[0]-b[0]||a[1]-b[1]).map(([,i])=>CHORD13.voicing(state().rows[0])[i]).join();await check((await info()).notes.join()===order,'in the order they sound: '+order);await click('Undo');await view('rows');
  await log('  source and preview');

  // ---- sampling
  for(let i=0;i<4;i++){await type(cell(i,6),.3);await type(cell(i,7),.1)}await view('keys');await type(field('Gap s'),.1);await type(field('Passes'),1);await settled();await check(plan().keys.length===4,'short job');
  await click('Sample all');await until(()=>S.chordRun?.mode==='recording'&&S.chordRun.take>=2,'recording');await check(q('#c13scope')&&button('Cancel')&&!button('Undo').disabled===false,'recording controls');await layout('recording');await host('shot',{name:'11-recording-ion'});
  await host('unplug');await until(()=>S.chordRun?.mode==='paused','unplugged: paused');await settled();await check(message().includes('MIDI output disconnected')&&!button('Retry').disabled,'says what to do');await layout('paused');await host('shot',{name:'12-midi-unplugged-ion'});
  await host('plug');await click('Retry');await until(async()=>(await info()).zones===12,'bank finished',40000);await until(()=>activeTab==='map','moves to Multisample');await settled();
  await check((await info()).roots.filter((x,i)=>i%3===0).join()==='48,49,50,51','keys C2 to D#2');await host('shot',{name:'13-finished-bank-ion'});await log('  sampling');

  // ---- back to chords with the bank still loaded
  q('.sam-tab[data-tab=capture]').click();await pause(200);await host('shot',{name:'14-keep-instrument-ion'});await dialog('Keep it & capture chords');await until(async()=>(await info()).capture,'capture page');await settled();
  await check((await info()).zones===12&&state().mode==='chords','the instrument is still loaded');await check(!all('#subTabs button').some(b=>visible(b)&&b.textContent!=='Multi Sample'),'nothing on screen can clear it');await layout('chords beside a bank');
  await pause(900);await check(activeTab==='capture','stays here');q('.sam-tab[data-tab=capture]').click();await pause(150);await check(!q('dialog.modal8[open]')&&activeTab==='capture','clicking Capture again does nothing');
  await view('library');await type(field('Search'),'Midnight Transmission');await click('Midnight');await click('Load');await check((await info()).zones===12,'browsing does not touch the instrument');await click('Undo');
  await view('keys');await click('Sample all');await host('shot',{name:'15-replace-ion'});await dialog('Cancel');await check(!(await info()).phase,'cancelled');await click('Sample all');await dialog('Sample and replace');await until(()=>S.chordRun?.take>=1,'recording again');await click('Cancel');
  await until(async()=>!(await info()).phase,'cancelled run');await settled();await check((await info()).zones===12&&message().includes('Cancelled'),'cancel keeps the old bank');
  await host('silent',{on:true});await click('Sample all');await dialog('Sample and replace');await until(()=>S.chordRun?.mode==='paused','silence pauses');await settled();await check(message().startsWith('Silence'),'says it is silent');await click('Skip');await until(()=>S.chordRun?.mode==='paused'&&S.chordRun.take===1,'skip');await click('Cancel');await host('silent',{on:false});await until(async()=>!(await info()).phase,'stopped');
  await check((await info()).zones===12,'still the old bank');await click('Notes','#c13mode');await dialog('Cancel');await check(state().mode==='chords'&&(await info()).zones===12,'Notes would clear it, so it asks');
  await log('  replacing a bank');
  await settled();await host('save',{name:'a'});await host('reopen',{checks});
 },async()=>{
  // ---- the editor was closed and opened again
  await until(()=>q('#bootStatus').textContent==='Engine ready'&&S.stateLoads===0,'engine');await settled();
  await check(state().mode==='chords'&&state().view==='keys'&&state().set.passes===1&&state().rows[0].hold===.3&&activeTab==='capture'&&visible(q('#chord13')),'editor reopens where it was');await layout('reopened');
  await host('loadOld');await until(()=>S.stateLoads===1,'older project');await settled();await check(state().mode==='chords'||state().mode==='notes','loaded');await check(names()==='Dm9 Bbmaj7 Fmaj7 Cadd9'&&state().set.passes===3,'an older project has no progression, so it starts fresh');
  await host('load',{name:'a'});await until(()=>S.stateLoads===2,'project recall');await settled();await check(state().mode==='chords'&&state().set.passes===1&&(await info()).zones===12,'project recall');
  await view('library');await settled();await type(field('Show'),'fav');await check(q('.c13lib').textContent.includes('Basement'),'favourites survive');await type(field('Show'),'');
  await log('  reopening and recall');

  // ---- every view, both skins, four window sizes, short and long progressions
  const sizes=[];
  const fill=async n=>{await view('make');const add=()=>[...all('.c13box')[0].querySelectorAll('button')].find(b=>b.textContent===(state().rows.length>=n?'Replace progression':'Add to end'));while(state().rows.length<n){add().click();await pause(60);await view('make')}};
  await view('keys');await type(field('Passes'),3);
  for(const skin of ['ion','alloy']){
   const s=$('skinSelect');s.value=skin;s.onchange();await until(()=>S.skin===skin,'skin '+skin);
   for(const percent of [100,75,125,150]){
    await host('scale',{percent});await until(()=>Math.abs(innerWidth-12.2*percent)<3,'window '+percent);await settled();
    for(const [v] of [['rows'],['library'],['make'],['vary'],['learn'],['keys'],['source']]){await view(v);await layout(skin+' '+percent+'% '+v);if(percent===100&&skin==='alloy'||percent===75&&v==='rows')await host('shot',{name:'20-'+skin+'-'+percent+'-'+v})}
    sizes.push(skin+percent)
   }
   await host('scale',{percent:100});await until(()=>Math.abs(innerWidth-1220)<3,'window 100');
  }
  await fill(40);await view('rows');await layout('40 chords');await host('shot',{name:'21-many-chords-alloy'});await view('keys');await layout('too many takes');await type(field('Passes'),2);await type(field('First key'),12);await settled();await check(plan().keys.length===88,'88 keys');await layout('88 keys');await host('shot',{name:'22-many-keys-alloy'});for(let i=0;i<3;i++)await click('›');await layout('last page of keys');
  while(!button('Undo').disabled)await click('Undo');
  const s=$('skinSelect');s.value='ion';s.onchange();await until(()=>S.skin==='ion','ion');await log('  layout in '+sizes.length+' skin and size combinations');

  // ---- everything else still works as before
  await click('Notes','#c13mode');await dialog('Discard & continue');await until(async()=>(await info()).zones===0,'discard still discards');await settled();
  await check(state().mode==='notes'&&visible(q('#aLow'))&&visible(q('#wave'))&&!visible(q('#chord13')),'back to Notes');
  for(const [k,v] of [['aPort','synth'],['aLow',48],['aHigh',49],['aStep',1],['aHold',.2],['aTail',.1],['aGap',0]])await set(k,v);await layers(100);await info({clear:true});[...$('aActions').children][0].click();await until(async()=>(await info()).zones===2,'the Notes sampler still samples');
  await check((await info()).notes.join()==='48,49','two notes');await until(()=>activeTab==='map','Multisample');await settled();
  for(const t of ['playback','env','filter','slice','map','mod','fx','edit']){showTab(t);await pause(250);await check(!window.editorErrors.length&&q('#studio').dataset.chords==='no'&&visible(q('#wave')),'tab '+t)}
  await host('shot',{name:'30-multisample-ion'});await check(!window.editorErrors.length,'no page errors');
  await log('  everything else');await host('reopen',{checks,fresh:true})
 },async()=>{
  // ---- velocity layers in Notes, with a real mouse and keyboard
  await until(()=>q('#bootStatus').textContent==='Engine ready','engine');groupChoice.capture=3;showTab('capture');await settled();
  const estimate=()=>$('aEstimate').textContent,setup=async()=>(await info()).setup,nudges=async n=>{for(let i=0;i<n;i++){await host('nudge');await pause(60)}},twice=async(e,wait=150)=>input('mousemove '+point(e)+' click --repeat 2 --delay 60 1',wait);
  await until(()=>shownLayers()==='32,80,127'&&estimate().startsWith('15 takes'),'three layers to begin with: '+estimate());
  await check(await choose(layerMenu(),-1)===-1&&shownLayers()==='64,127'&&estimate().startsWith('10 takes'),'one click opens the layers menu: '+shownLayers()+' '+estimate());
  await check(await choose(layerMenu(),-1)===-1&&shownLayers()==='100'&&estimate().startsWith('5 takes'),'and again for one layer');
  await until(async()=>(await setup())?.layers.count===1,'saved');await choose(layerMenu(),2);await until(()=>shownLayers()==='32,80,127','three again');
  await twice(dials()[1]);await until(()=>!dials()[1].readOnly&&document.activeElement===dials()[1],'a double-click opens the number');
  const editing=dials()[1];await input('type 9');await nudges(4);await check(dials()[1]===editing&&editing.value==='9'&&document.activeElement===editing,'status updates leave the number alone');await input('type 0');
  const trim=$('aTrim').checked;await mouse($('aTrim'));await check($('aTrim').checked===!trim&&shownLayers()==='32,90,127','the next control works with its first click, and the value is kept: '+shownLayers());await mouse($('aTrim'));
  await twice(dials()[0]);await input('key ctrl+a');await input('type 40');await check(await choose($('aNorm'))===1&&shownLayers()==='40,90,127','a menu opens on the first click after typing: '+shownLayers());await choose($('aNorm'),-1);
  await twice(dials()[0]);await input('key ctrl+a');await input('type 126');await input('key Return');await until(()=>shownLayers()==='89,90,127','a layer stops below the next: '+shownLayers());
  await twice(dials()[0]);await input('key ctrl+a');await input('type 5');await input('key Escape');await until(()=>shownLayers()==='89,90,127','Escape cancels');
  await twice(layerBox().querySelector('.polar-knob'));await until(()=>!dials()[0].readOnly&&dials()[0].value==='89','a double-click on the dial opens the number too, and never resets it');await input('key ctrl+a');await input('type 30');await input('key Return');
  {const knob=layerBox().querySelectorAll('.polar-knob')[1],node=dials()[1];await input('mousemove '+point(knob)+' mousedown 1');const seen=[];for(let i=1;i<=8;i++){await input('mousemove_relative -- 0 2',30);await host('nudge');await pause(40);seen.push(+dials()[1].value)}
   await check(dials()[1]===node&&seen.at(-1)<seen[0]&&seen.every((v,i)=>!i||v<=seen[i-1]),'dragging is smooth during status updates: '+seen);await input('mouseup 1');await until(async()=>(await setup()).layers[3][1]===+node.value,'and is saved when released')}
  await layers(30,85,120);await layers(55,110);await layers(77);for(const [n,want] of [[3,'30,85,120'],[1,'77'],[2,'55,110'],[3,'30,85,120']]){layerMenu().value=n;layerMenu().onchange();await check(shownLayers()===want,n+' layers come back as they were: '+shownLayers())}
  for(const t of ['env','mod','capture']){await mouse(q('.sam-tab[data-tab='+t+']'));await settled()}await check(activeTab==='capture'&&shownLayers()==='30,85,120','page changes keep them');
  for(const [k,v] of [['aLow',48],['aHigh',50],['aStep',2],['aHold',.2],['aTail',.1],['aGap',0],['aPort','synth'],['aTitle','Layers']])await set(k,v);
  const record=async(want,name)=>{await layers(...want);await info({clear:true});await click(button('Start sampling','#aActions'));await until(async()=>(await info()).zones===want.length*2,name,30000);await check((await info()).levels.join()===[...want,...want].join(),name+': '+(await info()).levels)};
  const toNotes=async()=>{await until(()=>activeTab==='map','Multisample');q('.sam-tab[data-tab=capture]').click();await pause(80);await dialog('Discard & continue');await until(async()=>!(await info()).zones,'empty');groupChoice.capture=3;showSubgroups('capture');await settled()};
  await record([77],'one layer');await toNotes();await until(()=>shownLayers()==='77','still there after a run');await record([55,110],'two layers');await toNotes();await record([30,85,120],'three layers');await toNotes();
  await host('shot',{name:'31-notes-velocity-ion'});await log('  velocity layers in Notes');

  // ---- velocity layers in Chords: separate values, the same controls
  await mouse(q('#c13mode [data-mode=chords]'),300);await view('keys');await settled();await until(()=>shownLayers()==='32,80,127'&&plan().takes===36,'chords have their own layers');
  await choose(layerMenu(),-1);await settled();await until(()=>shownLayers()==='64,127'&&plan().takes===24,'two layers, one click, new estimate: '+plan().takes);
  await twice(dials()[0]);await input('key ctrl+a');await input('type 50');const gapField=field('Gap s');await mouse(gapField);await check(state().set.levels==='50,127'&&document.activeElement===field('Gap s'),'the value is kept and the next field has the keyboard');
  await twice(dials()[0]);await input('key ctrl+a');await input('type 5');await nudges(3);await input('type 5');await choose(field('Passes'));await settled();await check(state().set.levels==='55,127'&&state().set.passes===4&&plan().keys.length===16,'a menu works with its first click after typing: '+state().set.levels+' '+state().set.passes);
  {const knob=layerBox().querySelector('.polar-knob'),node=dials()[0],undos=JSON.stringify(state());await input('mousemove '+point(knob)+' mousedown 1');for(let i=0;i<6;i++){await input('mousemove_relative -- 0 -2',30);await host('nudge');await pause(30)}await check(dials()[0]===node&&+node.value>55,'dial drag: '+[dials()[0]===node,node.value,dials()[0].value,node.dialDragging,node.isConnected]);await input('mouseup 1');await settled();await check(state().set.levels.startsWith(node.value+','),'saved');await click('Undo');await settled();await check(JSON.stringify(state())===undos&&dials()[0].value==='55','one undo for the whole drag: '+shownLayers())}
  await layout('chord velocity');await layers(90);await settled();await check(plan().takes===16,'one layer');await layers(55,127);await click(q('#c13mode [data-mode=notes]'));await settled();await until(()=>shownLayers()==='30,85,120','Notes keeps its own');await click(q('#c13mode [data-mode=chords]'));await settled();await until(()=>shownLayers()==='55,127','and so do chords');
  await input('mousemove 5 5',700);await host('shot',{name:'32-chord-velocity-ion'});await log('  velocity layers in Chords');

  // ---- every click counts
  await view('rows');await settled();const root=i=>cell(i,1);
  for(let i=0;i<4;i++){const was=state().rows[i].root;await check(await choose(root(i))===1&&state().rows[i].root===(was+1),'root menu '+i+' opens on the first click')}
  for(let k=0;k<3;k++)for(const [i,col] of [[0,2],[1,2],[2,3],[3,3],[0,1]]){const e=cell(i,col),was=e.selectedIndex;await mouse(e,70);await input('key Down Return',30);await until(()=>cell(i,col).selectedIndex===was+1,'rapid menus, round '+k+' '+i+','+col,1500)}
  await twice(cell(0,6),60);await input('key ctrl+a',30);await input('type 2.5',30);await check(await choose(root(1),-1)===-1&&state().rows[0].hold===2.5,'typing, then straight to another menu');
  {const n=state().rows.length;await click('Duplicate');const e=button('Duplicate');await input('mousemove '+point(e)+' click --repeat 6 --delay 70 1',300);await check(state().rows.length===n+7,'seven clicks, seven chords: '+state().rows.length);for(let i=0;i<7;i++)await click('Undo');await settled()}
  {const e=root(0),was=e.selectedIndex;await mouse(e,300);await check(hand13.menu===e,'the menu is known to be open');await nudges(5);await info();await check(root(0)===e&&hand13.menu===e,'status updates do not touch an open menu');await input('key Down Return',250);await check(root(0).selectedIndex===was+1,'and it still works')}
  {const e=button('▶ Chord');await input('mousemove '+point(e)+' mousedown 1');for(const f of [()=>host('nudge'),()=>state().rows.length])await f();await pause(200);await check(button('▶ Chord')===e,'a pressed button is not replaced');await input('mousemove 5 5 mouseup 1');await check(!hand13.busy,'dragging off a button lets go')}
  while(!button('Undo').disabled)await click('Undo');await log('  clicks and menus');

  // ---- a lost mouse-up, a cancelled pointer, another window
  const down=(e,t='pointerdown',x={})=>e.dispatchEvent(new PointerEvent(t,{bubbles:true,pointerId:7,button:0,buttons:1,clientX:9,clientY:9,...x})),b7=()=>button('Duplicate');
  for(const [name,end] of [['cancelled pointer',()=>down(b7(),'pointercancel')],['missed mouse-up',()=>down(document.body,'pointermove',{buttons:0,clientX:50})],['window switch',()=>dispatchEvent(new Event('blur'))],['next click',()=>{down(b7());down(b7(),'pointerup')}]]){down(b7());await check(hand13.busy,'pressed');end();await check(!hand13.busy,'recovers from '+name)}
  {const e=root(0);down(e);await check(hand13.menu===e,'menu');await pause(300);down(document.body,'pointermove',{buttons:0});await check(hand13.menu===e,'a repeated position is not a movement');down(document.body,'pointermove',{buttons:0,clientX:80});await check(!hand13.busy,'recovers from a menu that closed by itself')}
  {let asked=0;const send0=window.__JUCE__.backend.emitEvent;window.__JUCE__.backend.emitEvent=function(k,a){if(a?.[0]==='liveFocus9')asked++;return send0.call(this,k,a)};
   const wantsFocus=async(f,n,text)=>{await pause(300);asked=0;await f();await pause(800);await check(!!asked===n,text+': '+asked)};
   if(laptopEnabled){$('laptopKeys').click();await pause(100)}await wantsFocus(()=>choose(root(0)),true,'Live gets its keyboard back after a menu');await wantsFocus(async()=>{await mouse(root(0),300);await input('key Escape');await input('mousemove 300 5')},true,'also when nothing was chosen');
   await wantsFocus(()=>mouse(root(0),300),false,'not while a menu is open');await input('key Escape');await input('mousemove 310 5');await wantsFocus(()=>twice(cell(0,6)),false,'not while a number is being typed');await input('key Escape');
   window.__JUCE__.backend.emitEvent=send0;$('laptopKeys').click();await pause(200)}
  await check(laptopEnabled,'laptop keys on');while(!button('Undo').disabled)await click('Undo');await log('  recovery and keyboard focus');

  // ---- every menu on every page, in both skins and three sizes, opens on the first click and survives status updates
  let menus=0;const sweep=async where=>{for(const e of all('select').filter(e=>visible(e)&&!e.disabled)){const r=e.getBoundingClientRect(),hit=document.elementFromPoint(r.left+r.width/2,r.top+r.height/2);if(hit!==e||e.options.length<2)continue;const v=e.value;
    await mouse(e,110);await until(()=>hand13.menu===e,where+': '+(e.id||e.dataset.k)+' opens on the first click, found '+(document.elementFromPoint(...point(e).split(' '))?.id)+' busy '+hand13.busy,1500);await pause(80);await host('nudge');await pause(60);await check(e.isConnected&&hand13.menu===e,where+': '+(e.id||e.dataset.k)+' stays open');await input('key Escape',40);await input('mousemove '+(3+menus%2)+' 3',40);await until(()=>!hand13.busy&&e.value===v,where+': '+(e.id||e.dataset.k)+' closes',1500);menus++}};
  for(const skin of ['ion','alloy'])for(const percent of [100,75,150]){
   const s=$('skinSelect');s.value=skin;s.onchange();await until(()=>S.skin===skin,'skin '+skin);await host('scale',{percent});await until(()=>Math.abs(innerWidth-12.2*percent)<3,'window '+percent);
   for(const t of percent===100?['playback','env','filter','slice','map','mod','fx','edit']:['playback','filter','mod'])if(!locked8(t,S)){showTab(t);await pause(200);await sweep(skin+' '+percent+' '+t)}
   showTab('capture');for(const v of ['rows','library','make','keys','source']){await view(v);await settled();if(percent===100||v==='rows'||v==='keys')await sweep(skin+' '+percent+' '+v)}await view('rows');
   await click(q('#c13mode [data-mode=notes]'));await settled();await sweep(skin+' '+percent+' notes');await layers(40,80,120);await check([...layerBox().querySelectorAll('.polar-knob')].every(k=>k.getBoundingClientRect().width>20),'dials');if(skin==='alloy'&&percent===100)await host('shot',{name:'33-notes-velocity-alloy'});
   await click(q('#c13mode [data-mode=chords]'));await settled()}
  await host('scale',{percent:100});$('skinSelect').value='ion';$('skinSelect').onchange();await until(()=>S.skin==='ion','ion');await until(()=>Math.abs(innerWidth-1220)<3,'window 100');await log('  '+menus+' menus in both skins and three sizes');

  // ---- shared controls come back after everything that disables them
  const sharedOnes=()=>all('#auto8 input,#auto8 select,#auto8 button'),off=()=>sharedOnes().filter(x=>x.disabled&&!x.closest('.route11')).map(x=>x.id||x.dataset.k||x.textContent).join(),free=async text=>{
   await until(async()=>!(await info()).phase&&!S.autoBusy,text);await settled();await check(!off(),text+' leaves nothing disabled: '+off())};
  const flip=async text=>{for(let i=0;i<2;i++){const e=$('aLoop'),lamp=e.parentElement.querySelector('b'),was=e.checked,shine=getComputedStyle(lamp).backgroundColor;await mouse(lamp);await check(e.checked===!was,text+': Auto loop changes with one click');
    await check(getComputedStyle(lamp,':before').content.includes(e.checked?'ON':'OFF')&&getComputedStyle(lamp).backgroundColor!==shine,text+': and shows it: '+getComputedStyle(lamp,':before').content);await until(async()=>(await setup()).loop===e.checked,text+': saved')}
   const t=$('aTrim'),was=t.checked;await mouse(t);await check(t.checked===!was,text+': Trim');await mouse(t);await check(await choose($('aNorm'))===1,text+': Normalise');await choose($('aNorm'),-1)};
  await set('aPort','synth');await view('rows');for(let i=0;i<4;i++){await type(cell(i,6),.3);await type(cell(i,7),.1)}await view('keys');await layers(100);await type(field('Passes'),1);await type(field('Gap s'),.1);await view('source');await settled();await flip('before');
  await click('▶ Sequence');await until(()=>S.chordRun?.mode==='preview','preview');await settled();await check($('aLoop').disabled&&$('aPort').disabled&&$('aNorm').disabled,'locked while chords play');const lamp=$('aLoop').checked;await mouse($('aLoop').parentElement.querySelector('b'));await check($('aLoop').checked===lamp,'and a click does nothing');
  await click('Stop');await free('a stopped preview');await flip('after a preview');await layout('source after a preview');
  await click('▶ Chord');await free('a finished preview');
  await click('Sample all');await until(()=>S.chordRun?.take>=1,'recording');await view('source').catch(()=>{});await click('Cancel');await free('a cancelled run');await flip('after a cancelled run');
  await click('Sample all');await until(()=>S.chordRun?.take>=1,'recording');await host('unplug');await until(()=>S.chordRun?.mode==='paused','unplugged');await settled();await check($('aLoop').disabled,'still locked while paused');await click('Cancel');await free('a lost MIDI output');await host('plug');await flip('after a lost MIDI output');
  await host('silent',{on:true});await click('Sample all');await until(()=>S.chordRun?.mode==='paused','silence');await click('Cancel');await host('silent',{on:false});await free('a failed take');
  await host('unplug');await click('▶ Chord');await settled();await free('a preview that cannot start');await host('plug');
  await click(q('#c13mode [data-mode=notes]'));await settled();await check(!off(),'nothing disabled in Notes: '+off());await flip('in Notes');
  await click($('aTest'));await free('a test note');await click(button('Start sampling','#aActions'));await until(async()=>(await info()).phase,'notes run');await click(button('Cancel','#aActions'));await free('a cancelled Notes run');
  // Auto loop on: kept across pages, a new editor and a project, and given to every zone.
  if(!$('aLoop').checked)await mouse($('aLoop').parentElement.querySelector('b'));await input('mousemove 5 5',700);await host('shot',{name:'36-auto-loop-ion'});for(const t of ['env','fx','capture']){await mouse(q('.sam-tab[data-tab='+t+']'));await settled()}await check($('aLoop').checked,'kept across pages');
  for(const [k,v] of [['aLow',48],['aHigh',50],['aStep',2]])await set(k,v);await layers(30,85,120);await click(button('Start sampling','#aActions'));await until(async()=>(await info()).zones===6,'looped notes',30000);await until(()=>S.zones.length===6,'zones');await check(S.zones.every(z=>z.localLoop===1&&z.braceA===.35&&z.braceB>.35),'every note and layer loops');await toNotes();
  await click(q('#c13mode [data-mode=chords]'));await view('keys');await layers(40,110);await settled();await click('Sample all');await until(async()=>(await info()).zones===8,'looped chords',60000);await until(()=>S.zones.length===8,'zones');await check(S.zones.every(z=>z.localLoop===1&&z.braceA===.35),'every chord and layer loops');await toNotes();
  await check(!off()&&$('aLoop').checked,'free after finished runs: '+off());await view('source');await settled();await flip('after finished runs');await click(q('#c13mode [data-mode=chords]'));await settled();while(!button('Undo').disabled)await click('Undo');await log('  shared controls and Auto loop');

  // ---- One-shot keeps Auto loop and says why it is not heard
  await click(q('#c13mode [data-mode=notes]'));await settled();const gate=k=>q('.gateNote13[data-loop='+k+']'),trigger=async v=>{send('synth','triggerMode',v);await until(()=>S.triggerMode===v||S.synth?.triggerMode===v,'trigger '+v);await pause(80)};
  if(!$('aLoop').checked)await mouse($('aLoop').parentElement.querySelector('b'));await check(!visible(gate('auto')),'nothing to explain in Gate');await trigger('one');await check(visible(gate('auto'))&&gate('auto').textContent==='Loop playback requires Gate mode'&&$('aLoop').checked,'One-shot explains, Auto loop stays on');
  await mouse($('aLoop').parentElement.querySelector('b'));await until(()=>!visible(gate('auto')),'no loop, no explanation');await mouse($('aLoop').parentElement.querySelector('b'));await until(()=>visible(gate('auto')),'at once');
  await input('mousemove 5 5',700);await host('shot',{name:'37-one-shot-ion'});await click(q('#c13mode [data-mode=chords]'));await view('source');await check(visible(gate('auto')),'in Chords too');await layout('source with the One-shot explanation');await click(q('#c13mode [data-mode=notes]'));
  for(const [k,v] of [['aLow',48],['aHigh',48]])await set(k,v);await layers(100);await click(button('Start sampling','#aActions'));await until(()=>activeTab==='map'&&S.zones.length===1,'Multisample',30000);await settled();showSubgroups('map');await until(()=>gate('zone')&&S.zones[0].localLoop===1,'zone');await check(!gate('zone').hidden,'the zone editor explains it too');
  await trigger('gate');await check(gate('zone').hidden&&S.zones[0].localLoop===1,'back in Gate the loop is still there');await toNotes();
  // ---- a question only when something would be lost
  const box=()=>q('dialog.modal8[open]'),tab=async t=>{await mouse(q('.sam-tab[data-tab='+t+']'),250)};
  for(const t of ['playback','capture','slice','capture','map','playback','slice','map','capture']){await tab(t);await check(!box()&&activeTab===t,'nothing loaded: '+t+' opens at once')}await until(async()=>(await info()).capture,'the plug-in follows');
  groupChoice.capture=3;showSubgroups('capture');await settled();await click(button('Start sampling','#aActions'));await until(()=>activeTab==='map'&&S.zones.length===1,'an instrument',30000);await settled();for(const t of ['playback','capture','slice']){await tab(t);await check(!!box()&&activeTab==='map','an instrument: '+t+' asks');await dialog('Cancel');await check(S.zones.length===1,'and Cancel keeps it')}await toNotes();
  // ---- the header names the candidate, at every size
  for(const skin of ['alloy','ion'])for(const percent of [75,150,100]){$('skinSelect').value=skin;$('skinSelect').onchange();await until(()=>S.skin===skin,'skin');await host('scale',{percent});await until(()=>Math.abs(innerWidth-12.2*percent)<3,'window');await pause(200);const b=q('.build13'),r=b.getBoundingClientRect(),hit=document.elementFromPoint(r.left+r.width/2,r.top+r.height/2),head=q('#studio .head').getBoundingClientRect();
   await check(b.textContent==='J13 RC2'&&hit===b&&r.left>=0&&r.top>=head.top-1&&r.bottom<=head.bottom+1&&[...q('#studio .head').querySelectorAll('button,select')].filter(visible).every(e=>{const x=e.getBoundingClientRect();return x.left>=r.right-1&&x.right<=innerWidth}),'J13 RC2 is shown: '+skin+' '+percent);if(percent===100)await host('shot',{name:'38-header-'+skin})}
  await log('  One-shot, questions and header');

  // ---- page changes with late status updates
  let latest='';window.__JUCE__.backend.addEventListener('snapshot',x=>{latest=x});const late=x=>window.__JUCE__.backend.emitByBackend('snapshot',JSON.stringify(x));
  await click(q('#c13mode [data-mode=notes]'));await settled();await layers(100);for(const [k,v] of [['aLow',48],['aHigh',48]])await set(k,v);
  for(let i=0;i<6;i++){
   await click(button('Start sampling','#aActions'));await until(()=>activeTab==='map','Multisample '+i,30000);await until(async()=>(await info()).zones===1,'one zone');await settled();
   let old=latest;q('.sam-tab[data-tab=capture]').click();await pause(60);[...q('dialog.modal8[open]').querySelectorAll('button')].find(b=>b.textContent.startsWith('Keep it')).click();late(old);late(old);await pause(30*i);late(old);await settled();await check(activeTab==='capture'&&visible(q('#chord13'))&&S.zones.length===1,'a late update does not leave Capture, round '+i);
   await until(async()=>(await info()).capture,'the plug-in agrees');old=latest;await click('Notes','#c13mode');[...q('dialog.modal8[open]').querySelectorAll('button')].find(b=>b.textContent.startsWith('Discard')).click();late(old);late(old);await pause(20*i);late(old);await settled();
   await check(activeTab==='capture'&&state().mode==='notes'&&visible($('aLow'))&&visible(q('#wave'))&&!visible(q('#chord13'))&&!S.zones.length,'Notes opens the Notes sampler, round '+i);await until(async()=>!(await info()).zones,'discarded')
  }
  for(let i=0;i<40;i++){showTab(['playback','capture','mod','capture','fx'][i%5]);await pause(i%7*9)}showTab('capture');await settled();await check(activeTab==='capture'&&(await info()).capture&&visible($('aLow')),'rapid page changes end where the user is');
  await log('  page changes with late updates');await host('save',{name:'v'});await host('reopen',{checks});
 },async()=>{
  // ---- closing the editor right after an edit, and project recall
  await until(()=>q('#bootStatus').textContent==='Engine ready','engine');await settled();groupChoice.capture=3;showSubgroups('capture');await settled();
  await until(()=>shownLayers()==='100'&&$('aLoop').checked&&$('aLow').value==='48'&&$('aTitle').value==='Layers'&&$('aPort').value==='synth','the Notes sampler reopens as it was: '+shownLayers()+' '+$('aTitle').value+' '+$('aPort').value);
  await layers(20,60,100);await set('aHold',3.5);await click('Chords','#c13mode');await view('keys');await layers(11,22,33);await host('save',{name:'w'});await layers(99);$('aLoop').click();await pause(80);await check(!$('aLoop').checked,'switched off');await host('load',{name:'w'});await until(()=>S.stateLoads===1,'recall');await settled();await view('keys');await until(()=>shownLayers()==='11,22,33','chord layers come back: '+shownLayers());
  await click('Notes','#c13mode');await settled();await until(()=>shownLayers()==='20,60,100'&&$('aHold').value==='3.5'&&$('aLoop').checked,'Notes layers and Auto loop come back');layerMenu().value=2;layerMenu().onchange();await until(()=>shownLayers()==='55,110','with the values of the other counts');layerMenu().value=3;layerMenu().onchange();
  await host('unplug');await click($('aRefresh'));await until(()=>$('aPort').options[0].text.includes('synth'),'the missing port is named');await check($('aPort').value===''&&/not connected/.test($('aPort').options[0].text),'and is not selected');await host('plug');await click($('aRefresh'));await until(()=>$('aPort').value==='synth','it returns by itself');
  await host('loadOld');await until(()=>S.stateLoads===2,'older project');await settled();await until(()=>shownLayers()==='20,60,100','an older project keeps the sampler setup');await log('  editor closed and project recalled');await host('reopen',{checks,fresh:true})
 },async()=>{
  // ---- Ableton Live: the real Remote Script and socket, with a pretend Set
  await until(()=>q('#bootStatus').textContent==='Engine ready','engine');groupChoice.capture=3;showTab('capture');await settled();
  const line=()=>[...all('.routeStatus11')].find(visible)?.textContent||'',lives=async()=>(await info()).live,live=x=>host('live',{do:x}),row=()=>[...all('.route11')].find(visible),sel=n=>row().querySelectorAll('select')[n],pick=async(n,text)=>{const e=sel(n),o=[...e.options].find(o=>o.text.startsWith(text));await check(o&&!e.disabled,'can choose '+text+': '+[...e.options].map(o=>o.text));e.value=o.value;e.onchange();await pause(40)};
  const routed=async name=>{const t=(await lives())?.tracks?.[name];return !!t&&t[0]==='TG Capture J12'&&t[1]==='1-TG Capture'},on=name=>until(async()=>line()==='Connected \u2022 '+name&&await routed(name),'connected to '+name+' ('+line()+')'),free=name=>until(async()=>{const t=(await lives()).tracks[name];return t.join()==='All Ins,Main,1'},'Live has its own routing back on '+name);
  const quiet=async text=>{const x=await info();await check(!x.sounding,text+': no stuck notes')},tone=async()=>{await info({clear:true});await click($('aTest'));await until(async()=>(await info()).notes.length===1,'a test note plays');await until(async()=>!(await info()).phase,'and ends');await check((await info()).port==='virtual','through Live')};
  await host('liveStart');await until(()=>sel(0).value==='1','Live is offered first');await check(line()==='Choose an instrument','nothing is chosen: '+line());
  await pick(1,'Keys');await check(line().startsWith('Connecting to Keys'),'says it is connecting');await on('Keys');await check($('aPort').value==='@live11'&&$('aTitle').value==='Keys'&&(await info()).input===0&&(await lives()).tracks.Keys[2]===0,'ready to play');await host('shot',{name:'34-live-connected-ion'});await tone();
  // leaving and returning
  for(let i=0;i<4;i++){const t=['playback','mod','fx','env'][i];showTab(t);await pause([400,900,150,30][i]);if(i<2){await free('Keys');await check($('aPort').value!=='@live11','not shown as connected')}showTab('capture');await on('Keys');await check(sel(1).selectedOptions[0].text==='Keys','still selected')}
  await tone();await quiet('after page changes');await info({clear:true});showTab('playback');await free('Keys');await check(/all notes off/i.test((await info()).other),'notes are switched off before the track is given back: '+(await info()).other);showTab('capture');await on('Keys');
  // a page change while a note is still playing, at every moment of it, reaches the plug-in as soon as the note is over
  for(const wait of [0,20,60,150,300,460,500,520,540,560,600]){$('aTest').click();await pause(wait);showTab('fx');await until(async()=>!(await info()).phase&&!(await info()).capture,'the plug-in follows after '+wait+' ms');await check(activeTab==='fx','still there');await free('Keys');showTab('capture');await on('Keys')}
  // a test note at once, while the route is still being made
  showTab('mod');await free('Keys');showTab('capture');await tone();await on('Keys');
  // a run gives the route back, the next one makes it again
  for(const [k,v] of [['aLow',48],['aHigh',48],['aHold',.2],['aTail',.1],['aGap',0]])await set(k,v);await layers(100);
  await click(button('Start sampling','#aActions'));await until(async()=>(await info()).zones===1,'sampled from Live',30000);await free('Keys');await settled();
  q('.sam-tab[data-tab=capture]').click();await pause(80);await dialog('Keep it & capture chords');await on2('Keys');
  async function on2(name){await until(async()=>q('#c13route')?.textContent==='Connected \u2022 '+name&&await routed(name),'chords connected to '+name+' ('+q('#c13route')?.textContent+')')}
  await layout('chords through Live');for(let i=0;i<4;i++){await type(cell(i,6),.3);await type(cell(i,7),.1)}await view('keys');await type(field('Passes'),1);await layers(100);await type(field('Gap s'),.1);await settled();
  await info({clear:true});await click('▶ Chord');await until(async()=>(await info()).sounding===5,'a chord through Live');await click('Stop');await until(async()=>!(await info()).phase,'stopped');await quiet('stopped');await on2('Keys');
  await click('Sample all');await dialog('Sample and replace');await until(()=>S.chordRun?.take>=2,'recording');await click('Cancel');await until(async()=>!(await info()).phase,'cancelled');await free('Keys');await until(()=>q('#c13route').textContent.startsWith('Ready \u2022 Keys'),'says it will reconnect: '+q('#c13route').textContent);await quiet('cancelled');await check((await info()).zones===1,'the old bank stays');await host('shot',{name:'35-live-ready-ion'});
  await info({clear:true});await click('▶ Chord');await until(async()=>(await info()).sounding===5,'the next preview reconnects by itself');await click('Stop');await until(async()=>!(await info()).phase,'stopped');
  await click('Sample all');await dialog('Sample and replace');await until(async()=>(await info()).zones===4,'and so does sampling',40000);await until(()=>activeTab==='map','Multisample');await free('Keys');await settled();
  q('.sam-tab[data-tab=capture]').click();await pause(80);await dialog('Discard & continue');groupChoice.capture=3;showSubgroups('capture');await click('Notes','#c13mode');await on('Keys');await log('  Live: leaving, returning, previews and runs');

  // Live is busy for longer than the script waits
  await live({op:'freeze',seconds:5.5});await pause(6500);await on('Keys');await tone();
  // the Set changes
  await live({op:'add',name:'New'});await until(()=>[...sel(1).options].some(o=>o.text==='New'),'new tracks appear');await on('Keys');await check(sel(1).selectedOptions[0].text==='Keys','the choice is found by name');
  await live({op:'rename',name:'Keys',to:'Pianos'});await until(()=>/^Not connected .* Keys is missing/.test(line()),'a missing track is reported: '+line());await check($('aPort').value===''&&sel(1).selectedOptions[0].text.includes('not available'),'and is not shown as connected');await info({clear:true});await click($('aTest'));await pause(500);await check(!(await info()).notes.length&&!(await info()).phase,'nothing is played into the void');
  await live({op:'rename',name:'Pianos',to:'Keys'});await on('Keys');
  await live({op:'input',name:'Keys',to:'All Ins'});await until(()=>/changed in Live/.test(line()),'a new input chosen by hand: '+line());showTab('mod');await pause(300);showTab('capture');await pause(1500);await check((await lives()).tracks.Keys[0]==='All Ins'&&/changed in Live/.test(line()),'is kept after leaving Capture and returning: '+line());await tone();await on('Keys');
  await live({op:'output',name:'Keys',to:'Ext. Out'});await until(()=>/changed in Live/.test(line()),'a change by hand is respected: '+line());await pause(1200);await check(!(await routed('Keys')),'and not fought');await click(button('Apply',null)||[...row().querySelectorAll('button')].find(b=>b.textContent==='Apply'));await until(()=>/both track outputs on Main/.test(line()),'explains why it cannot: '+line());await live({op:'output',name:'Keys',to:'Main'});await pause(100);await click([...row().querySelectorAll('button')].find(b=>b.textContent==='Apply'));await on('Keys');
  await live({op:'restart'});await until(()=>!line().startsWith('Connected'),'Live restarts');await on('Keys');await tone();
  await live({op:'owner'});await until(async()=>!(await routed('Keys')),'another TG Capture takes the route');await on('Keys');
  // Restore means: leave it alone
  const press=t=>click([...row().querySelectorAll('button')].find(b=>b.textContent===t));await press('Restore');await free('Keys');showTab('mod');await pause(200);showTab('capture');await pause(1500);await check(!(await routed('Keys'))&&line().startsWith('Ready'),'Restore stays: '+line());await tone();await on('Keys');
  await log('  Live: busy, renamed, restarted, changed and restored');

  // hardware keeps working on its own
  await pick(0,'External');await free('Keys');await set('aPort','synth');await info({clear:true});await click($('aTest'));await until(async()=>(await info()).notes.length===1,'hardware test note');await until(async()=>!(await info()).phase,'ended');await check((await info()).port==='synth'&&!(await info()).sounding,'on the hardware port');
  showTab('mod');await pause(200);showTab('capture');await pause(1000);await check(!(await routed('Keys'))&&$('aPort').value==='synth','hardware stays selected and Live is left alone');
  await layers(100);await click(button('Start sampling','#aActions'));await until(async()=>(await info()).zones===1,'hardware sampling');await until(()=>activeTab==='map','Multisample');await settled();q('.sam-tab[data-tab=capture]').click();await pause(80);await dialog('Discard & continue');groupChoice.capture=3;showSubgroups('capture');await settled();await check($('aPort').value==='synth','hardware is remembered');
  await pick(0,'Ableton');await on('Keys');await pick(1,'Pad');await on('Pad');await free('Keys');await check($('aTitle').value==='Pad','the name follows: '+$('aTitle').value);await tone();await quiet('changed instrument');await log('  hardware and Live side by side');
  await host('save',{name:'live'});await host('reopen',{checks})
 },async()=>{
  await until(()=>q('#bootStatus').textContent==='Engine ready','engine');groupChoice.capture=3;showSubgroups('capture');
  const line=()=>[...all('.routeStatus11')].find(visible)?.textContent||'',tracks=async()=>(await info()).live.tracks,connected=name=>until(async()=>line()==='Connected \u2022 '+name&&(await tracks())[name][0]==='TG Capture J12','connected to '+name+' ('+line()+')');
  await connected('Pad');await check($('aPort').value==='@live11','a reopened editor connects again');await info({clear:true});await click($('aTest'));await until(async()=>(await info()).notes.length===1,'and plays');await until(async()=>!(await info()).phase,'ended');
  const s=[...all('.route11')].find(visible).querySelectorAll('select')[1];s.value=[...s.options].findIndex(o=>o.text==='Keys');s.onchange();await connected('Keys');await host('load',{name:'live'});await until(()=>S.stateLoads===1,'project');await connected('Pad');await check((await tracks()).Keys.join()==='All Ins,Main,1','project recall chooses its own instrument, and the other track is free');
  await host('live',{do:{op:'quit'}});await until(()=>/disconnected|Waiting/.test(line()),'Live has gone: '+line());await check($('aPort').value==='','nothing pretends to be connected');await info({clear:true});await click($('aTest'));await pause(400);await check(!(await info()).phase&&!(await info()).notes.length,'and nothing plays');
  await host('liveStart');await connected('Pad');await check(!window.editorErrors.length,'no page errors');await log('  Live: editor reopened, project recalled, Live restarted');
  await host('exit',{text:'Editor passed '+checks+' checks in the real plug-in window',code:0})
 }];
 try{await parts[window.testPart]()}catch(e){await fail(e.message+' '+(e.stack||'').slice(0,300))}
})();0
