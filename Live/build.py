import struct,json,pathlib
def build(m):
 boxes=[];lines=[]
 def obj(txt,n=1,o=1,kind='newobj',rect=None,**kw):
  i=len(boxes);key='obj-'+str(i+1)
  b=dict(id=key,maxclass=kind,numinlets=n,numoutlets=o,patching_rect=[15+i%5*225,200+i//5*48,215,24],**kw)
  if txt:b['text']=txt
  if rect:b.update(presentation=1,presentation_rect=rect)
  boxes.append(dict(box=b));return key
 def wire(a,b,x=0,y=0):lines.append(dict(patchline=dict(source=[a,x],destination=[b,y])))
 def button(txt,x,w,y=88):
  return obj(txt,1,3,'textbutton',[x,y,w,26],bgcolor=[.12,.19,.25,1],textcolor=[.84,.97,1,1],rounded=4)
 def msg(a,s,b):
  v=obj(s,2,1,'message');wire(a,v);wire(v,b)
 def label(s,x,y,w):return obj(s,1,0,'comment',[x,y,w,21],textcolor=[.34,.86,.95,1],fontsize=12.)
 if m:
  label('TG   /   MIDI     •     J10',8,4,230)
  label('Use only on the TG MIDI track',8,34,230)
  a=obj('midiin',0);b=obj('midiout',1,0);wire(a,b)
  t=button('Test C3',8,95,66);d=obj('delay 400',2)
  msg(t,'144, 60, 80',b);wire(t,d);msg(d,'128, 60, 0',b)
  msg(button('Stop C3',110,90,66),'128, 60, 0',b)
  label('Stop sampling before rerouting',8,113,230)
 else:
  label('TG   /   CAPTURE     •     LIVE BRIDGE    J10',8,3,380)
  j=obj('js TGBridgeJ10.js',1,6)
  for i,(s,fn,x,w) in enumerate([('Audio return','source',230,214),('Instrument','target',8,214),('Tap after Apply','tap',452,170)]):
   label(s,x,29,w);u=obj('',1,3,'umenu',[x,51,w,25]);p=obj('prepend '+fn)
   wire(j,u,i);wire(u,p);wire(p,j)
  wire(j,label('Waiting for Live',8,123,620),3)
  l=obj('live.thisdevice',1,3);z=obj('deferlow');wire(l,z);msg(z,'init',j)
  msg(button('Refresh',8,90),'refresh',j);msg(button('Apply',104,90),'apply',j)
  a=obj('plugin~ 1 2 3 4',1,4);v=obj('vst~ 2 2 "C74_AU:/TG Capture"',2,6,varname='TG_AU_State',parameter_enable=1,saved_attribute_attributes={'valueof':{'parameter_longname':'TG AU State','parameter_shortname':'AU State','parameter_type':3,'parameter_invisible':1}});b=obj('plugout~',2,0)
  link=obj('node.script TGLink.js @autostart 1',1,2);split=obj('route midievent',1,2);wire(link,split);wire(split,j,1);wire(j,link,5);pre=obj('prepend midievent');wire(split,pre);wire(pre,v)
  incoming=obj('midiin',0);parse=obj('midiparse',1,8);wire(incoming,parse)
  for n,code in [(0,144),(2,176)]:
   pre=obj('prepend midievent '+str(code));wire(parse,pre,n);wire(pre,v)
  msg(button('Panic',455,68),'midievent 176 123 0, midievent 176 120 0',v)
  test=button('Test C3',530,90);msg(test,'midievent 144 60 88',v)
  delay=obj('delay 400',2);wire(test,delay);msg(delay,'midievent 128 60 0',v)
  msg(button('Open TG Capture',204,140),'open',v);msg(button('Load AU…',352,88),'plug',v)
  for i in range(2):
   sel=obj('selector~ 2 2',3);wire(j,sel,4);wire(a,sel,i,1);wire(a,sel,i+2,2);wire(sel,v,0,i);wire(v,b,i,i)
   meter=obj('',1,1,'meter~',[420+105*i,8,94,12]);wire(sel,meter)
 p=dict(fileversion=1,appversion=dict(major=8,minor=6,revision=5,architecture='x64',modernui=1),classnamespace='box',rect=[0,0,1160,720],openinpresentation=1,devicewidth=246 if m else 640,bgcolor=[.07,.105,.15,1],boxes=boxes,lines=lines)
 if not m:p["parameters"]={v:["TG AU State","AU State",0]}
 data=json.dumps(dict(patcher=p),indent=1).encode()+b'\0'
 name='TG MIDI' if m else 'TG Capture J10'
 pathlib.Path(name+'.amxd').write_bytes(b'ampf'+struct.pack('<I',4)+(b'mmmm' if m else b'iiii')+b'meta'+struct.pack('<II',4,0)+b'ptch'+struct.pack('<I',len(data))+data)
for m in (True,False):build(m)
# Format 0, 480 ticks/quarter, 3 notes and one beat of rest.
track=b''.join(bytes([0,144,51,v,0x82,104,128,51,0])+(bytes([0x78,0xff,1,0])) for v in [32,80,127])+bytes([0x83,96,255,47,0])
pathlib.Path('Layer Test Dsharp2.mid').write_bytes(b'MThd'+struct.pack('>IHHH',6,0,1,480)+b'MTrk'+struct.pack('>I',len(track))+track)
