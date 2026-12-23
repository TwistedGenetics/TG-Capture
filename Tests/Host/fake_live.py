"""Runs the real Remote Script against a pretend Live Set, for EditorHost. Usage: fake_live.py <TG_Capture parent> <folder>
Commands arrive in <folder>/live.cmd, the state of the Set is written to <folder>/live.json."""
import json, os, sys, time
from types import SimpleNamespace as N

class Base:
    def __init__(self, song): self.song = lambda: song
    def update_display(self): pass
    def disconnect(self): pass
    def log_message(self, text): log.append(text)

log = []
sys.modules['_Framework.ControlSurface'] = N(ControlSurface=Base)
sys.path.insert(0, sys.argv[1])
import TG_Capture

handle = TG_Capture.Routes.handle
def ascii_only(self, q, addr):  # the Linux browser bridge only carries ASCII (see EditorHost.cpp)
    answer = handle(self, q, addr)
    return dict(answer, message=answer['message'].replace('\u2022', '-'))
if sys.platform == 'linux': TG_Capture.Routes.handle = ascii_only

route = lambda name: N(display_name=name)
MAIN, ALL, TG, BUS, VIRTUAL, IAC = map(route, ['Main', 'All Ins', '1-TG Capture', 'Capture-TG Capture', 'TG Capture J12', 'IAC Driver (TG Capture)'])

def track(name, midi=True):
    return N(name=name, devices=[], has_audio_output=True, has_midi_input=midi, output_routing_type=MAIN, available_output_routing_types=[MAIN, TG],
             output_routing_channel=None, available_output_routing_channels=[BUS], input_routing_type=ALL, input_routing_channel=None,
             available_input_routing_types=[ALL, VIRTUAL, IAC], current_monitoring_state=1)

capture = N(name='1 TG Capture', devices=[N(name='TG Capture', class_name='AuPluginDevice')], output_routing_type=MAIN, has_midi_input=True, has_audio_output=True)
song = N(tracks=[capture, track('Pad'), track('Keys'), track('Drum bus', False)])
folder = sys.argv[2]
command, state = os.path.join(folder, 'live.cmd'), os.path.join(folder, 'live.json')
surface = TG_Capture.create_instance(song)
frozen = 0

def named_input(name, kind): return next(r for r in find(name).available_input_routing_types if r.display_name == kind)
def find(name): return next(t for t in song.tracks if t.name == name)

while True:
    if os.path.exists(command):
        with open(command) as f: q = json.load(f)
        os.unlink(command)
        op = q['op']
        if op == 'rename': find(q['name']).name = q['to']
        if op == 'add': song.tracks.append(track(q['name']))
        if op == 'remove': song.tracks.remove(find(q['name']))
        if op == 'output': find(q['name']).output_routing_type = MAIN if q['to'] == 'Main' else route(q['to'])
        if op == 'input': find(q['name']).input_routing_type = named_input(q['name'], q['to'])
        if op == 'freeze': frozen = time.monotonic() + q['seconds']  # Live's main thread is busy, for example while loading
        if op == 'owner': surface.routes12.restore(); surface.routes12.owner = ('127.0.0.1', 1); surface.routes12.last = time.monotonic()
        if op == 'restart': surface.disconnect(); surface = TG_Capture.create_instance(song)
        if op == 'quit': surface.disconnect()
    else: op = ''
    if op != 'quit' and time.monotonic() > frozen: surface.update_display()
    r = surface.routes12
    with open(state + '.new', 'w') as f:
        json.dump(dict(owned=bool(r.owner), rev=r.rev, message=r.message, applied=sum(' Audio ' in x for x in log), tracks={t.name: [t.input_routing_type.display_name, t.output_routing_type.display_name, t.current_monitoring_state] for t in song.tracks if t is not capture}), f)
    os.replace(state + '.new', state)
    if op == 'quit': break
    time.sleep(.02)
