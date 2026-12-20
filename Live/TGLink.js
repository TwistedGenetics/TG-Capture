// One ephemeral loopback endpoint per device. Only typed numeric route requests cross into Max.
const udp=require('dgram'),crypto=require('crypto');
function start(max){
 const sock=udp.createSocket('udp4'),digits=Array.from(crypto.randomBytes(6),x=>x&127);
 const token=digits.reduce((a,d)=>a*128+d,0).toString();
 let state=null,beat,last=0;
 const awaiting=new Map();
 max.addHandler('ack',(seq,ok)=>{
  const port=awaiting.get(seq);if(!port)return;
  awaiting.delete(seq);sock.send(Buffer.from(JSON.stringify({token,ack:seq,ok:ok===1})),port,'127.0.0.1')
 });
 max.addHandler('snapshot',raw=>{try{state=JSON.parse(decodeURIComponent(raw))}catch{state=null}});
 sock.on('message',(buf,r)=>{
  if(r.address!=='127.0.0.1'||buf.length>512)return;
  try{
   const q=JSON.parse(buf);
   if(q.token!==token)return;
   if(q.op==='note'){
    if(![q.seq,q.rev,q.n,q.v,q.ch,q.limit].every(Number.isInteger)||q.seq<=last||q.seq>2147483647||
       q.n<0||q.n>127||q.v<0||q.v>127||q.ch<1||q.ch>16||q.limit<0||q.limit>55000)return;
    last=q.seq;
    if(q.v&&(!state?.direct||q.rev!==state.rev)){
     sock.send(Buffer.from(JSON.stringify({token,ack:q.seq,ok:false})),r.port,r.address);return
    }
    awaiting.set(q.seq,r.port);setTimeout(()=>awaiting.delete(q.seq),2000);
    max.outlet('play11',q.seq,q.rev,q.n,q.v,q.ch,q.limit)
   }else if(q.op==='poll'){
    if(state){const data=Buffer.from(JSON.stringify({token,state}));if(data.length<60000)sock.send(data,r.port,r.address)}
   }else if(q.op==='refresh')max.outlet('refresh');
   else if(q.op==='apply'&&state&&q.rev===state.rev&&[q.a,q.m,q.t].every(i=>Number.isInteger(i)&&i>=0&&i<4096))
    max.outlet('route10',q.rev,q.a,q.m,q.t,q.monitor===true?1:0);
  }catch{}
 });
 sock.on('error',e=>max.post('TG link '+e.message));
 sock.bind(0,'127.0.0.1',()=>{
  const p=sock.address().port;
  const announce=()=>[77,10,p>>14,(p>>7)&127,p&127,...digits].forEach((d,i)=>max.outlet('midievent',191,80+i,d));
  beat=setInterval(announce,1200);announce();max.outlet('refresh')
 });
 return ()=>{clearInterval(beat);sock.close()}
}
if(process.env.TG_LINK_TEST!=='yes')start(require('max-api'));
module.exports=start;
