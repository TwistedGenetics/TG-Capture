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
eq(K.seeds.length,Object.keys(S.songs).length);Object.entries(S.songs).forEach(([title,text],i)=>{eq(title.startsWith(K.seeds[i].name),true);eq(K.seeds[i].rows.map(r=>r.root+r.type).join(' '),text.split(' ').map(t=>+t.slice(0,2)+t.slice(2)).join(' '))});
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
const find=q=>K.search(K.seeds,q).map(x=>x.name);eq(find({text:'m11'}),['Forgotten Satellites','Inner Space','Lost Frequencies']);eq(find({text:'deep house'}),['Basement']);eq(find({text:'B♭maj7 dm9'}),['Bristol Mist']);eq(find({text:'zzz'}),[]);eq(find({style:'Liquid DnB'}),['Reflections']);eq(find({key:0,style:'Jungle'}),['Midnight Transmission','Lost Frequencies']);eq(find({only:['tg-0002']}),['Midnight Transmission']);eq(find({length:3}),[]);eq(find({}).length,14);
// The request for the plug-in: exact notes, bass as a pitch, hand-picked keys in pass order, one chord for the range mappings.
{const q=K.request({...mist,rows:[{...mist.rows[0],bass:7},...mist.rows.slice(1)]},{port:'p'});eq(q.port,'p');eq(q.chord.rows[0].notes,[55,62,65,69,72,76]);eq(q.chord.rows[0].bass,55);eq(q.levels,[32,80,127]);ok(!('overrides' in q.chord));eq(q.chord.passes,3)}
{const c={...mist,rows:mist.rows.map((r,i)=>i===1?{...r,keys:{0:50,2:90}}:r),set:{...mist.set}};eq(K.request(c).chord.overrides,[-1,50,-1,-1,-1,-1,-1,-1,-1,90,-1,-1]);c.set.mapping=4;ok(K.request(c).chord.overrides.length===12);c.set.mapping=5;c.sel=2;const q=K.request(c).chord;ok(q.rows.length===1&&q.rows[0].name==='Fmaj7'&&q.passes===1&&!q.overrides)}
eq(K.levels('32, 80,127'),[32,80,127]);eq(K.levels('32,,x,1.5'),[32,0,0,0]);
// Saved state: exact round trip, notes always win, and damage never breaks the editor.
const rich={...mist,mode:'chords',view:'keys',sel:2,rows:[...mist.rows,learned,K.row(50,'m9',{inv:2,wide:true,bass:9,hold:.3,strum:20,lock:true,keys:{0:70,7:71}})]};
eq(K.load(JSON.parse(JSON.stringify(K.save(rich)))),rich);
{const s=JSON.parse(JSON.stringify(K.save(mist)));s.rows[0].notes=[62,65,69,72,77];eq(v(K.load(s).rows[0]),[62,65,69,72,77]);s.rows[1].type='from the future';eq(v(K.load(s).rows[1]),[58,62,65,69])}
for(const x of [null,1,'x',[],{},{v:2,rows:[]},{v:1},{v:1,rows:'x'},{v:1,rows:[]},{v:1,rows:[null,{},{notes:[]},{notes:[200]},{notes:[60,60]},{type:'custom'}]}])eq(K.load(x),null);
{let seed=7;const rnd=n=>{seed=(seed*16807)%2147483647;return seed%n},junk=[null,-1,1e9,NaN,'x',{},[],true,.5];
 for(let i=0;i<4000;i++){const s=JSON.parse(JSON.stringify(K.save(rich)));for(let j=0;j<4;j++){const at=[s,s.set,s.rows[rnd(6)]][rnd(3)];if(!at)continue;const k=Object.keys(at);at[k[rnd(k.length)]]=junk[rnd(junk.length)];if(!Array.isArray(s.rows)||!s.set||typeof s.set!=='object')break}
  const c=K.load(s);if(!c)continue;const q=K.request(c);ok(q.chord.rows.every(r=>r.notes.length>0&&r.notes.length<=17&&r.notes.every(Number.isInteger)&&Number.isInteger(r.root)));ok(same(K.load(JSON.parse(JSON.stringify(K.save(c)))),c))}}
console.log('Chord editor logic passed '+checks+' checks: voicings, study parity, learning, voice leading, generators, search and saved state');
