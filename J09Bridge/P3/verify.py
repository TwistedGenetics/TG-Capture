import json,struct,pathlib
for n,kind in [('TG Play',b'mmmm'),('TG MIDI',b'mmmm'),('TG Audio',b'aaaa')]:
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
play=edges('TG Play')
assert ('midiin',0,'midiparse') in play
for n,code in [(0,144),(2,176)]:
 pre='prepend midievent '+str(code)
 assert ('midiparse',n,pre) in play and (pre,0,'s tg.j09.p3.play') in play
assert any(a=='r tg.j09.p3.play' and b.startswith('vst~') for a,_,b in edges('TG Audio'))
print('Playback message connections passed')
