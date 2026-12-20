import json,struct,pathlib
for n,kind in [('TG Capture J11a',b'iiii')]:
 raw=pathlib.Path(n+'.amxd').read_bytes()
 assert raw[8:12]==kind and len(raw)==32+struct.unpack_from('<I',raw,28)[0] and raw[-1]==0
 p=json.loads(raw[32:-1])['patcher']
 boxes={x['box']['id']:x['box'] for x in p['boxes']}
 for l in p['lines']:
  for k,f in [('source','numoutlets'),('destination','numinlets')]:
   i,j=l['patchline'][k];assert 0<=j<boxes[i][f]
 print(n,'container and cable indices passed')
def patch(name):
 return json.loads(pathlib.Path(name+'.amxd').read_bytes()[32:-1])['patcher']
def edges(name):
 p=patch(name)
 names={b['box']['id']:b['box'].get('text','') for b in p['boxes']}
 return [(names[l['patchline']['source'][0]],l['patchline']['source'][1],names[l['patchline']['destination'][0]]) for l in p['lines']]
play=edges('TG Capture J11a')
assert ('midiin',0,'midiparse') in play
for n,code in [(0,144),(2,176)]:
 pre='prepend midievent '+str(code)
 assert ('midiparse',n,pre) in play and any(src==pre and dest.startswith('vst~') for src,_,dest in play)
assert not any(s.startswith(('s ','r ','send ','receive ')) for s,_,_ in play)
assert sum(a=='selector~ 2 2' and b.startswith('vst~') for a,_,b in play)==2
assert sum(a.startswith('vst~') and b=='plugout~' for a,_,b in play)==2
print('Instance-local note, controller, stereo input and output cables passed')
assert ('js TGOne.js',5,'midiout') in play

assert sorted(b['text'] for b in boxes.values() if b['maxclass']=='textbutton')==['Open TG Capture','Panic']
assert ('js TGOne.js',6,'node.script TGLink.js @autostart 1') in play
assert ('route midievent',1,'js TGOne.js') in play
