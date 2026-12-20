process.env.TG_LINK_TEST='yes';
const start=require('./TGLink.js'),assert=require('assert'),udp=require('dgram');
const handlers={},pair=[],events=[],socket=udp.createSocket('udp4');
let send;
const end=start({addHandler:(k,f)=>handlers[k]=f,outlet:(op,...args)=>{
 if(op==='midievent'){pair[args[1]-80]=args[2];return}
 if(op==='refresh'){
  assert.deepEqual(pair.slice(0,2),[77,10]);
  const port=pair.slice(2,5).reduce((a,b)=>128*a+b,0);
  const token=pair.slice(5).reduce((a,b)=>128*a+b,0).toString();
  handlers.snapshot(encodeURIComponent(JSON.stringify({rev:5,direct:true,midi:['D♯ synth']})));
  send=obj=>socket.send(Buffer.from(JSON.stringify({token,...obj})),port,'127.0.0.1');
  const request={op:'apply',rev:5,m:1,a:2,t:0};
  send({...request,token:'wrong'});send({...request,rev:4});send({...request,t:-1});send(request);send({op:'poll'});
 }else {events.push([op,...args]);if(op==="play11")handlers.ack(args[0],1)}
}});
socket.once('message',buf=>{
 assert.equal(JSON.parse(buf).state.midi[0],'D♯ synth');assert.deepEqual(events,[['route10',5,2,1,0,0]]);
 const note={op:"note",rev:5,n:60,v:100,ch:1,limit:500,seq:1};
 const replies=[];
 socket.on("message",data=>{
  let {ack,ok}=JSON.parse(data);replies.push([ack,ok]);if(replies.length<3)return;
  assert.deepEqual(replies,[[1,true],[2,true],[3,false]]);
  assert.deepEqual(events.slice(1),[["play11",1,5,60,100,1,500],["play11",2,5,60,0,1,500]]);
  socket.close();end();clearTimeout(timeout);console.log('Loopback, Unicode names, pairing and stale route checks passed')
});
 send(note);send(note);send({...note,seq:2,v:0});send({...note,seq:3,rev:4})
});
const timeout=setTimeout(()=>process.exit(1),3000)
