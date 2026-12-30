"""Optional MIDI file regression. Run after tests/run.sh with mido available."""
from collections import defaultdict
from pathlib import Path
import subprocess
from mido import MidiFile
src = Path(__file__).resolve().parents[1]
mid = MidiFile(src.parent/'VECTOR-Return.mid')
assert mid.type==0 and len(mid.tracks)==1
at = 0
events = defaultdict(list)
for msg in mid.tracks[0]:
    at += msg.time
    if msg.is_meta:
        assert msg.type in ('track_name','end_of_track')
        continue
    assert msg.type=='control_change' and msg.channel==0 and 16<=msg.control<=19
    events[at].append(msg)
assert at==mid.ticks_per_beat*32 and mid.length==16
assert [m.value for m in events[0]]==[64,64,64,100]
values = [None]*4
frames = []
for tick in range(0,at,30):
    for msg in events.get(tick,[]):
        values[msg.control-16]=msg.value
    frames.append(tuple(values))
for frame, back in zip(frames, reversed(frames)):
    assert all(a+b==128 for a,b in zip(frame[:3],back[:3]))
    assert frame[3]==back[3]
assert frames[-1]==(64,64,64,100)
print('8 bars, 32 beats, channel 1,',sum(map(len,events.values())),'control changes. No notes, program changes or tempo events.')
print('CC ranges',[(min(lane),max(lane)) for lane in zip(*frames)])
print('Mirrored velocities and size verified. Start and finish at rest, Size 100%.')
out = src/'app/build/test'
script = out/'clip.txt'
with script.open('w') as f:
    print('wait 650\nmaster 4096\ntap PLAY\nkey 19 down 100\nwait 75', file=f)
    last = 0
    for tick, changes in events.items():
        time = round(tick*500/mid.ticks_per_beat)
        if time>last:
            print('wait',time-last,file=f)
        last=time
        for msg in changes:
            print('midi TRS',msg.hex(),file=f)
    print('wait',16000-last,file=f)
    print('expect rx 0\nexpect ry 0\nexpect drift 0\nexpect size 100\nexpect midi 50\nexpect notes 1\nexpect output 1\nexpect auto 1\nexpect trs 0\nexpect midi_out 0\nkey 19 up\nwait 70\nexpect notes 0',file=f)
result = subprocess.run([src/'app/build/host/vector_host',script,out],text=True,capture_output=True)
print(result.stdout,end='')
if result.returncode:
    print(result.stderr)
    result.check_returncode()
