const fs=require('fs'),assert=require('node:assert/strict');
const source=fs.readFileSync(__dirname+'/TG-Capture-J13-ION.html','utf8').split('<script>')[1].split('</script>')[0];
new Function(source);
const {plan,stats,voice,songs}=new Function(source.slice(source.indexOf('const names='),source.indexOf('let song='))+';return {plan,stats,voice,songs}')();
const make=s=>s.split(' ').map(t=>({root:+t.slice(0,2),type:t.slice(2),inv:0,hold:4,tail:2}));
const rows=make(Object.values(songs)[0]),c={start:0,step:12,passes:3,dir:0,trans:0,first:48,mapping:0,strum:.008,levels:[32,80,127]};
for(const s of Object.values(songs))assert.equal(plan(make(s),c).length,12)
const a=plan(rows,c);assert.equal(stats(a,.5).seconds,234);assert.equal(stats(a,.5).count,36);
assert.deepEqual(a[0].ns,[62,65,69,72,76]);
a.forEach((x,i)=>{assert.equal(x.key,48+i);assert.deepEqual(x.ns,a[i%4].ns.map(n=>n+12*Math.floor(i/4)))});
for(const [k,v] of [['mapping',1],['mapping',2],['dir',1],['dir',2]]){let b=plan(rows,{...c,[k]:v});assert.equal(b[4].key,k==='mapping'?(v===1?55:60):52);assert.equal(b[8].offset,k==='mapping'?24:v===1?-24:-12)}
for(const patch of [{first:125},{passes:8},{mapping:1,first:49},{strum:2}])assert.throws(()=>plan(rows,{...c,...patch}));
assert.deepEqual(voice({...rows[0],inv:1},0),[65,69,72,74,76]);
console.log('14 examples, cycle, pitch, mapping, timing, inversion and bounds passed')
