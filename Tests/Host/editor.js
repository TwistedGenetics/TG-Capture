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
  await type(field('Key mapping'),0);await type(field('Velocities'),'80,32');await settled();await check(!plan().ok&&/velocit/.test(message()),'bad velocities are explained');await type(field('Velocities'),'100');await settled();await check(plan().takes===12,'one velocity');await type(field('Velocities'),'32,80,127');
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
  $('aPort').value='synth';$('aPort').dispatchEvent(new Event('change',{bubbles:true}));await view('rows');await info({clear:true});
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
  // ---- Ableton: the same steps as LiveLink.h, with the Remote Script's answers supplied here
  await view('source');const live=x=>window.__JUCE__.backend.emitByBackend('live10',JSON.stringify({one:true,rev:5,owned:false,direct:false,port:'virtual',audio:['Choose return','Pad','Keys'],midi:['Choose instrument','Pad','Keys'],taps:['Track output'],a:0,m:0,t:0,autoMonitor:true,message:'Choose a uniquely named source',...x}));
  live();await pause(200);const route=[...q('#c13view .route11').querySelectorAll('select')];await check(route.length===4,'Live controls are here');route[0].value='1';route[0].onchange();await layout('Ableton source');await check(!visible($('aPort')),'hardware controls step aside');
  route[1].value='2';route[1].onchange();await check(route[1].disabled&&q('#c13view .routeStatus11').textContent.startsWith('Connecting'),'asks Live for the route');await host('live',{rev:6});live({rev:6,owned:true,direct:true,a:2,m:2,message:'Audio \u2022 Keys / TG Capture J12'});await pause(200);await check($('aPort').value==='@live11','Live instrument selected');await layout('Ableton connected');await host('shot',{name:'16-ableton-source-ion'});
  await info({clear:true});await view('rows');await click('▶ Chord');await until(async()=>(await info()).sounding===4,'preview through Live');await check((await info()).port==='virtual','on the Live port');await click('Stop');await until(async()=>!(await info()).phase,'stopped');
  await info({clear:true});await click('Sample all');await dialog('Sample and replace');await until(()=>S.chordRun?.take>=1,'recording from Live');await host('live',{rev:7});await until(async()=>!(await info()).phase,'Live route lost');await settled();await check((await info()).zones===12&&message().includes('Live route lost')&&!(await info()).sounding,'losing the Live route keeps the old bank');
  route[0].value='0';await view('source');const back=q('#c13view .route11 select');back.value='0';back.onchange();$('aPort').value='synth';await view('keys');await log('  Ableton route');await settled();await host('save',{name:'a'});await host('reopen',{checks});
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
  $('aPort').value='synth';$('aLow').value=48;$('aHigh').value=49;$('aStep').value=1;$('aHold').value=.2;$('aTail').value=.1;$('aGap').value=0;$('aLevels').value='100';await info({clear:true});[...$('aActions').children][0].click();await until(async()=>(await info()).zones===2,'the Notes sampler still samples');
  await check((await info()).notes.join()==='48,49','two notes');await until(()=>activeTab==='map','Multisample');await settled();
  for(const t of ['playback','env','filter','slice','map','mod','fx','edit']){showTab(t);await pause(250);await check(!window.editorErrors.length&&q('#studio').dataset.chords==='no'&&visible(q('#wave')),'tab '+t)}
  await host('shot',{name:'30-multisample-ion'});await check(!window.editorErrors.length,'no page errors');
  await host('exit',{text:'Editor passed '+checks+' checks in the real plug-in window',code:0})
 }];
 try{await parts[window.testPart]()}catch(e){await fail(e.message+' '+(e.stack||'').slice(0,300))}
})();0
