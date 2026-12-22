// Turns Library/progressions.txt, written by hand with chord names, into the files the plug-in and reviewers use:
//   Source/ChordBank.txt    every voicing written out, one progression per line
//   Library/manifest.json   exact MIDI notes, tags, key, provenance and a checksum
//   Library/audition.html   plays every progression in a browser and lists the ones to replace
//   Library/REPORT.md       counts, checks and the closest near duplicates (all of them are in near-duplicates.csv)
// node Library/build.cjs writes them. node Library/build.cjs --check fails if they are out of date or any rule is broken.
const fs=require('fs'),path=require('path'),crypto=require('crypto'),at=f=>path.join(__dirname,'..',f);
const html=fs.readFileSync(at('Source/Alloy.html'),'utf8');
const K=new Function(html.slice(html.indexOf('// ---- J13 chord core'),html.indexOf('// ---- end of J13 chord core'))+';return CHORD13')();
const moods='calm dark dreamy driving eerie epic euphoric hopeful mysterious nostalgic playful sad smooth soulful tense warm'.split(' ');
const scales={min:'minor',maj:'major',dor:'dorian',phr:'phrygian',lyd:'lydian',mix:'mixolydian',har:'harmonic',chr:'chromatic'};
const time={AJ:[4,3,12],DJ:[4,2,4],ID:[4,2,10],LD:[4,2,10],TS:[1,1.5,0],OH:[.5,1.5,0],UG:[.5,1.5,4],SG:[.5,1.5,0],DH:[1.5,2,8],CH:[1,1.5,0],DT:[.5,2,0],DB:[.3,4,0],AM:[8,6,30],JZ:[3,2,14],DW:[4,2,14],CN:[6,4,20]};
const wanted={AJ:40,DJ:40,ID:30,LD:40,TS:25,OH:25,UG:30,SG:25,DH:40,CH:20,DT:25,DB:25,AM:35,JZ:40,DW:25,CN:35};
const problems=[],bad=(where,why)=>problems.push(where+': '+why);
const letter={C:0,D:2,E:4,F:5,G:7,A:9,B:11},pitch=t=>K.pc(letter[t[0]]+(t[1]==='#'?1:t[1]==='b'?-1:0));
const alias={'':'maj',m:'min',cl:'cluster'};
function chord(t,where){
 const m=/^([A-G][#b]?)([^/]*)(?:\/([A-G][#b]?))?$/.exec(t);if(!m)return bad(where,'cannot read '+t);
 let type=alias[m[2]]??m[2];if(!K.types[type])return bad(where,'unknown chord '+t);
 return {root:pitch(m[1]),type,bass:m[3]?pitch(m[3]):-1}
}
// ---- voicing. p: root position in parallel. l: close and voice-led. w: open. 2, 3: Drop 2, Drop 3. b: root in the bass, the rest above it.
// Low notes need room, so the smallest interval allowed above a note grows towards the bass.
const room=n=>n<41?12:n<46?7:n<50?5:n<53?3:1;
const clear=a=>a.every((n,i)=>!i||n-a[i-1]>=room(a[i-1]));
const rootless={m9:'m9r',maj9:'maj9r',13:'13r'};
function voice(chords,how,where){
 const out=[];
 for(const [i,c] of chords.entries()){
  const type=how==='b'&&c.bass<0&&rootless[c.type]||c.type,size=K.types[type][1].length,list=[];
  const shape=how==='w'?{wide:true}:'23'.includes(how)&&size>=4?{drop:+how}:{},bass=c.bass>=0?c.bass:how==='b'?c.root:-1;
  for(let root=36+K.pc(c.root);root<78;root+=12)for(let inv=0;inv<(how==='p'?1:size);inv++){
   const r=K.row(root,type,{inv,bass,...shape}),v=K.voicing(r);if(v[0]<33||v.at(-1)>86)continue;list.push([r,v])
  }
  const target=how==='p'?c.type==='5'?47:62:how==='b'?63:how==='w'?62:63,prev=out.at(-1)?.[1];
  const cost=([r,v])=>{
   const top=bass>=0?v.slice(1):v,mid=top.reduce((a,b)=>a+b,0)/top.length,near=(x,y)=>x.reduce((s,n)=>s+Math.min(...y.map(k=>Math.abs(n-k))),0)/x.length;
   const upper=prev&&(out.at(-1)[0].bass>=0?prev.slice(1):prev);
   return (clear(v)?0:500)+Math.max(0,Math.abs(mid-target)-(prev?4:0))*(prev?1.2:1)+(upper?near(top,upper)+near(upper,top)+.4*Math.abs(top.at(-1)-upper.at(-1)):r.inv*.5)
    +(top.length>2&&top.at(-1)-top.at(-2)===1?4:0)+(bass>=0&&v[1]-v[0]<4?6:0)
  };
  list.sort((a,b)=>cost(a)-cost(b));if(!list.length||!clear(list[0][1]))bad(where,'no clear voicing for chord '+(i+1));out.push(list[0])
 }
 return out.map(x=>x[0])
}
// ---- what makes two progressions the same. Pitch level, starting point, voicing and added colour do not count: only how the
// roots and bass move and whether each chord is major, minor, dominant, suspended and so on.
const kind=t=>/^(dim|m7b5)/.test(t)?'d':/^(aug|maj7#5)/.test(t)?'+':/^(7|9)?sus/.test(t)||/^[79]sus/.test(t)?'s':t==='5'?'5':/^q/.test(t)?'q':t==='cluster'?'c':K.types[t][1].includes(3)?'m':K.types[t][1].includes(10)?'7':'M';
function skeleton(chords){
 const tokens=full=>chords.map(c=>[c.root,full?c.type:kind(c.type),c.bass>=0?K.pc(c.bass-c.root):0]).filter((x,i,a)=>!i||x.join()!==a[i-1].join());
 let a=tokens(false);if(a.length<2)a=tokens(true);if(a.length>1&&a[0].join()===a.at(-1).join()&&a.length>2)a=a.slice(0,-1);return a // a loop that returns to its start is the same loop
}
const shifted=(a,k)=>a.map((_,i)=>a[(i+k)%a.length]).map((x,i,b)=>[K.pc(x[0]-b[0][0]),x[1],x[2]].join('')).join(' ');
const canonical=a=>a.map((_,k)=>shifted(a,k)).sort()[0];
function distance(a,b){ // fewest chords to change, add or remove, over every transposition and starting point
 let best=99;for(let k=0;k<b.length;k++)for(const from of a)for(const to of b){
  const d=K.pc(from[0]-to[0]),x=a.map(t=>t.join()),y=b.map((_,i)=>b[(i+k)%b.length]).map(t=>[K.pc(t[0]+d),t[1],t[2]].join());
  let row=[...Array(y.length+1).keys()];for(let i=1;i<=x.length;i++){const next=[i];for(let j=1;j<=y.length;j++)next[j]=Math.min(row[j]+1,next[j-1]+1,row[j-1]+(x[i-1]===y[j-1]?0:1));row=next}
  best=Math.min(best,row[y.length])}
 return best
}
// ---- read the source
const all=[],lines=fs.readFileSync(at('Library/progressions.txt'),'utf8').split('\n');let g=null;const genres=[];
for(const [n,l] of lines.entries()){
 if(!l.trim()||l.startsWith('//'))continue;
 if(l[0]==='#'){const [style,code]=l.slice(2).split(' | ');g={style,code,count:0};genres.push(g);continue}
 const [name,mood,key,how,text,...extra]=l.split(' | '),where='line '+(n+1)+', '+name;if(!text||extra.length){bad(where,'needs five fields');continue}
 const [tonic,scale]=key.split(' '),chords=text.split(' ').map(t=>chord(t,where));if(chords.some(c=>!c))continue;
 const m=mood.split(', ');if(m.length<1||m.length>3||m.some(x=>!moods.includes(x)))bad(where,'unknown mood '+mood);if(!scales[scale]||!(tonic[0] in letter))bad(where,'unknown key '+key);if(!/^[plw23b]$/.test(how))bad(where,'unknown voicing '+how);
 const id=g.code+'-'+String(++g.count).padStart(2,'0'),rows=voice(chords,how,where);
 all.push({id,name,genre:g.style,moods:m,tonic:pitch(tonic),scale:scales[scale],how,text,chords,rows,notes:rows.map(K.voicing),skeleton:skeleton(chords),where})
}
// ---- rules
const sound=v=>[...new Set(v.map(K.pc))].sort((a,b)=>a-b).join()+'/'+K.pc(v[0]); // Em7 and G6 are the same notes
for(const q of genres)if(q.count!==wanted[q.code])bad(q.style,q.count+' progressions, not '+wanted[q.code]);
if(all.length!==500)bad('library',all.length+' progressions, not 500');
const seen=(what,key)=>{const m=new Map;for(const x of all){const k=key(x);if(m.has(k))bad(x.where,'same '+what+' as '+m.get(k).name+' ('+m.get(k).id+'): '+m.get(k).text+'  =  '+x.text);else m.set(k,x)}};
seen('name',x=>x.name.toLowerCase().replace(/[^a-z0-9]/g,''));seen('id',x=>x.id);seen('progression',x=>canonical(x.skeleton));
const sketches=new Map(K.seeds.map(s=>[canonical(skeleton(s.rows.map(r=>({root:K.pc(r.root),type:r.type,bass:-1})))),s.name]));
for(const x of all){
 if(sketches.has(canonical(x.skeleton)))bad(x.where,'same progression as the sketch '+sketches.get(canonical(x.skeleton)));
 if(!/^[A-Za-z0-9 '-]{3,40}$/.test(x.name))bad(x.where,'use plain letters in the name');if(x.chords.length<2||x.chords.length>8)bad(x.where,'use 2 to 8 chords');
 for(const [i,v] of x.notes.entries()){
  if(v.some((n,j)=>n<33||n>86||j&&n<=v[j-1]))bad(x.where,'chord '+(i+1)+' is out of range or out of order');
  const pcs=[...new Set(v.map(K.pc))],root=x.chords[i].root,want=K.types[x.rows[i].type][1].map(t=>K.pc(t+root));if(!want.every(p=>pcs.includes(p)))bad(x.where,'chord '+(i+1)+' lost a note')
 }
 x.notes.forEach((v,i)=>{const j=(i+1)%x.notes.length;if(j!==i&&sound(v)===sound(x.notes[j])&&JSON.stringify(x.chords[i])!==JSON.stringify(x.chords[j]))bad(x.where,'chords '+(i+1)+' and '+(j+1)+' have different names but sound the same')});
 const inKey=x.scale==='chromatic'?1:x.notes.flat().filter(n=>K.scales[x.scale].includes(K.pc(n-x.tonic))).length/x.notes.flat().length;x.inKey=inKey;
 if(inKey<.6)bad(x.where,'only '+Math.round(100*inKey)+'% of the notes are in '+K.pcName(x.tonic)+' '+x.scale);
 if(!x.chords.some(c=>c.root===x.tonic||c.bass===x.tonic)&&x.scale!=='chromatic')bad(x.where,'never reaches its own tonic');
}
const near=[];for(let i=0;i<all.length;i++)for(let j=0;j<i;j++){const a=all[i],b=all[j],m=Math.max(a.skeleton.length,b.skeleton.length);if(m<4||Math.abs(a.skeleton.length-b.skeleton.length)>1)continue;const d=distance(a.skeleton,b.skeleton);if(d===1)near.push({a,b,d,like:1-d/m})}
near.sort((x,y)=>y.like-x.like||(x.b.id<y.b.id?-1:1));
module.exports={K,all,near,problems,skeleton,canonical,distance,chord,voice,kind,moods,genres,wanted};
if(require.main!==module)return; // used by Tests/Library13.cjs
// ---- write
const bank='// Generated by Library/build.cjs from Library/progressions.txt. Do not edit.\n// @code|genre|hold s|tail s|strum ms, then id|name|moods|tonic|scale|chords as root, type and optional ~inversion ~w open ~d drop ~/bass\n'+genres.map(q=>['@'+q.code,q.style,...time[q.code]].join('|')+'\n'+all.filter(x=>x.genre===q.style).map(x=>[x.id,x.name,x.moods.join(),x.tonic,x.scale,x.rows.map(K.token).join(' ')].join('|')+'\n').join('')).join('');
const provenance={author:'Claude (Anthropic), for Twisted Genetics',date:'2026-12-22',method:'Chord sequences, names and tags were written by hand for this library, one at a time, as chord names in Library/progressions.txt. Voicings were then computed by Library/build.cjs.',
 sources:'No MIDI pack, chord library, transcription or recording was used as a source.',limits:'Chord progressions are a shared musical vocabulary, so similar sequences may exist in published music. No search of published music was made. Nobody has listened to the library yet.',excluded:'The 14 sketches from the approved study are separate and not counted.'};
const manifest=JSON.stringify({library:'TG Capture chord progressions',version:1,count:all.length,sha256:crypto.createHash('sha256').update(bank).digest('hex'),provenance,genres:genres.map(q=>({code:q.code,genre:q.style,count:q.count,hold:time[q.code][0],tail:time[q.code][1],strum:time[q.code][2]})),
 progressions:'@'},null,1).replace('"@"','[\n'+all.map(x=>'  '+JSON.stringify({id:x.id,name:x.name,genre:x.genre,moods:x.moods,key:K.pcName(x.tonic)+' '+x.scale,chords:x.rows.map(K.chordName),notes:x.notes})).join(',\n')+'\n ]')+'\n';
const hist=f=>{const m={};for(const x of all)for(const k of [f(x)].flat())m[k]=(m[k]||0)+1;return Object.entries(m).sort((a,b)=>b[1]-a[1])},table=(h,rows)=>'| '+h.join(' | ')+' |\n|'+h.map(()=>'---').join('|')+'|\n'+rows.map(r=>'| '+r.join(' | ')+' |\n').join('');
const strong=near.filter(x=>x.like>.82),chordsTotal=all.reduce((n,x)=>n+x.rows.length,0),moves=all.flatMap(x=>x.notes.slice(1).map((v,i)=>v.reduce((s,n)=>s+Math.min(...x.notes[i].map(k=>Math.abs(n-k))),0)/v.length));
const report=`# Chord library report

Written by \`node Library/build.cjs\`. The rules below stop the build, so this file only exists for a library that passes them.

- **${all.length} progressions**, ${chordsTotal} chords, ${genres.length} genres. The 14 study sketches are not counted.
- **0 duplicates.** Two progressions count as the same if they match after ignoring key, starting chord, voicing, inversion and added colour. For example, Dm Bb F and Em9 Cmaj7 G/B are compared by how their roots and bass move and by chord family.
- **Range:** every note is from ${K.note(Math.min(...all.flatMap(x=>x.notes.flat())))} to ${K.note(Math.max(...all.flatMap(x=>x.notes.flat())))}, so the default three octave passes always fit.
- **Low notes** are spaced: at least an octave above notes below F1, a fifth below A#1, a fourth below D2 and a minor third below F2.
- **Key:** on average ${Math.round(100*all.reduce((n,x)=>n+x.inKey,0)/all.length)}% of the notes belong to the stated scale, never less than 60%. Parallel progressions are marked chromatic.
- **Average movement** between chords: ${(moves.reduce((a,b)=>a+b,0)/moves.length).toFixed(1)} semitones per note.
- **Not done:** nobody has listened to it. Use \`Library/audition.html\` to hear every progression and mark any to replace.

## Genres

${table(['Code','Genre','Count'],genres.map(q=>[q.code,q.style,q.count]))}
## Length, mood and scale

${table(['Chords','Progressions'],hist(x=>x.rows.length).sort((a,b)=>a[0]-b[0]))}
${table(['Mood','Progressions'],hist(x=>x.moods))}
${table(['Scale','Progressions'],hist(x=>x.scale))}
## Near duplicates for review

These pairs are one chord apart: changing, adding or removing one chord would make them the same, over any key and starting point. The ${strong.length} listed here have six or more chords in the longer one, so they are the closest. All ${near.length} pairs, including short progressions where sharing three of four chords is common, are in \`Library/near-duplicates.csv\`.

${table(['First','Second','First chords','Second chords'],strong.map(({a,b})=>[b.id+' '+b.name,a.id+' '+a.name,b.text.replace(/\|/g,'/'),a.text]))}`;
if(problems.length){console.error(problems.join('\n')+'\n'+problems.length+' problems. Nothing written.');process.exit(1)}
const audition=fs.readFileSync(at('Library/audition.src.html'),'utf8').replace('/*DATA*/[]',()=>'[\n'+all.map(x=>JSON.stringify([x.id,x.name,x.genre,x.rows.map(K.chordName),x.notes,K.pcName(x.tonic)+' '+x.scale+', '+x.moods.join(', ')])).join(',\n')+'\n]');
const files={'Library/audition.html':audition,'Source/ChordBank.txt':bank,'Library/manifest.json':manifest,'Library/REPORT.md':report,'Library/near-duplicates.csv':'First,Name,Chords,Second,Name,Chords,Chords in the longer one\n'+near.map(({a,b})=>[b.id,'"'+b.name+'"',b.text,a.id,'"'+a.name+'"',a.text,Math.max(a.skeleton.length,b.skeleton.length)].join()+'\n').join('')};
if(process.argv.includes('--check')){for(const [f,t] of Object.entries(files))if(!fs.existsSync(at(f))||fs.readFileSync(at(f),'utf8')!==t){console.error(f+' is out of date. Run node Library/build.cjs');process.exit(1)}}
else for(const [f,t] of Object.entries(files))fs.writeFileSync(at(f),t);
console.log(`Library passed: ${all.length} progressions, ${genres.length} genres, 0 duplicates, ${strong.length} near duplicates listed`);
