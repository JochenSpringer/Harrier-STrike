# Samples von JS -> horn.h: Nebelhorn, Sonar-Ping (U-Boot), Walgesang.
# 16 Stufen ueber zwei YM-Kanaele (A+B), zwei Werte je Byte; jede Aufnahme mit eigener
# Abspielrate (Timer D: 2457600/4/TDDR Hz), tiefe Klaenge langsamer, damit es in 512 KB passt.
# Aufruf aus src/: python3 horn.py (braucht ffmpeg); Quellen in ../music/
import struct, math, subprocess, os
here = os.path.dirname(os.path.abspath(__file__))
amp = [0.0, 0.0137, 0.0205, 0.0291, 0.0423, 0.0618, 0.0847, 0.1369, 0.1691, 0.2647, 0.3527, 0.4499, 0.5704, 0.6873, 0.8482, 1.0]
L = 16
tab = []
for k in range(L):
    t = k / (L - 1) * 2.0
    best = min(((abs(amp[x] + amp[y] - t), x, y) for x in range(16) for y in range(16) if y <= x))
    tab.append((best[1], best[2]))

def conv(name, mp3, ss, dur, tddr, lp, drive, fin, fout):
    rate = 2457600 // 4 // tddr
    d = subprocess.run(['ffmpeg', '-loglevel', 'error', '-i', os.path.join(here, '..', 'music', mp3), '-ss', str(ss), '-t', str(dur),
                        '-ac', '1', '-af', 'highpass=f=60,lowpass=f=%d' % lp, '-ar', str(rate), '-f', 's16le', '-'],
                       check=True, stdout=subprocess.PIPE).stdout
    a = [v / 32768.0 for v in struct.unpack('<%dh' % (len(d) // 2), d)]
    n = len(a)
    pk = max(abs(v) for v in a)
    a = [math.tanh(v / pk * drive) / math.tanh(drive) for v in a]   # verdichten, damit es laut wirkt
    fi, fo0 = int(fin * rate), int((dur - fout) * rate)
    out = []
    for i in range(n):
        e = 1.0
        if i < fi: e = i / fi
        if i >= fo0: e = max(0.0, 1.0 - (i - fo0) / max(1, n - fo0))
        v = (a[i] * 0.5 + 0.5) * e     # Mitte mit der Huellkurve ein- und ausblenden, sonst knackt es
        out.append(max(0, min(L - 1, int(round(v * (L - 1))))))
    if n & 1: out.append(0); n += 1
    packed = [(out[i] << 4) | out[i + 1] for i in range(0, n, 2)]
    lines = ['#define %s_LEN %d' % (name.upper(), n), '#define %s_TDDR %d' % (name.upper(), tddr),
             'static const unsigned char %s_smp[%d] = {' % (name, len(packed))]
    for i in range(0, len(packed), 32):
        lines.append(','.join(str(v) for v in packed[i:i + 32]) + ',')
    lines.append('};')
    print(name, n, 'samples at', rate, 'Hz,', len(packed), 'bytes')
    return lines

lines = ['/* automatisch erzeugt von horn.py: Samples (Nebelhorn, Sonar, Wal) */',
         'const unsigned long smp_tab[%d] = {%s};' % (L * 2, ','.join('0x%08x,0x%08x' % (0x08000000 | x << 8, 0x09000000 | y << 8) for x, y in tab))]
lines += conv('horn', 'nebelhorn.mp3', 1.33, 2.7, 180, 1600, 2.2, 0.03, 0.5)
lines += conv('sonar', 'sonar.mp3', 0.48, 0.62, 180, 1600, 1.6, 0.01, 0.35)
lines += conv('whale', 'wal.mp3', 12.1, 1.4, 255, 1100, 1.8, 0.1, 0.4)
open(os.path.join(here, 'horn.h'), 'w').write('\n'.join(lines) + '\n')
