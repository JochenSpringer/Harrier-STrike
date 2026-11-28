# Eigene Titelmelodie (A-Moll), erzeugt music.h: Perioden fuer YM2149 (2 MHz Takt)
NOTES={'C':0,'C#':1,'D':2,'D#':3,'E':4,'F':5,'F#':6,'G':7,'G#':8,'A':9,'A#':10,'B':11}
def per(n):
    if n in ('-','.'): return {'-':1,'.':0}[n]
    name,oc=n[:-1],int(n[-1])
    midi=12*(oc+1)+NOTES[name]
    f=440*2**((midi-69)/12)
    return round(125000/f)
mel = """A4 - C5 - E5 - D5 C5  A4 - - - F4 - A4 -  B4 - D5 - G5 - F5 E5  E5 - D5 - B4 - G#4 -
A4 - C5 E5 A5 - G5 E5  F5 - E5 - C5 - A4 -  D5 - B4 - G4 - B4 D5  E5 - - - - - . .
C5 - E5 - G5 - E5 C5  D5 - F5 - A5 - G5 F5  E5 - G5 - C6 - B5 A5  G#5 - E5 - B4 - E5 -
A5 - E5 - C5 - A4 C5  F5 - D5 - A4 - D5 F5  E5 - B4 - G#4 - B4 D5  A4 - - - - - . .""".split()
bass = []
for root,fifth in [('A2','E3'),('F2','C3'),('G2','D3'),('E2','B2')]*2+[('C3','G3'),('D3','A3'),('C3','G3'),('E2','B2'),('A2','E3'),('D3','A3'),('E2','B2'),('A2','E3')]:
    bass += [root,'.',root,fifth,root,'.',fifth,root]
assert len(mel)==len(bass)==128,(len(mel),len(bass))
out=['/* automatisch erzeugt von music.py */','#define MUS_LEN %d'%len(mel)]
out.append('static const u16 mus_mel[] = {%s};'%','.join(str(per(n)) for n in mel))
out.append('static const u16 mus_bass[] = {%s};'%','.join(str(per(n)) for n in bass))
open('music.h','w').write('\n'.join(out)+'\n'); print('ok')
