"""Build the optional CC-only VECTOR study. Needs mido. Never opens a port."""
import math
from pathlib import Path
from mido import Message, MetaMessage, MidiFile, MidiTrack

# Each entry is (beat, X, Y, Z, size). Axis offsets are signed CC distances
# from rest. Mirror and reverse the motion in the second half. At any fixed
# tempo the integrated speeds should cancel, apart from transport jitter.
points = [
    (0,  0,  0,  0, 100),
    (3, 24,  0,  0, 100),
    (6, 18,-19, 11,  74),
    (9,  0,-28, 19,  58),
    (12,-16, -8, 26,  88),
    (15, 0,  0,  0, 100),
    (16, 0,  0,  0, 100),
]
def frame(beat):
    direction = 1 if beat <= 16 else -1
    beat = min(beat,32-beat)
    for (a,*start),(b,*end) in zip(points,points[1:]):
        if a <= beat <= b:
            mix = (1 - math.cos(math.pi*(beat-a)/(b-a)))/2
            x,y,z,size = (round(p+(q-p)*mix) for p,q in zip(start,end))
            return (64+direction*x,64+direction*y,64+direction*z,size)
    raise ValueError(beat)

def build(path):
    mid = MidiFile(type=0,ticks_per_beat=480)
    track = MidiTrack([MetaMessage('track_name',name='VECTOR - Return - CC 16-19')])
    mid.tracks.append(track)
    # Sample midpoints of 1/16-beat intervals. Omit duplicate CC events.
    previous = [None]*4
    tick = 0
    for step in range(512):
        for k,value in enumerate(frame((step+.5)/16)):
            if previous[k] != value:
                track.append(Message('control_change',channel=0,control=16+k,
                                     value=value,time=step*30-tick))
                previous[k] = value
                tick = step*30
    track.append(MetaMessage('end_of_track',time=480*32-tick))
    mid.save(path)

if __name__=='__main__':
    build(Path(__file__).resolve().parents[1]/'VECTOR-Return.mid')
