// The chord library, checked from its finished files without using the build tool's own rules.
const fs=require('fs'),path=require('path'),assert=require('node:assert/strict'),crypto=require('crypto'),{execFileSync}=require('child_process');
const at=f=>path.join(__dirname,'..',f),read=f=>fs.readFileSync(at(f),'utf8');let checks=0;const ok=(x,m)=>{checks++;assert(x,m)},eq=(a,b,m)=>{checks++;assert.deepEqual(a,b,m)};
// The committed files are exactly what the source produces, and the build tool's rules pass.
execFileSync('node',[at('Library/build.cjs'),'--check'],{stdio:'pipe'});checks++;
const html=read('Source/Alloy.html'),K=new Function(html.slice(html.indexOf('// ---- J13 chord core'),html.indexOf('// ---- end of J13 chord core'))+';return CHORD13')();
const text=read('Source/ChordBank.txt'),bank=K.readBank(text),m=JSON.parse(read('Library/manifest.json'));
eq(html.split('<!--CHORDBANK-->').length,2,'one place in the page for the library');ok(/^[\x20-\x7e\n]*$/.test(text)&&!text.includes('<'),'plain ASCII that cannot end the script block');eq(K.readBank('<!--CHORDBANK-->'),[]);
eq(m.sha256,crypto.createHash('sha256').update(text).digest('hex'));eq([m.count,bank.length,m.progressions.length],[500,500,500]);ok(m.provenance.author&&m.provenance.sources&&m.provenance.limits);
// The numbers in the brief.
eq(m.genres.map(g=>[g.genre,g.count]),[['Atmospheric Jungle',40],['Dark Jungle',40],['Intelligent DnB',30],['Liquid DnB',40],['Techstep / Darkstep',25],['Old-school Hardcore',25],['UK Garage',30],['Speed Garage',25],['Deep House',40],['Chicago House',20],['Detroit Techno',25],['Dub Techno',25],['Ambient',35],['Jazz / Neo Soul',40],['Downtempo',25],['Cinematic',35]]);
for(const g of m.genres)eq(bank.filter(x=>x.style===g.genre).length,g.count);
eq(new Set(bank.map(x=>x.id)).size,500);eq(new Set(bank.map(x=>x.name.toLowerCase())).size,500);
// The plug-in's reading of each line gives exactly the notes in the manifest, and they survive being saved with a project.
for(const [i,x] of bank.entries()){const p=m.progressions[i];eq([x.id,x.name,x.style,x.moods],[p.id,p.name,p.genre,p.moods]);eq(x.rows.map(K.voicing),p.notes,x.id);eq(x.rows.map(K.chordName),p.chords);
 for(const n of p.notes)ok(n.length>=2&&n.length<=16&&n.every((v,j)=>Number.isInteger(v)&&v>=33&&v+24<=127&&(!j||v>n[j-1])),x.id);
 const back=K.load(JSON.parse(JSON.stringify(K.save({...K.defaults(),name:x.name,rows:x.rows}))));eq(back.rows,x.rows);eq(back.name,x.name)}
// Duplicates, judged from the sounding notes alone: pitch classes and bass of each chord, over 12 keys and every starting point.
{const seen=new Map;
 const forms=notes=>{const list=notes.map(n=>[[...new Set(n.map(v=>v%12))],Math.min(...n)%12]).filter((x,i,a)=>!i||JSON.stringify(x)!==JSON.stringify(a[i-1])),out=[];if(list.length>1&&JSON.stringify(list[0])===JSON.stringify(list.at(-1)))list.pop();
  for(let t=0;t<12;t++){const s=list.map(([p,b])=>p.map(v=>(v+t)%12).sort((a,b)=>a-b).join('.')+'/'+(b+t)%12);for(let k=0;k<s.length;k++)out.push([...s.slice(k),...s.slice(0,k)].join(' '))}return out.sort()[0]};
 for(const p of m.progressions){const f=forms(p.notes);ok(!seen.has(f),p.id+' sounds the same as '+seen.get(f));seen.set(f,p.id)}
 for(const x of K.seeds)ok(!seen.has(forms(x.rows.map(K.voicing))),x.name+' is a sketch'); // two of the approved sketches are transpositions of each other, so they are not compared among themselves
 // And the check does find copies: a transposed, rotated copy of each entry is recognised.
 for(const p of m.progressions.slice(0,100)){const copy=[...p.notes.slice(1),p.notes[0]].map(n=>n.map(v=>v+5));ok(seen.has(forms(copy)),p.id)}}
// The build tool's stricter rule also catches copies, including re-coloured ones.
{const B=require('../Library/build.cjs');eq(B.problems,[]);const known=new Set(B.all.map(x=>B.canonical(x.skeleton))),plain={m9:'min',m7:'min',m11:'min',maj9:'maj',maj7:'maj',add9:'maj',69:'maj',madd9:'min'};let caught=0;
 for(const x of B.all){if(new Set(x.skeleton.map(s=>s[0]+s[1]+s[2])).size<2||x.chords.length<3)continue;const k=1+x.id.length%2,copy=[...x.chords.slice(k),...x.chords.slice(0,k)].map(c=>({root:(c.root+7)%12,type:plain[c.type]||c.type,bass:c.bass<0?-1:(c.bass+7)%12}));if(copy.length&&JSON.stringify(copy[0])!==JSON.stringify(copy.at(-1))&&new Set(B.skeleton(copy).map(s=>s[1])).size&&known.has(B.canonical(B.skeleton(copy))))caught++}
 ok(caught>400,'only '+caught+' copies caught')}
// Every filter value leads somewhere, and filters combine.
for(const [k,list] of Object.entries({style:[...new Set(bank.map(x=>x.style))],mood:[...new Set(bank.flatMap(x=>x.moods))],scale:[...Object.keys(K.scales),'chromatic'],key:[...Array(12).keys()],length:[2,3,4,5,6,7,8]}))for(const q of list){const r=K.search(bank,{[k]:q});ok(r.length>0,k+' '+q);for(const x of r)ok(k==='style'?x.style===q:k==='mood'?x.moods.includes(q):k==='scale'?x.scale===q:k==='key'?x.tonic===q:x.rows.length===q)}
eq(K.search(bank,{style:'Deep House',mood:'warm'}).length,bank.filter(x=>x.style==='Deep House'&&x.moods.includes('warm')).length);eq(K.search(bank,{text:'marmalade'}).map(x=>x.id),['JZ-03']);
console.log('Chord library passed '+checks+' checks: 500 progressions in 16 genres, no duplicates')
