# Nebelhorn-Sample (von JS geliefert) -> horn.h: 4915 Hz, 16 Stufen ueber zwei YM-Kanaele (A+B), zwei Werte je Byte
# Aufruf aus src/: python3 horn.py (braucht ffmpeg); Quelle ist ../music/nebelhorn.mp3
import struct, math, subprocess, os
here = os.path.dirname(os.path.abspath(__file__))
mp3 = os.path.join(here, '..', 'music', 'nebelhorn.mp3')
d = subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', mp3, '-ss', '1.33', '-t', '2.7', '-ac', '1',
                    '-af', 'highpass=f=60,lowpass=f=2200', '-ar', '4915', '-f', 's16le', '-'],
                   check=True, stdout=subprocess.PIPE).stdout
a = [v / 32768.0 for v in struct.unpack('<%dh' % (len(d) // 2), d)]
n = len(a)
pk = max(abs(v) for v in a)
a = [v / pk for v in a]
# kraeftig verdichten, damit es laut wirkt
a = [math.tanh(v * 2.2) / math.tanh(2.2) for v in a]
# Ausklang ab 2.2 s, kurzes Einblenden
fi, fo0 = int(0.03 * 4915), int(2.2 * 4915)
env = []
for i in range(n):
    e = 1.0
    if i < fi: e = i / fi
    if i >= fo0: e = max(0.0, 1.0 - (i - fo0) / (n - fo0))
    env.append(e)
amp = [0.0, 0.0137, 0.0205, 0.0291, 0.0423, 0.0618, 0.0847, 0.1369, 0.1691, 0.2647, 0.3527, 0.4499, 0.5704, 0.6873, 0.8482, 1.0]
L = 16
tab = []
for k in range(L):
    t = k / (L - 1) * 2.0
    best = min(((abs(amp[x] + amp[y] - t), x, y) for x in range(16) for y in range(16) if y <= x))
    tab.append((best[1], best[2]))
out = []
for i in range(n):
    # Gleichanteil (Mitte) mit der Huellkurve ein- und ausblenden, sonst knackt es
    v = (a[i] * 0.5 + 0.5) * env[i]
    k = int(round(v * (L - 1)))
    out.append(max(0, min(L - 1, k)))
if n & 1: out.append(0); n += 1
# zwei Werte je Byte (Speicher): oberes Halbbyte zuerst
packed = [(out[i] << 4) | out[i + 1] for i in range(0, n, 2)]
lines = ['/* automatisch erzeugt von horn.py: Nebelhorn-Sample */',
         '#define HORN_LEN %d' % n,
         'const unsigned long smp_tab[%d] = {%s};' % (L * 2, ','.join('0x%08x,0x%08x' % (0x08000000 | x << 8, 0x09000000 | y << 8) for x, y in tab)),
         'static const unsigned char horn_smp[%d] = {' % len(packed)]
for i in range(0, len(packed), 32):
    lines.append(','.join(str(v) for v in packed[i:i + 32]) + ',')
lines.append('};')
open(os.path.join(here, 'horn.h'), 'w').write('\n'.join(lines) + '\n')
print('horn', n, 'samples')
