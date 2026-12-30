"""Exercise every drawing and verify the FM-1 simulator's actual stereo output."""
from pathlib import Path
from array import array
import math
import subprocess
import sys
import wave

src = Path(__file__).resolve().parent.parent
exe = src / 'app/build/host/vector_host'
out = src / 'app/build/test'
out.mkdir(exist_ok=True)
def run(file):
    result = subprocess.run([str(exe), str(file), str(out)], text=True, capture_output=True)
    if result.returncode:
        print(result.stdout, result.stderr, file=sys.stderr)
        result.check_returncode()
    print(file.name, result.stdout.count('  ok'), 'checks', result.stdout.strip().splitlines()[-1])
def read(name):
    with wave.open(str(out / (name + '.wav'))) as wav:
        assert wav.getnchannels() == 2 and wav.getsampwidth() == 2
        samples = array('h', wav.readframes(wav.getnframes()))
        assert samples
        return samples

run(src/'tests/panel.txt')
run(src/'tests/motion.txt')
run(src/'tests/midi.txt')
run(src/'tests/axes.txt')
run(src/'tests/cc.txt')
assert not any(read('muted'))
assert max(read('first')) > 1024
def rms(samples):
    return math.sqrt(sum(x*x for x in samples)/len(samples))
for label,prefix in [('K4',''),('CC19','cc-')]:
    full,half = read(prefix+'full'),read(prefix+'half')
    gains=[rms(half[k::2])/rms(full[k::2]) for k in (0,1)]
    assert all(abs(g-.5)<.01 for g in gains), gains
    print(f'{label} at 50% of unity, measured stereo amplitude {gains[0]:.4f} / {gains[1]:.4f}.')

# Sweep all 128 values on four offset lanes, alternating ports and channels.
# Define the expected curve in MIDI coordinates including the short last span.
def rate(value):
    anchors = (0,10,50,100,250,500,1000,1500,2000)
    n = abs(value-64)
    i = min(n//8,7)
    width = 7 if value>=120 else 8
    magnitude = anchors[i] + (n-8*i)*(anchors[i+1]-anchors[i])/width
    return int(magnitude+.5) * (-1 if value<64 else 1)

sweep = out/'cc-sweep.txt'
with sweep.open('w') as f:
    print('wait 600',file=f)
    for i in range(128):
        port = 'TRS' if (i//16)%2 else 'USB'
        values = [i,127-i,(i+32)%128,(i+64)%128]
        for cc,v in enumerate(values,16):
            print(f'midi {port} B{i%16:X} {cc:02X} {v:02X}',file=f)
        print('wait 25',file=f)
        for name,v in zip(('rx','ry','drift','size'),values):
            print('expect',name,min(v,120) if name=='size' else rate(v),file=f)
    print('expect auto 1\nexpect trs 0\nexpect usb 0\nexpect midi_out 0',file=f)
run(sweep)
bank = out/'bank.txt'
with bank.open('w') as f:
    print('wait 600\nmaster 4096\ntap PLAY\nspin PRESET -7', file=f)
    for i in range(1,49):
        print('wait 125\nexpect slot', i, file=f)
        page=3 if i in (7,8) or 17<=i<=24 else 0
        print(f'expect page {page}\nexpect rx 0\nexpect ry 0\nexpect size 100',file=f)
        print(f'expect auto 0\nexpect play 1\nwav shape{i}.wav\nwait 175\nwavstop\nspin PRESET 1', file=f)
    print('wait 100\nexpect slot 1\nmaster 0\nwait 100\npeakreset\nwait 150\nexpect peak_db_max -100', file=f)
run(bank)
max_peak = 0
min_rms = 32768
for i in range(1,49):
    data = read(f'shape{i}')
    max_peak = max(max_peak, max(map(abs, data)))
    for axis in (data[0::2], data[1::2]):
        rms = math.sqrt(sum(x*x for x in axis)/len(axis))
        assert rms > 100, (i, rms)
        min_rms = min(min_rms, rms)
    assert data[::2] != data[1::2], i
assert max_peak < 11000, max_peak
print(f'48 slots stereo. Lowest channel RMS {min_rms:.1f} / 32768. '
      f'Highest peak {max_peak} / 32768 ({20*math.log10(max_peak/32768):.2f} dBFS).')

# A stuck controller must never crowd a held panel key off the stack.
stress = out/'flood.txt'
with stress.open('w') as f:
    print('wait 600\ntap PLAY\nkey 19 down 100\nwait 70\nexpect notes 1',file=f)
    for i in range(128):
        print(f'midi TRS 91 {i:02X} 40\nwait 20',file=f)
    print('expect external 64\nexpect notes 1\nexpect trs 128\nexpect midi 79',file=f)
    for i in range(63,-1,-1):
        print(f'midi TRS 81 {i:02X} 40\nwait 20',file=f)
    print('expect external 64\nmidi TRS B1 7B 00\nwait 50\nexpect external 0\nexpect notes 1\nexpect midi 50',file=f)
    print('key 19 up\nwait 60\nexpect notes 0\nexpect output 1\nexpect midi_out 0',file=f)
run(stress)
