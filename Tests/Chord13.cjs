// J13 chord logic in the editor page, without a browser. The same rows go to the C++ planner.
const fs=require('fs'),assert=require('node:assert/strict'),path=require('path');
const html=fs.readFileSync(path.join(__dirname,'../Source/Alloy.html'),'utf8');
const a=html.indexOf('// ---- J13 chord core'),b=html.indexOf('// ---- end of J13 chord core');assert(a>0&&b>a);
const K=new Function(html.slice(a,b)+';return CHORD13')();let checks=0;
const eq=(x,y,m)=>{checks++;assert.deepEqual(x,y,m)},ok=(x,m)=>{checks++;assert(x,m)};
for(const m of html.matchAll(/<script>([\s\S]*?)<\/script>/g)){new Function(m[1]);checks++}
const v=r=>K.voicing(r),same=(x,y)=>JSON.stringify(x)===JSON.stringify(y);
// The golden progression, against numbers from the brief.
const mist=K.defaults();
eq(mist.rows.map(v),[[62,65,69,72,76],[58,62,65,69],[53,57,60,64],[60,64,67,74]]);eq(mist.rows.map(K.chordName),['Dm9','Bbmaj7','Fmaj7','Cadd9']);eq(mist.mode,'notes');
eq([K.note(60),K.note(48),K.note(59),K.note(0),K.note(127)],['C3','C2','B2','C-2','G8']);
// The approved study and the editor agree on every starter progression and chord shape they share.
const study=fs.readFileSync(path.join(__dirname,'../docs/j13/TG-Capture-J13-ION.html'),'utf8').split('<script>')[1];
const S=new Function(study.slice(study.indexOf('const names='),study.indexOf('let song='))+';return {types,songs,voice}')();
for(const [t,iv] of Object.entries(S.types))eq(K.types[t][1],iv,t);
eq(K.seeds.length,Object.keys(S.songs).length);ok(K.seeds.every(s=>s.style==='Sketches'));Object.entries(S.songs).forEach(([title,text],i)=>{eq(title.startsWith(K.seeds[i].name),true);eq(K.seeds[i].rows.map(r=>r.root+r.type).join(' '),text.split(' ').map(t=>+t.slice(0,2)+t.slice(2)).join(' '))});
for(const t of Object.keys(S.types))for(let inv=0;inv<S.types[t].length;inv++)for(const wide of [false,true])eq(v(K.row(55,t,{inv,wide})),S.voice({root:55,type:t,inv,wide},0),t+inv+wide);
// Every shape, root, inversion and spread: rising, no repeats, same pitch classes, planner-sized.
for(const [t,[,iv]] of Object.entries(K.types))for(const root of [24,59,80])for(let inv=0;inv<iv.length;inv++)for(const wide of [false,true])for(const bass of [-1,0,7]){
 const n=v(K.row(root,t,{inv,wide,bass}));ok(new Set(n).size===n.length&&n.length<=16);ok(n.every((x,i)=>!i||x>n[i-1]));
 eq([...new Set((bass<0?n:n.slice(1)).map(K.pc))].sort(),[...new Set(iv.map(x=>K.pc(root+x)))].sort());if(bass>=0)ok(K.pc(n[0])===bass&&n[1]-n[0]<=12)}
// Learned chords keep their pitches and order, through roots, saving and voice leading.
const learned=K.learnedRow([67,50,60,65]);eq(v(learned),[67,50,60,65]);eq(K.chordName(learned),'G7sus4');eq(v(K.setRoot(learned,learned.root+2)),[69,52,62,67]);
eq(K.identify([62,65,69,72,76]).name,'Dm9');eq(K.identify([60,64,67]).name,'Cmaj');eq(K.identify([64,67,72]).name,'Cmaj');eq(K.identify([60]),null);eq(K.identify([60,61,62]),null);eq(K.chordName(K.learnedRow([60,61,62])),'Custom');
// Voice leading: smaller moves, same chords, never touches locked or learned rows, and gives the same answer twice.
const travel=rows=>rows.slice(1).reduce((s,r,i)=>{const p=v(rows[i]);return s+v(r).reduce((q,n)=>q+Math.min(...p.map(x=>Math.abs(x-n))),0)},0);
for(const s of K.seeds){const out=K.voiceLead(s.rows);eq(out.map(K.chordName),s.rows.map(K.chordName));eq(v(out[0]),v(s.rows[0]));ok(travel(out)<=travel(s.rows),s.name);ok(same(K.voiceLead(s.rows),out));ok(out.every(r=>v(r).every(n=>n>=0&&n<=127)))}
{const rows=[K.row(62,'m9'),K.row(40,'maj7',{lock:true}),learned,K.row(90,'maj')];const out=K.voiceLead(rows);ok(same(out[1],rows[1])&&same(out[2],rows[2])&&!same(out[3],rows[3]))}
eq([K.row(60,'m7'),K.row(60,'7'),K.row(60,'maj'),K.row(60,'m9')].map(r=>K.colour(r).type),['m9','9','maj9','m11']);eq([K.row(60,'m11'),K.row(60,'13')].map(r=>K.simplify(r).type),['min','maj']);ok(K.colour(learned)===learned&&K.simplify({...K.row(60,'m9'),lock:true}).type==='m9');
{const r=K.simplify(K.row(60,'m9',{inv:4}));ok(r.inv<=2)}
// Generators.
eq(K.sameType('m9',48,60,3).map(K.chordName),['Cm9','Ebm9','F#m9','Am9','Cm9']);eq(K.diatonic(57,'minor',4,'1 6 3 7').map(K.chordName),['Am7','Fmaj7','Cmaj7','G7']);eq(K.diatonic(60,'major',3,'1,5 6-4').map(K.chordName),['Cmaj','Gmaj','Amin','Fmaj']);eq(K.diatonic(57,'harmonic',4,'7 1').map(K.chordName),['Abdim7','AmMaj7']);
for(const x of ['','0','8','x','1 9'])eq(K.diatonic(57,'minor',4,x),null);
for(const s of Object.keys(K.scales))for(const size of [3,4,5]){const rows=K.diatonic(48,s,size,'1 2 3 4 5 6 7');ok(rows.length===7);for(const r of rows)ok(v(r).every(n=>K.scales[s].includes(K.pc(n-48))),s+size)}
// Search.
const find=q=>K.search(K.seeds,q).map(x=>x.name);eq(find({text:'m11'}),['Forgotten Satellites','Inner Space','Lost Frequencies']);eq(find({text:'deep house'}),['Basement']);eq(find({text:'B♭maj7 dm9'}),['Bristol Mist']);eq(find({text:'zzz'}),[]);eq(find({text:'liquid'}),['Reflections']);eq(find({key:0,scale:'minor'}),['Midnight Transmission','Lost Frequencies','Motor City']);eq(find({chord:'m11'}),['Forgotten Satellites','Inner Space','Lost Frequencies']);eq(find({mood:'dark'}),[]);eq(find({only:['tg-0002']}),['Midnight Transmission']);eq(find({length:3}),[]);eq(find({}).length,14);
// The request for the plug-in: exact notes, bass as a pitch, hand-picked keys in pass order, one chord for the range mappings.
{const q=K.request({...mist,rows:[{...mist.rows[0],bass:7},...mist.rows.slice(1)]},{port:'p'});eq(q.port,'p');eq(q.chord.rows[0].notes,[55,62,65,69,72,76]);eq(q.chord.rows[0].bass,55);eq(q.levels,[32,80,127]);ok(!('overrides' in q.chord));eq(q.chord.passes,3)}
{const c={...mist,rows:mist.rows.map((r,i)=>i===1?{...r,keys:{0:50,2:90}}:r),set:{...mist.set}};eq(K.request(c).chord.overrides,[-1,50,-1,-1,-1,-1,-1,-1,-1,90,-1,-1]);c.set.mapping=4;ok(K.request(c).chord.overrides.length===12);c.set.mapping=5;c.sel=2;const q=K.request(c).chord;ok(q.rows.length===1&&q.rows[0].name==='Fmaj7'&&q.passes===1&&!q.overrides)}
// velocity layers: each count keeps its own values, and old projects only have the text
{const l=K.layers();eq(l,{1:[100],2:[64,127],3:[32,80,127],count:3});eq(K.layers(null,'20,90'),{...l,2:[20,90],count:2});eq(K.layers({count:1,1:[77],2:[5,6]},'77'),{1:[77],2:[5,6],3:[32,80,127],count:1});
 for(const bad of ['','80,32','0','1,2,3,4','x','128','1.5'])eq(K.layers(null,bad),l);for(const bad of [[90,20],[1,2],'no',[0,5,9],[1,2,128],[1,1,2]])eq(K.layers({count:3,3:bad})[3],[32,80,127]);eq(K.layers({count:9}).count,3);
 K.layers()[3][0]=1;eq(K.layers()[3][0],32);eq([K.fitLayer([32,80,127],0,200),K.fitLayer([32,80,127],1,1),K.fitLayer([32,80,127],1,127),K.fitLayer([32,80,127],2,0),K.fitLayer([50],0,0),K.fitLayer([50],0,500)],[79,33,126,81,1,127]);
 const old=K.load({...K.save(K.defaults()),set:{levels:'40,100'}});eq(old.set.levels,'40,100');eq(old.set.layers.count,2);eq(K.load(K.save(old)).set.layers,old.set.layers)}
eq(K.levels('32, 80,127'),[32,80,127]);eq(K.levels('32,,x,1.5'),[32,0,0,0]);
// Saved state: exact round trip, notes always win, and damage never breaks the editor.
const rich={...mist,mode:'chords',view:'keys',sel:2,rows:[...mist.rows,learned,K.row(50,'m9',{inv:2,wide:true,bass:9,hold:.3,strum:20,lock:true,keys:{0:70,7:71}})]};
eq(K.load(JSON.parse(JSON.stringify(K.save(rich)))),rich);
{const s=JSON.parse(JSON.stringify(K.save(mist)));s.rows[0].notes=[62,65,69,72,77];eq(v(K.load(s).rows[0]),[62,65,69,72,77]);s.rows[1].type='from the future';eq(v(K.load(s).rows[1]),[58,62,65,69])}
for(const x of [null,1,'x',[],{},{v:2,rows:[]},{v:1},{v:1,rows:'x'},{v:1,rows:[]},{v:1,rows:[null,{},{notes:[]},{notes:[200]},{notes:[60,60]},{type:'custom'}]}])eq(K.load(x),null);
{let seed=7;const rnd=n=>{seed=(seed*16807)%2147483647;return seed%n},junk=[null,-1,1e9,NaN,'x',{},[],true,.5];
 for(let i=0;i<4000;i++){const s=JSON.parse(JSON.stringify(K.save(rich)));for(let j=0;j<4;j++){const at=[s,s.set,s.rows[rnd(6)]][rnd(3)];if(!at)continue;const k=Object.keys(at);at[k[rnd(k.length)]]=junk[rnd(junk.length)];if(!Array.isArray(s.rows)||!s.set||typeof s.set!=='object')break}
  const c=K.load(s);if(!c)continue;const q=K.request(c);ok(q.chord.rows.every(r=>r.notes.length>0&&r.notes.length<=17&&r.notes.every(Number.isInteger)&&Number.isInteger(r.root)));ok(same(K.load(JSON.parse(JSON.stringify(K.save(c)))),c))}}
// Review 3: a saved progression keeps its key layout. Reading it back is strict, and the user picks which layout to use.
{const mine={...mist,name:'Mine',sel:1,rows:mist.rows.map((r,i)=>({...r,keys:{0:40+i*7,1:90-i}})),set:{...mist.set,passes:2,mapping:4,transpose:3,start:-1,interval:7,direction:1,first:20,pitch:12,comp:true,levels:'100',gap:2}};
 const file=()=>JSON.parse(JSON.stringify(K.progression(mine))),item=d=>{const rows=K.load({v:1,rows:d.rows}).rows;return {name:'Mine',rows,layout:K.readLayout(d,rows)}};
 const it=item(file()),now={...K.defaults(),name:'Now',rows:K.seeds[1].rows.map((r,i)=>i===2?{...r,keys:{0:99}}:r)};
 const back=K.place(now,it,true);eq(K.request(back).chord.overrides,K.request(mine).chord.overrides);eq(K.request(back).chord.overrides,[40,47,54,61,90,89,88,87]);
 eq({...back.set,levels:0,gap:0},{...mine.set,levels:0,gap:0});eq([back.set.levels,back.set.gap,back.sel,back.name],[now.set.levels,now.set.gap,1,'Mine']); // velocities and gap stay as they are
 const keep=K.place(now,it,false);eq(keep.set,now.set);eq(keep.rows.map(r=>r.keys),[{},{},{0:99},{}]);eq(keep.rows.map(v),mine.rows.map(v)); // the third chord keeps the third key
 ok(!K.sameKeys(back,keep));ok(K.sameKeys(K.place(mine,it,true),K.place(mine,it,false))); // nothing to ask when both are the same
 const custom=K.place(mine,{name:'x',rows:K.seeds[3].rows},false);eq(custom.set.mapping,4);eq(K.request(custom).chord.overrides,K.request(mine).chord.overrides); // loading never drops a custom mapping
 eq(K.readLayout({v:1,rows:mist.rows},mist.rows),null); // saved before layouts existed
 const damage=change=>{const d=file();change(d);const l=item(d).layout;ok(l&&l.problem&&!l.set,JSON.stringify(l));return l.problem};
 ok(damage(d=>{d.rows[2].keys[1]=128}).includes('chord 3'));ok(damage(d=>{delete d.rows[1].keys[1]}).includes('Chord 2 has no saved key for pass 2'));
 for(const bad of [-1,128,60.5,'60',null,NaN,{}])damage(d=>{d.rows[0].keys[0]=bad});
 for(const bad of [null,[],'x',5])damage(d=>{d.rows[0].keys=bad});for(const bad of ['8','-1','x','00'])damage(d=>{d.rows[0].keys[bad]=60});
 for(const bad of [null,5,'x',[],{},{v:2,sel:0,set:{}}])damage(d=>{d.layout=bad});
 for(const k of Object.keys(file().layout.set))for(const bad of [undefined,null,'1',1.5,9999,-9999])damage(d=>{d.layout.set[k]=bad});
 for(const bad of [-1,4,'0',null])damage(d=>{d.layout.sel=bad});for(const m of [0,4])ok(damage(d=>{d.layout.set.mapping=m;d.rows.splice(1,0,{type:'broken'})}).includes('damaged'));
 for(const [i,m] of K.mappings.entries()){const c={...mist,set:{...mist.set,mapping:i,passes:i>4?1:3},rows:mist.rows.map((r,j)=>i===4?{...r,keys:{0:j,1:20+j,2:40+j}}:r)},d=JSON.parse(JSON.stringify(K.progression(c)));eq(K.request(K.place(now,item(d),true)).chord,K.request(c).chord,m)}}
// Review 3b: Root range and Across keys sample only the selected chord, so there the selection is part of the layout.
{const at=(mapping,sel,rows=mist.rows)=>({...mist,rows,sel,set:{...mist.set,mapping,passes:1}}),item=c=>{const d=JSON.parse(JSON.stringify(K.progression(c))),rows=K.load({v:1,rows:d.rows}).rows;return {name:c.name,rows,layout:K.readLayout(d,rows)}},sent=c=>K.request(c).chord.rows.map(r=>r.name);
 for(const m of [0,1,2,3,4,5,6])for(let saved=0;saved<4;saved++)for(let now=0;now<4;now++){
  const x=item(at(m,saved)),c=at(m,now),a=K.place(c,x,true),b=K.place(c,x,false),one=m>4;
  eq(K.sameKeys(a,b),!one||saved===now,K.mappings[m]+' '+saved+' '+now);
  ok(!K.sameKeys(a,b)||same(K.request(a),K.request(b))); // "same" always means the same capture
  if(one){eq(sent(a),[K.chordName(mist.rows[saved])]);eq(sent(b),[K.chordName(mist.rows[now])])}}
 eq([K.sameKeys(at(5,2),at(5,0)),K.sameKeys(at(6,2),at(6,0)),K.sameKeys(at(0,2),at(0,0)),K.sameKeys(at(5,2),at(6,2))],[false,false,true,false]); // Fmaj7 against Dm9
 eq(sent(K.place(at(5,3),item(at(0,0,mist.rows.slice(0,2))),false)),['Dm9'])} // a shorter progression has no fourth chord, so its first is used
// Checkpoint 4. Drop voicings: the same pitch classes, one note an octave down, and an exact round trip.
for(const [t,[,iv]] of Object.entries(K.types))for(const d of [2,3])for(let inv=0;inv<iv.length;inv++){
 const r=K.row(60,t,{inv,drop:d}),n=v(r),close=v(K.row(60,t,{inv}));eq(n.length,close.length);eq([...new Set(n.map(K.pc))].sort(),[...new Set(close.map(K.pc))].sort());ok(n.every((x,i)=>!i||x>n[i-1]));
 if(iv.length>d){eq(n.filter(x=>!close.includes(x)).length,1);ok(n[0]<close[0]||n.some(x=>!close.includes(x)))}eq(v(K.load(JSON.parse(JSON.stringify(K.save({...mist,rows:[r]})))).rows[0]),n)}
eq(v(K.row(60,'maj7',{drop:2})),[55,60,64,71]);eq(v(K.row(60,'maj7',{drop:3})),[52,60,67,71]);
// Tokens in the library file mean exactly the row they were made from.
for(const x of [{},{inv:2},{wide:true},{drop:3,inv:1},{bass:7},{bass:0,inv:3,wide:true}])for(const t of ['m9','7sus4','69','5'])eq(K.untoken(K.token(K.row(48,t,x)),{}),K.row(48,t,x));
// Keys are found from the notes.
eq(K.keyOf(K.diatonic(57,'minor',4,'1 6 3 7')),{tonic:9,scale:'minor'});eq(K.keyOf(K.diatonic(60,'major',3,'1 4 5 1')),{tonic:0,scale:'major'});eq(K.keyOf(K.diatonic(50,'dorian',4,'1 4 1 7')),{tonic:2,scale:'dorian'});
// Darken: every step really is darker, keeps the root, ends, and leaves locked and learned chords alone.
for(const [a,b] of Object.entries(K.darker)){ok(K.types[a]&&K.types[b],a);ok(K.brightness(b)<K.brightness(a)-1e-9,a+' to '+b)}
for(const t of Object.keys(K.types)){let r=[K.row(60,t)],n=0;for(;n<20;n++){const next=K.darken(r);if(next[0].type===r[0].type)break;ok(next[0].root===60);r=next}ok(n<8,t)}
eq(K.darken(mist.rows).map(K.chordName),['Dm7b5','Bbm7','Fm7','Cmadd9']);eq(K.darken(mist.rows,1).map(K.chordName),['Dm9','Bbm7','Fmaj7','Cadd9']);
// Every variation tool: input untouched, same answer for the same seed, valid notes, hand-picked keys kept in place.
{const mixed=[K.row(62,'m9',{keys:{0:70}}),K.row(58,'maj7',{lock:true,keys:{0:71}}),{...learned,keys:{0:72}},K.row(55,'7b9',{bass:7,keys:{0:73}}),K.row(50,'5',{keys:{0:74}}),K.row(48,'13r',{bass:0,wide:true,keys:{0:75}})],frozen=JSON.stringify(mixed);let changed=0,wildest=0;
 for(let seed=1;seed<=400;seed++)for(const level of [0,1,2])for(const count of [1,3,6]){
  const a=K.mutate(mixed,level,count,seed),b=K.mutate(mixed,level,count,seed);eq(a,b);eq(JSON.stringify(mixed),frozen);eq(a.length,6);ok(same(a[1],mixed[1])&&same(a[2],mixed[2]),'locked or learned chord changed');eq(a.map(r=>r.keys[0]),[70,71,72,73,74,75]);
  ok(a.every(r=>v(r).every(n=>n>=0&&n<=127)&&new Set(v(r)).size===v(r).length&&r.root>=0&&r.inv<(r.type==='custom'?r.base.length:K.types[r.type][1].length)));
  const n=a.filter((r,i)=>K.chordName(r)+v(r)!==K.chordName(mixed[i])+v(mixed[i])).length;ok(n>=1&&n<=2*count,'changed '+n);if(level===0)ok(a.every((r,i)=>r.root===mixed[i].root),'gentle keeps the roots');changed+=n;wildest=Math.max(wildest,n);eq(K.load(JSON.parse(JSON.stringify(K.save({...mist,rows:a})))).rows,a)}
 ok(new Set(Array.from({length:50},(_,i)=>K.chords({rows:K.mutate(mist.rows,2,4,i+1)}))).size>40,'seeds differ');ok(wildest>3);
 for(let seed=1;seed<=300;seed++)for(const amount of [0,1,2]){
  const h=K.humanise(mixed,amount,seed),[ms,percent]=K.feels[amount];eq(h,K.humanise(mixed,amount,seed));eq(JSON.stringify(mixed),frozen);eq(h[1],mixed[1]);eq(h.map(v),mixed.map(v)); // learned chords are humanised, but keep their notes and order
  for(const [i,r] of h.entries())if(i!==1){eq([r.late.length,r.soft.length],[v(r).length,v(r).length]);eq(r.late[0],0);eq(Math.min(...r.soft),0);ok(r.late.every(x=>Number.isInteger(x)&&x>=0&&x<=ms)&&r.soft.every(x=>Number.isInteger(x)&&x>=0&&x<=percent))}
  const c={...mist,rows:h};eq(K.load(JSON.parse(JSON.stringify(K.save(c)))),c);eq(K.request(c).chord.rows.map(r=>r.late),h.map(r=>r.late));eq(h.map(K.plainRow),mixed)}
 const short=K.row(60,'m9',{hold:.1,strum:20});ok(K.humanise([short],2,1)[0]===short);const flat=K.humanise([K.row(60,'m9',{strum:0})],2,5)[0];eq(Math.min(...flat.late),0);ok(Math.max(...flat.late)>0);
 ok(!('late' in K.request({...mist,rows:[{...K.row(60,'m7'),late:[0,1],soft:[0,0]}]}).chord.rows[0]),'values for another chord are never sent');ok(!('late' in K.request(mist).chord.rows[0]));
 for(const bad of [[0,1,2,3],[0,1,2,3,201],[0,1,2,3,-1],[0,1,2,3,.5],'x',null,{}]){const d=JSON.parse(JSON.stringify(K.save({...mist,rows:K.humanise(mist.rows,1,3)})));d.rows[0].late=bad;const l=K.load(d);ok(!l.rows[0].late&&l.rows[1].late);eq(v(l.rows[0]),v(mist.rows[0]))}
 {const d=JSON.parse(JSON.stringify(K.save({...mist,rows:K.humanise(mist.rows,1,3)})));d.rows[0].late=[0,1,2,3];d.rows[0].soft=[0,1,2,3];ok(!K.load(d).rows[0].late,'a four-note feel on a five-note chord')}}
console.log('Chord editor logic passed '+checks+' checks: voicings, study parity, learning, voice leading, generators, search, saved state, saved keys, darken, humanise and mutate');
