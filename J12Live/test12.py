from types import SimpleNamespace as N
import select,time,sys,types,tempfile,os,socket,json
class Base:
    def __init__(self,x):self.song=lambda:x
    def update_display(self):pass
    def disconnect(self):pass
    def log_message(self,x):print(x)
sys.modules['_Framework.ControlSurface']=N(ControlSurface=Base)
import TG_Capture as m
def r(s):return N(display_name=s)
main,allin,tg,bus,v,ia=map(r,['Main','All Ins','1-TG Capture','Capture-TG Capture','TG Capture J12','IAC Driver (TG Capture)'])
t=N(name='1 TG Capture',devices=[N(name='TG Capture',class_name='AuPluginDevice')],output_routing_type=main,has_midi_input=True,has_audio_output=True)
k=N(name='Strings ♯',devices=[],has_audio_output=True,has_midi_input=True,output_routing_type=main,available_output_routing_types=[main,tg],output_routing_channel=None,available_output_routing_channels=[bus],input_routing_type=allin,input_routing_channel=None,available_input_routing_types=[allin,v,ia],current_monitoring_state=1)
song=N(tracks=[t,k])
with tempfile.TemporaryDirectory() as root:
 os.environ['HOME']=root
 os.makedirs(root+'/Library/Caches')
 s=m.create_instance(song)
 c=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
 c.settimeout(1)
 with open(s.path12) as f:cfg=json.load(f)
 def request(op='poll',**q):
    packet=json.dumps(dict(token=cfg['token'],op=op,**q)).encode()
    # Live continues to pump callbacks while the OS delivers loopback datagrams.
    # Exercise a late first delivery even on hosts with synchronous loopback.
    deadline=time.monotonic()+2
    ticks=0
    while time.monotonic()<deadline:
        s.update_display()
        ticks+=1
        if ticks==5:
            c.sendto(packet,('127.0.0.1',cfg['port']))
        if select.select([c],[],[],0.002)[0]:
            return json.loads(c.recv(65535))['state']
    raise AssertionError('No response while pumping '+op)
 def connect(midi=1):
    return request('apply',rev=request()['rev'],a=1,m=midi,monitor=True,virtual=True)
 assert request()['audio'][1]==k.name
 assert connect()['port']=='virtual' and k.current_monitoring_state==0
 assert k.output_routing_type==tg and k.input_routing_type==v
 request('release')
 assert k.output_routing_type==main and k.input_routing_type==allin and k.current_monitoring_state==1
 k.available_input_routing_types=[allin,ia]
 assert connect()['port']=='iac'
 s.routes12.last-=5
 assert not request()['owned'] and k.output_routing_type==main
 assert connect(0)['owned'] and k.input_routing_type==allin
 k.output_routing_type=r('Ext. Out')
 assert not request()['owned'] and k.output_routing_type.display_name=='Ext. Out'
 k.output_routing_type=main
 k.available_output_routing_channels=[]
 assert not connect()['direct'] and k.output_routing_type==main and k.input_routing_type==allin
 k.available_output_routing_channels=[bus]
 assert connect()['direct']
 s.disconnect()
 assert k.input_routing_type==allin and k.current_monitoring_state==1 and k.output_routing_type==main
 c.close()
print('J12 socket and simulated routing tests passed')
