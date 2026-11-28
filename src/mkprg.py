import sys,struct,subprocess
elf,b0,b1,out=sys.argv[1:5]
a=open(b0,'rb').read(); b=open(b1,'rb').read()
assert len(a)==len(b)
if len(a)%2: a+=b'\0'; b+=b'\0'
syms={}
for l in subprocess.run(['m68k-linux-gnu-nm',elf],capture_output=True,text=True).stdout.splitlines():
    p=l.split()
    if len(p)==3: syms[p[2]]=int(p[0],16)
bss=syms['__bss_end']-syms['__bss_start']
assert syms['__bss_start']==len(a) or syms['__bss_start']>=len(a)
pad=syms['__bss_start']-len(a)
a+=b'\0'*pad; b+=b'\0'*pad
rel=[]
i=0
while i+4<=len(a):
    x,=struct.unpack('>I',a[i:i+4]); y,=struct.unpack('>I',b[i:i+4])
    if a[i:i+2]!=b[i:i+2]:
        assert y-x==65536 and i%2==0,(hex(i),hex(x),hex(y))
        rel.append(i); i+=4
    else: i+=2
hdr=struct.pack('>HIIIIIIH',0x601a,len(a),0,bss,0,0,0,0)
r=b''
if rel:
    r+=struct.pack('>I',rel[0]); last=rel[0]
    for o in rel[1:]:
        d=o-last
        while d>254: r+=b'\x01'; d-=254
        r+=bytes([d]); last=o
    r+=b'\0'
else: r=struct.pack('>I',0)
open(out,'wb').write(hdr+a+r)
print('PRG',len(hdr+a+r),'text',len(a),'bss',bss,'relocs',len(rel))
