import json,struct,pathlib
for n,kind in [('TG MIDI',b'mmmm'),('TG Audio',b'aaaa')]:
 raw=pathlib.Path(n+'.amxd').read_bytes()
 assert raw[8:12]==kind and len(raw)==32+struct.unpack_from('<I',raw,28)[0] and raw[-1]==0
 p=json.loads(raw[32:-1])['patcher']
 boxes={x['box']['id']:x['box'] for x in p['boxes']}
 for l in p['lines']:
  for k,f in [('source','numoutlets'),('destination','numinlets')]:
   i,j=l['patchline'][k];assert 0<=j<boxes[i][f]
 print(n,'container and cable indices passed')
