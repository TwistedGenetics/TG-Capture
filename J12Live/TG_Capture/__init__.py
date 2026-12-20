"""TG Capture J12. Live main-thread routing, one direct AU per Set."""
import os, socket, json, time
from _Framework.ControlSurface import ControlSurface

def create_instance(c_instance):
    return TGSurface(c_instance)

def label(x):
    return x.display_name.strip() if x is not None else ''

def unique(seq, predicate, error):
    hits=[v for v in seq if predicate(v)]
    if len(hits)!=1:
        raise ValueError(error)
    return hits[0]

def named(seq,name):
    return unique(seq,lambda v:label(v)==name,'Unavailable or ambiguous route '+name)

def names(track,side):
    return tuple(label(getattr(track,side+'_routing_'+k)) for k in ('type','channel'))

def choose(track,side,key,v):
    setattr(track,side+'_routing_'+key,v)
    if label(getattr(track,side+'_routing_'+key))!=label(v):
        raise ValueError('Live rejected '+side+' '+key)

class Routes:
    def __init__(self):
        self.rev=0
        self.undo=[]
        self.owner=None
        self.last=0
        self.a=self.m=0
        self.message='Select a track'
        self.signature=None
        self.monitor=True
        self.port=''
        self.warning=''

    def restore(self):
        errors=[]
        for track,side,old,ours in reversed(self.undo):
            try:
                if side=='monitor':
                    if track.current_monitoring_state==ours:
                        track.current_monitoring_state=old
                    continue
                if names(track,side)!=ours:
                    continue
                choose(track,side,'type',named(getattr(track,'available_'+side+'_routing_types'),old[0]))
                if old[1] and names(track,side)[1]!=old[1]:
                    choose(track,side,'channel',named(getattr(track,'available_'+side+'_routing_channels'),old[1]))
            except Exception:
                errors.append(side)
        self.undo=[]
        self.owner=None
        self.port=''
        self.rev+=1
        self.warning='Check original '+', '.join(errors)+' manually' if errors else ''
        self.message=self.warning or 'Routing released'

    def change(self,track,side,target,capture=False):
        old=names(track,side)
        try:
            choose(track,side,'type',target)
            if capture:
                channel=unique(track.available_output_routing_channels,lambda c:'capture' in label(c).lower(),'No unique Capture input')
                if names(track,side)[1]!=label(channel):
                    choose(track,side,'channel',channel)
        finally:
            self.undo.append((track,side,old,names(track,side)))

    def scan(self,song):
        tracks=list(song.tracks)
        targets=[(i,t,d) for i,t in enumerate(tracks,1) for d in t.devices
                 if d.name=='TG Capture' and d.class_name=='AuPluginDevice']
        signature=[(t,t.name,t.has_audio_output,t.has_midi_input) for t in tracks]+targets
        if self.signature!=signature:
            self.restore()
            self.signature=signature
            self.a=self.m=0
            self.audio=[None]
            self.midi=[None]
            self.target=None
            if len(targets)!=1:
                self.message='Use one TG Capture AU outside a rack'
                return
            self.index,self.target,_=targets[0]
            for t in tracks:
                if t!=self.target and t.has_audio_output and sum(u.name==t.name for u in tracks)==1:
                    self.audio.append(t)
                    if t.has_midi_input:
                        self.midi.append(t)
            self.message=self.warning or 'Choose a uniquely named source'
        if self.owner:
            for track,side,_,ours in self.undo:
                actual=track.current_monitoring_state if side=='monitor' else names(track,side)
                if actual!=ours:
                    self.restore()
                    self.message=self.warning or 'Routing changed externally'
                    break

    def apply(self,q,addr):
        a,m=q['a'],q['m']
        if not self.target or type(a)!=int or type(m)!=int or not (0<a<len(self.audio) and 0<=m<len(self.midi)):
            raise ValueError('Choose a valid source')
        k=self.audio[a]
        if m and self.midi[m]!=k:
            raise ValueError('Choose matching instrument and audio')
        self.restore()
        if self.warning:
            return
        if label(k.output_routing_type)!='Main' or label(self.target.output_routing_type)!='Main':
            raise ValueError('Start with both track outputs on Main')
        dest=unique(k.available_output_routing_types,lambda x:label(x) in (str(self.index)+'-TG Capture',self.target.name),'No unique TG Capture destination')
        self.a,self.m=a,m
        self.monitor=q.get('monitor') is True
        try:
            if m:
                sources=list(k.available_input_routing_types)
                virtual=[s for s in sources if label(s)=='TG Capture J12']
                if len(virtual)==1 and q.get('virtual') is True:
                    src=virtual[0]
                    self.port='virtual'
                else:
                    src=unique(sources,lambda x:label(x)=='IAC Driver (TG Capture)','Enable Track for TG Capture J12 or IAC TG Capture, then Apply')
                    self.port='iac'
                self.change(k,'input',src)
            self.change(k,'output',dest,True)
            if m and self.monitor:
                before=k.current_monitoring_state
                if before!=0:
                    self.undo.append((k,'monitor',before,0))
                    k.current_monitoring_state=0
                    if k.current_monitoring_state!=0:
                        raise ValueError('Set Monitor In manually')
            self.owner=addr
            self.last=time.monotonic()
            self.message='Audio • '+k.name+(' / '+label(src) if m else '')
        except Exception:
            self.restore()
            raise

    def handle(self,q,addr):
        op=q.get('op')
        if self.owner==addr:
            self.last=time.monotonic()
        if op=='release' and self.owner==addr:
            self.restore()
        if not self.owner or self.owner==addr:
            if op=='refresh':
                self.rev+=1
            if op=='apply' and q.get('rev')==self.rev:
                try:
                    self.apply(q,addr)
                except Exception as e:
                    self.message=self.warning or str(e)
                    self.rev+=1
        own=self.owner==addr
        return dict(rev=self.rev,owned=own,one=True,direct=own and bool(self.m),port=self.port if own else '',
                    audio=['Choose return']+[t.name for t in self.audio[1:]],
                    midi=['Choose instrument']+[t.name for t in self.midi[1:]],
                    taps=['Track output'],a=self.a,m=self.m,t=0,autoMonitor=self.monitor,
                    message='Route in use' if self.owner and not own else self.message)

class TGSurface(ControlSurface):
    def __init__(self,c_instance):
        super(TGSurface,self).__init__(c_instance)
        self.routes12=Routes()
        self.sock12=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
        self.sock12.bind(('127.0.0.1',0))
        self.sock12.setblocking(False)
        self.token12=os.urandom(24).hex()
        self.path12=os.path.expanduser('~/Library/Caches/TGCaptureJ12.json')
        tmp=self.path12+'.'+self.token12
        with os.fdopen(os.open(tmp,os.O_CREAT|os.O_EXCL|os.O_WRONLY,0o600),'w') as f:
            json.dump(dict(port=self.sock12.getsockname()[1],token=self.token12),f)
        os.replace(tmp,self.path12)
        self.log_message('TG12 ready')

    def update_display(self):
        super(TGSurface,self).update_display()
        if not hasattr(self,'path12'):
            return
        r=self.routes12
        if r.owner and time.monotonic()-r.last>4:
            r.restore()
        for _ in range(8):
            try:
                data,addr=self.sock12.recvfrom(2048)
            except BlockingIOError:
                break
            try:
                q=json.loads(data)
                if addr[0]!='127.0.0.1' or not isinstance(q,dict) or q.get('token')!=self.token12:
                    continue
                r.scan(self.song())
                s=r.handle(q,addr)
                self.sock12.sendto(json.dumps(dict(token=self.token12,state=s),ensure_ascii=False).encode(),addr)
                if q.get('op')!='poll':
                    self.log_message('TG12 '+s['message'])
            except Exception as e:
                r.restore()
                self.log_message('TG12 '+str(e))

    def disconnect(self):
        if hasattr(self,'routes12'):
            self.routes12.restore()
        if hasattr(self,'sock12'):
            self.sock12.close()
        try:
            with open(self.path12) as f:
                if json.load(f)['token']==self.token12:
                    os.unlink(self.path12)
        except Exception:
            pass
        super(TGSurface,self).disconnect()
