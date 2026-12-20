// One ephemeral loopback endpoint per device. Only typed numeric route requests cross into Max.
const udp=require('dgram'),crypto=require('crypto');
function start(max){
 const sock=udp.createSocket('udp4'),digits=Array.from(crypto.randomBytes(6),x=>x&127);
 const token=digits.reduce((a,d)=>a*128+d,0).toString();
 let state=null,beat;
 max.addHandler('snapshot',raw=>{try{state=JSON.parse(decodeURIComponent(raw))}catch{state=null}});
 sock.on('message',(buf,r)=>{
  if(r.address!=='127.0.0.1'||buf.length>512)return;
  try{
   const q=JSON.parse(buf);
   if(q.token!==token)return;
   if(q.op==='poll'){
    if(state){const data=Buffer.from(JSON.stringify({token,state}));if(data.length<60000)sock.send(data,r.port,r.address)}
   }else if(q.op==='refresh')max.outlet('refresh');
   else if(q.op==='apply'&&state&&q.rev===state.rev&&[q.a,q.m,q.t].every(i=>Number.isInteger(i)&&i>=0&&i<4096))
    max.outlet('route10',q.rev,q.a,q.m,q.t);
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
