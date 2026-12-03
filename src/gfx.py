# Erzeugt gfx.h aus ASCII-Grafiken. '.' = transparent, 0-f = Palettenindex.
import math, random
S = {}
S['harrier'] = [
"................................",
"..88............................",
"..8d8...........................",
"..8dd8..............2...........",
"..8ddd8...........22922.........",
"..8dddd8888888888d222222d88.....",
".88dddddddddddddddddddddddd888..",
"8dddddffffddddddddddddddddddddd8",
"88dd888dddddd8888dddddddddd8888.",
".8888.888dd8aa88aa88ddddd888....",
"..b8....88.8aa88aa8.88888.......",
"............aa..aa..............",
]
S['jet'] = [
"...................ee...",
"..................eee...",
"......22.........eeee...",
"....e2922eeeeeeeeeeeeb..",
"aeeeeeeeeeeeeeeeeeeeeecc",
"..eeee8888eeeeeeeeee8...",
".......888888....ee.....",
"................eee.....",
]
S['heli'] = [
"8888888888888888888.....",
".........8..............",
"......eeeeeee...........",
"....e22eeeeeeeeeeeeeee8.",
"...e229eeeeeeeeeee..8.8.",
"...eeeeeeeeeeee.....888.",
"....eeeeeeeee...........",
".....8....8.............",
"...8888888888...........",
]
S['tank'] = [
"................",
"......eeee......",
"aaaaaaeeeeee....",
".....eeeeeee....",
"..eeeeeeeeeeee..",
".88888888888888.",
"8a8a8a8a8a8a8a8.",
".888888888888...",
]
S['flak'] = [
"..a.............",
"...a..a.........",
"....aa.a........",
".....aa.a.......",
"......8aa.......",
".....8888.......",
"....eeeeeee.....",
"...eeeeeeeee....",
"..8888888888....",
"..8888888888....",
]
S['launcher'] = [
"....8888........",
"....8aa8........",
"....8aa8........",
"....8bb8........",
"...888888.......",
"..dddddddd......",
".d77777777d.....",
"8888888888888...",
]
S['amine0'] = [
"...8...",
".8.8.8.",
"..888..",
"8888888",
"..8b8..",
".8.8.8.",
"...8...",
]
S['amine1'] = [
"...d...",
".d.8.d.",
"..8c8..",
"d8ccc8d",
"..8c8..",
".d.8.d.",
"...d...",
]
S['cruiser'] = [
"..........................8.....................",
".........................888....................",
"..........................8.....................",
"........................8888....................",
".......................88dd88...................",
"..............aa......8ddddd8.......bbbb........",
".............aa8.....8dd2d2dd8.....8dddd8.......",
"............888888..8dddddddd88...8dd8dd8.......",
"...........8dddddd88dddddddddddd888dddddddd8....",
"8888888888888888888888888888888888888888888888..",
".8ffffffffffffffffffffffffffffffffffffffffffff8..",
"..8fff9fff9fff9fffffffffffffffffffffffffffff8...",
"...8ffffffffffffffffffffffffffffffffffffffff8...",
"....8ffffffffffffffffffffffffffffffffffffff8....",
".....bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb.....",
"......bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb......",
]
S['gmis_l'] = [
"..8.......",
"9999998bc.",
"..8.......",
]
S['smoke'] = [
".d.",
"ddd",
".d.",
]
S['radar'] = [
".dd.............",
"..ddd...........",
"...dddd.........",
"...d.ddd........",
"...d..dd........",
"....d.dd........",
".....dd.........",
"......8.........",
"......8.........",
".....888........",
".....8b8........",
"....88888.......",
"....8...8.......",
"...8.....8......",
"..8.......8.....",
"..ddddddddd.....",
]
S['fuel'] = [
"........................",
"...ddddddd....ddddddd...",
"..ddddddddd..ddddddddd..",
"..bbbbbbbbb..bbbbbbbbb..",
"..ddddddddd..ddddddddd..",
"..d9ddddddd..d9ddddddd..",
"..ddddddddd..ddddddddd..",
"..bbbbbbbbb..bbbbbbbbb..",
"..ddddddddd..ddddddddd..",
"..88888888888888888888..",
"..8....................8",
"88888888888888888888888.",
]
S['bunker'] = [
"........dddddd..........",
"......dddddddddd........",
".....dd7777777ddd.......",
"....dd77aaaaaa77dd......",
"...dd7777777777777d.....",
"..dd777777777777777d....",
".dd7777777777777777dd...",
"dd777777777777777777dd..",
"88888888888888888888888.",
"8888888888888888888888..",
]
S['ship'] = [
"..............a.................",
".............aaa................",
"..........8888888...............",
".....a....8a8a8a8...............",
"....aa..ddddddddddd.............",
"..aaddddddddddddddddddd.........",
"88888888888888888888888888888888",
".8ffffffffffffffffffffffffffff8.",
"..8ffffffffffffffffffffffffff8..",
"...bbbbbbbbbbbbbbbbbbbbbbbbbb...",
]
S['gmis_u'] = [".9.",".9.",".9.",".9.",".9.",".9.","898",".b.",".c."]
S['missile'] = [
"9999bbcc",
".888....",
]
S['shell'] = [
".c.",
"cbc",
".c.",
]
S['bomb'] = [
".888b",
"88888",
".888b",
]
S['bullet'] = [
"cccc9",
]
S['star'] = [
"..9..",
".9c9.",
"9cbc9",
".9c9.",
"..9..",
]
# Explosionen prozedural (16x16, 4 Phasen)
random.seed(7)
for f in range(4):
    rows=[]
    R = [3,6,7,7][f]
    for y in range(16):
        r=''
        for x in range(16):
            dx,dy=x-7.5,y-7.5; d=math.hypot(dx,dy)+random.uniform(-1.2,1.2)
            if f<3:
                if d<R*0.45: c='9' if f==0 else 'c'
                elif d<R*0.75: c='c' if f==0 else 'b'
                elif d<R: c='b' if f<2 else '8'
                else: c='.'
            else:
                c = ('8' if random.random()<0.5 else 'd') if d<R and random.random()<0.55 else '.'
            r+=c
        rows.append(r)
    S['explo%d'%f]=rows

random.seed(3)
for ci,(W,H) in enumerate([(48,14),(32,10)]):
    rows=[]
    blobs=[(random.uniform(8,W-8),random.uniform(H*0.45,H*0.65),random.uniform(H*0.3,H*0.5)) for _ in range(5)]
    for y in range(H):
        r=''
        for x in range(W):
            inside=any(((x-bx)/(br*1.6))**2+((y-by)/br)**2<1 for bx,by,br in blobs)
            if not inside: r+='.'; continue
            r+= 'd' if y>H*0.62 else '9'
        rows.append(r)
    S['cloud%d'%ci]=rows


# dunkle Gewitterwolken (gleiche Formen, dunklere Farben)
S['cloud2']=[r.replace('9','D').replace('d','8').replace('D','d') for r in S['cloud0']]
S['cloud3']=[r.replace('9','D').replace('d','8').replace('D','d') for r in S['cloud1']]

# Panzer: zweite Kettenphase
S['tank1']=S['tank'][:6]+["a8a8a8a8a8a8a8a.",S['tank'][7]]

# Blitz: Segmente 16x16, beginnen und enden in Spalte 8
random.seed(11)
for bi in range(4):
    g=[['.']*16 for _ in range(16)]
    x=8
    for y in range(16):
        if y<14:
            x+=random.choice([-2,-1,-1,0,1,1,2])
            x=max(3,min(12,x))
        else:
            x+= (8>x)-(8<x)
        g[y][x]='9'; g[y][x+1 if x<15 else x]='9'
        if random.random()<0.5: g[y][x-1]='2'
        if random.random()<0.5 and x+2<16: g[y][x+2]='2'
        if y==15: g[y][8]='9'
    S['bolt%d'%bi]=[''.join(r) for r in g]

# Jeep (eigene Gestaltung), Front links
S['jeep']=[
"......8.......",
".....8........",
"..88eeeee.d...",
".eeeeeeeeeee..",
"eeeeeeeeeeeee.",
".aa.....aa....",
".aa.....aa....",
]
S['jeep1']=S['jeep'][:5]+[".a8.....a8....",".8a.....8a...."]
# beschaedigter Zerstoerer: Loecher, Brandflecken
random.seed(5)
cd=[]
for y,r in enumerate(S['cruiser']):
    r=list(r)
    for x,ch in enumerate(r):
        if ch in 'd8' and y<10 and random.random()<0.22: r[x]='a'
        elif ch=='d' and y<9 and random.random()<0.08: r[x]=random.choice('bc')
        elif ch=='f' and random.random()<0.06: r[x]='a'
    cd.append(''.join(r))
cd[0]='.'*48; cd[1]='.'*48; cd[2]=cd[2][:24]+'.'*24
S['cruiser_d']=cd
# Fallschirm mit Pilot, freier Fall
S['chute']=[
"...bbbbbb...",
".bb9bb9bb9b.",
"b9bb9bb9bb9b",
"8..8....8..8",
".8..8..8..8.",
"..8..88..8..",
"...8.dd.8...",
"....8dd8....",
".....ee.....",
"....eeee....",
".....ee.....",
"....e..e....",
]
S['pilot']=[
".dd.",
"eeee",
".ee.",
"e..e",
]
# Brueckentruemmer
S['debris']=[
"8dd8d8",
".78877",
]

# Stadt: Haeuser und Hochhaeuser (eigene Gestaltung)
def house(w, h, roof, seed):
    random.seed(seed)
    rows=[]
    rh=roof
    for y in range(h):
        r=''
        for x in range(w):
            if y<rh:
                # Satteldach
                half=(w-1)/2.0
                if abs(x-half) <= (y+1)*half/rh: r+= 'b' if (x+y)%3 else '6'
                else: r+='.'
            elif y==h-1: r+='8'
            else:
                wy=(y-rh)%5; wx=x%6
                if 1<=wy<=2 and 2<=wx<=3: r+= 'c' if random.random()<0.35 else 'a'
                elif x==0 or x==w-1: r+='7'
                else: r+='3'
        rows.append(r)
    # Tuer
    d=list(rows[h-2]); d[w//2]='6'; d[w//2+1]='6'; rows[h-2]=''.join(d)
    d=list(rows[h-3]); d[w//2]='6'; d[w//2+1]='6'; rows[h-3]=''.join(d)
    return rows
S['house0']=house(24,18,7,1)
S['house1']=house(20,15,6,2)
def tower(w, h, seed):
    random.seed(seed)
    rows=[]
    for y in range(h):
        r=''
        for x in range(w):
            if y<3:
                r+= '8' if (x==w//2 and y<3) else ('.' if y<2 else '8')
            elif x==0 or x==w-1: r+='8'
            else:
                wy=(y-4)%4; wx=(x-1)%3
                if y>=4 and wy<2 and wx<2 and x<w-1: r+= 'c' if random.random()<0.3 else 'f'
                else: r+='d'
        rows.append(r)
    rows[0]='.'*(w//2)+'b'+'.'*(w-w//2-1)
    return rows
S['tower0']=tower(16,44,3)
S['tower1']=tower(20,58,4)

# beschaedigte Hochhaeuser: Stufe 1 abgebrochene Ecke und Brandloecher, Stufe 2 oberes Drittel weg
def tower_damage(rows, lvl, seed):
    random.seed(seed)
    h=len(rows); w=len(rows[0])
    g=[list(r) for r in rows]
    cut = h*(12 if lvl==1 else 36)//100
    for x in range(w):
        if lvl==1:
            c = max(0, cut - abs(x-(w-1))*cut//(w//2+1)) + random.randint(0,1)   # Ecke rechts oben
        else:
            c = cut + random.randint(-3,3) + (2 if x%5==2 else 0)
        c=max(0,min(h-2,c))
        for y in range(c): g[y][x]='.'
        if c>0 and c<h:
            g[c][x] = random.choice('8a8b')                   # Bruchkante
    holes = 3 if lvl==1 else 7
    for k in range(holes):
        cy=random.randint(cut+2, h-6); cx=random.randint(1,w-4)
        for yy in range(cy,cy+3):
            for xx in range(cx,cx+3):
                if g[yy][xx]!='.': g[yy][xx]= 'a' if (xx+yy)%3 else 'b'
        if g[cy-1][cx+1]!='.': g[cy-1][cx+1]='c'
    # Flammen an der Bruchkante
    for k in range(2 if lvl==1 else 5):
        x=random.randint(1,w-2)
        for y in range(h):
            if g[y][x]!='.':
                if y>0: g[y-1][x]='b'
                if y>1 and random.random()<0.6: g[y-2][x]='c'
                break
    return [''.join(r) for r in g]
for n,sd in (('tower0',31),('tower1',41)):
    S[n+'_d1']=tower_damage(S[n],1,sd)
    S[n+'_d2']=tower_damage(S[n],2,sd+5)
# eigene Tankstelle neben der Landebahn: zwei Tanks, Zapfsaeule, Haeuschen mit Schild
tank=["..dddd..",".d9999d.","d999999d","d999999d","d999999d","d444444d","d999999d","d999999d","d999999d","8d9999d8","88dddd88"]
hut=["...........","33333333333","37777777773","37aa7cc7aa3","37aa7cc7aa3","37777777773","3777aaa7773","3777aaa7773","3777aaa7773"]
dep=[]
for y in range(13):
    t = tank[y-2] if y>=2 else "........"
    hh = hut[y-4] if y>=4 else "..........."
    pump = "..bb." if y>=8 else (".." + ("8" if y>=6 else ".") + "..")
    sign = "bbbbbb" if y in (0,2) else ("b9999b" if y==1 else ("..8..." if y<5 else "......"))
    row = t + "..." + t + pump + hh
    dep.append(row)
# eigene Tankstelle (Nebelsoft): Tank, Vordach mit zwei Zapfsaeulen, Kassenhaeuschen,
# rundes rot-weisses Schild mit kraeftigem kursivem "NS" auf einem Mast
W,H=36,26
g=[['.']*W for _ in range(H)]
def put(x0,y0,rows_):
    for y,r in enumerate(rows_):
        for x,ch in enumerate(r):
            if ch!='.': g[y0+y][x0+x]=ch
put(0,H-11,tank)
# Vordach
for x in range(8,21): g[11][x]='b'; g[12][x]='9' if (x//3)%2 else 'b'; g[13][x]='d'
for y in range(14,H): g[y][9]='8'; g[y][19]='8'
# Zapfsaeulen
pump=[".99.","b99b","bbbb","bb9b","bbbb","bbbb","8888"]
put(10,H-7,pump); put(15,H-7,pump)
# Haeuschen
hut2=["ddddddddddddd","3777777777773","37aa77cc77aa3","37aa77cc77aa3","3777777777773","377777aa77773","377777aa77773","377777aa77773"]
put(22,H-8,hut2)
# rundes Schild 15x15, schmaler roter Ring, kraeftiges kursives NS
circ=[['.']*15 for _ in range(15)]
for y in range(15):
    for x in range(15):
        d=((x-7)**2+(y-7)**2)**0.5
        if d<=7.3: circ[y][x]='9' if d>=6.4 else 'b'
N=["b..b","bb.b","b.bb","b..b","b..b"]; SS=[".bbb","b...",".bb.","...b","bbb."]
for y in range(5):
    off=(2,2,1,1,0)[y]
    for x in range(4):
        if N[y][x]=='b': circ[5+y][2+x+off]='9'
    for x in range(4):
        if SS[y][x]=='b': circ[5+y][7+x+off]='9'
put(21,0,circ)
for y in range(15,H-8): g[y][28]='8'
dep=[''.join(r) for r in g]
S['depot']=dep

# Wasserfontaene (Bombe ins Meer), 4 Phasen, Unterkante = Wasserlinie
def splash(h, spread, seed, drops):
    random.seed(seed)
    w=16; g=[['.']*w for _ in range(24)]
    for y in range(24-h, 24):
        t=(y-(24-h))/max(1,h-1)          # 0 oben .. 1 unten
        half=2+int((1-t)*spread*(0.6 if h<12 else 1.0))+int(t*1.5)
        for x in range(8-half, 8+half):
            if random.random()<0.85: g[y][x]= '9' if (x+y)%3 else 'd'
    for k in range(drops):
        x=random.randint(1,14); y=random.randint(max(0,24-h-6),23-h//2)
        g[y][x]='9'
    return [''.join(r) for r in g]
S['splash0']=splash(7,4,1,3)
S['splash1']=splash(16,4,2,6)
S['splash2']=splash(22,5,3,10)
S['splash3']=splash(12,6,4,14)
# Blas des Wals: V-foermiger Spruehnebel
def spout(h, seed):
    random.seed(seed)
    w=14; g=[['.']*w for _ in range(16)]
    for y in range(16-h,16):
        t=(16-y)/h
        for side in (-1,1):
            cx=7+side*int(t*5)
            for x in (cx-1,cx,cx+1):
                if 0<=x<w and random.random()<0.7: g[y][x]= '9' if random.random()<0.7 else 'd'
    return [''.join(r) for r in g]
S['spout0']=spout(5,7)
S['spout1']=spout(11,8)
S['spout2']=spout(15,9)
# Wal (eigene Gestaltung): Ruecken mit Finne, Kopf links, Auge, Blasloch
S['whale']=[
"..........................d.............",
"..............ddddd......dff............",
"..........dddfffffffffffffffff..........",
".......ddffffffffffffffffffffffff.......",
".....dffffff2fffffffffffffffffffff2f....",
"...dffffffffffffffffffffffffffffffff2...",
"..dfafffffffffffffffffffffffffffffffff..",
".dffffffffffffffffffffffffffffffffffff2f",
"dddddddddddddddddddddddddddddddddddddddd",
"d9d9d9d9d9d9d9d9d9d9d9d9d9d9d9d9d9d9d9d.",
]

# ---- Palast (Level 2, 6, ...) und Burg (Level 4, 8, ...), aus Teilen zusammengesetzt ----
def box(w,h,fill):
    return [[fill]*w for _ in range(h)]
def rows(g): return [''.join(r) for r in g]
def onion(w,h,col,edge):
    g=box(w,h,'.')
    cx=(w-1)/2.0
    for y in range(1,h):
        t=(y-1)/(h-2)
        half=max(w*0.22, (w/2.0)*math.sin(math.pi*min(t,0.98)**0.8)) if t>0.08 else 0.6
        for x in range(w):
            if abs(x-cx)<=half: g[y][x]=col
        for x in range(w):
            if g[y][x]==col and (x==0 or g[y][x-1]=='.' or x==w-1 or g[y][x+1]=='.'): g[y][x]=edge
    g[0][int(cx)]='c'; g[0][int(cx)+1]='c'
    return g
# Maerchenschloss (eigene Gestaltung, angelehnt an Schloesser im Stil der Romantik):
# helle Mauern, viele schmale Bogenfenster, steile dunkle Daecher und Spitzhelme
def cone(w,h,col='1',edge='f',top=1.0):
    g=box(w,h,'.'); cx=(w-1)/2.0
    for y in range(h):
        half=top/2.0+y*(w-top)/2.0/(h-1)
        for x in range(w):
            if abs(x-cx)<half: g[y][x]=col
        for x in range(w):
            if g[y][x]==col and (x==0 or g[y][x-1]=='.' or x==w-1 or g[y][x+1]=='.'): g[y][x]=edge
    return g
def cwall(w,h,winrows,step,ww=1,x0=2):
    g=box(w,h,'9')
    for y in range(h): g[y][0]='d'; g[y][w-2]='d'; g[y][w-1]='d'
    for x in range(w): g[h-1][x]='7'; g[h-2][x]='8' if x%4==0 else '7'
    for wy in winrows:
        for wx in range(x0,w-3,step):
            for k in range(ww):
                g[wy][wx+k]='f'; g[wy+1][wx+k]='f'; g[wy+2][wx+k]='a'
            if ww>1: g[wy][wx]='9'; g[wy][wx+ww-1]='9'
    return g
def ring(g,y,col='3'):
    for x in range(len(g[0])): g[y][x]=col
def pad(g,w):
    l=(w-len(g[0]))//2; r=w-len(g[0])-l
    return [['.']*l+row+['.']*r for row in g]
def cas_tall():       # schlanker hoher Rundturm mit Spitzhelm, 8 breit
    body=cwall(8,42,(3,9,17,25,33),3)
    ring(body,0); ring(body,1,'d'); ring(body,13); ring(body,14,'d')
    return [list('...88...')]+cone(8,13)+body
def cas_turret():     # kleines Tuermchen, 6 breit
    body=cwall(6,30,(4,12,20),3)
    ring(body,0)
    return [list('..8...')]+cone(6,9)+body
def cas_square():     # kantiger Turm mit Zinnen und kleinem Helm, 12 breit
    body=cwall(12,42,(4,12,20,28),3)
    ring(body,0)
    crown=[list(''.join('9' if x%3!=2 else '.' for x in range(12)))]
    return pad(cone(8,8),12)+crown+body
def cas_palas():      # Hauptbau mit Erker und steilem Dach, 40 breit
    body=cwall(40,28,(3,9,15),4,2,3)
    for y in range(8,22):            # Erker (Balkone) links
        for x in range(5,15): body[y][x]='3' if y in (8,13,18) else ('f' if (x%3==1 and y%5!=3) else '7')
    ring(body,0)
    roof=cone(40,14,'1','f',top=10)
    for x in range(9,32,7): roof[6][x]='9'; roof[7][x]='f'   # Dachgauben
    return roof+body
def cas_wing():       # Seitenfluegel, 24 breit
    body=cwall(24,22,(4,11),4,2,3)
    ring(body,0)
    roof=cone(24,8,'1','f',top=8)
    return roof+body
def broken(g, keep, seed):
    random.seed(seed)
    h=len(g); w=len(g[0])
    out=[row[:] for row in g]
    cut=h-keep
    for x in range(w):
        c=cut+random.randint(-2,2)
        c=max(0,min(h-1,c))
        for y in range(c): out[y][x]='.'
        if c<h: out[c][x]=random.choice('8a8b')
    # leere obere Zeilen weglassen, damit das Teil unten buendig bleibt
    while out and all(ch=='.' for ch in out[0]): out.pop(0)
    return out
S['pal_tall']=rows(cas_tall())
S['pal_tall_b']=rows(broken(cas_tall(),16,3))
S['pal_turret']=rows(cas_turret())
S['pal_turret_b']=rows(broken(cas_turret(),12,6))
S['pal_square']=rows(cas_square())
S['pal_square_b']=rows(broken(cas_square(),18,7))
S['pal_palas']=rows(cas_palas())
S['pal_palas_b']=rows(broken(cas_palas(),22,4))
S['pal_wing']=rows(cas_wing())
S['pal_wing_b']=rows(broken(cas_wing(),14,5))
# Burg: graue Steine, Zinnen, Rundtuerme mit rotem Kegeldach
def stones(w,h):
    g=box(w,h,'d')
    for y in range(h):
        for x in range(w):
            if y%4==3 or (x+(y//4)*3)%7==0: g[y][x]='8'
    return g
def crenel(g):
    w=len(g[0])
    for x in range(w):
        if (x//3)%2: g[0][x]='.'; g[1][x]='.'
    return g
def cas_wall():
    w,h=30,22; g=crenel(stones(w,h))
    for y in range(8,h):                     # Tor
        for x in range(11,19):
            if not (y==8 and x in (11,18)): g[y][x]='a' if y>9 else '6'
    for x in range(11,19,2):
        for y in range(10,h): g[y][x]='8'
    return g
def cas_tower():
    w,h=14,30; g=stones(w,h)
    for y in range(8,18,9): g[y][6]='a'; g[y][7]='a'
    roof=box(w,12,'.')
    for y in range(12):
        half=(y+1)*7/12.0
        for x in range(w):
            if abs(x-6.5)<=half: roof[y][x]='b' if (x+y)%4 else '6'
    roof[0][6]='c'
    return roof+g
def cas_keep():
    w,h=24,36; g=crenel(stones(w,h))
    for y in range(10,30,8):
        for x in (6,7,16,17): g[y][x]='a'; g[y+1][x]='a'
    flag=box(w,8,'.')
    for y in range(8): flag[y][12]='8'
    for y in range(1,4):
        for x in range(13,13+y*2 if y<3 else 17): flag[y][x]='b'
    return flag+g
S['cas_wall']=rows(cas_wall())
S['cas_tower']=rows(cas_tower())
S['cas_keep']=rows(cas_keep())
S['cas_wall_b']=rows(broken(cas_wall(),12,6))
S['cas_tower_b']=rows(broken(cas_tower(),14,7))
S['cas_keep_b']=rows(broken(cas_keep(),16,8))
# Einschussloch mit Glut (wird auf die Gebaeude gelegt)
S['hole']=["..a8a.",".aabaa","a8aaba",".abaa.","..a8.."]
# gelandeter Pilot laeuft davon (2 Phasen)
S['walk0']=[".dd..",".dd..","eeee.",".ee..",".e.e.","e...e"]
S['walk1']=[".dd..",".dd..",".eee.",".ee..","..e..",".e.e."]
# Landescheinwerfer: gerasterter Lichtkegel und Lichtfleck am Boden
def beam(w,h):
    g=box(w,h,'.'); cx=(w-1)/2.0
    for y in range(h):
        half=2+y*(w/2.0-2)/(h-1)
        for x in range(w):
            d=abs(x-cx)
            if d<half and (x+y)%2==0 and (d<half*0.6 or (x//2+y)%3!=0): g[y][x]='c'
    return g
S['beam']=rows(beam(32,52))
S['spot']=["........cccccccccccccccccccc........",".cccccccccccccccccccccccccccccccccc.","...c.c.cccccccccccccccccccccccc.c.c."]
# ---- Hafen (eigene Gestaltung): Kneipe mit roter Leuchtreklame, Lagerhaus, Kran, Passanten ----
def grid(w,h,c='.'): return [[c]*w for _ in range(h)]
NEON={'C':[".bb","b..","b..","b..",".bb"],'L':["b..","b..","b..","b..","bbb"],'U':["b.b","b.b","b.b","b.b","bbb"],
 'B':["bb.","b.b","bb.","b.b","bb."],'D':["bb.","b.b","b.b","b.b","bb."],'I':["bbb",".b.",".b.",".b.","bbb"],
 'S':[".bb","b..",".b.","..b","bb."],'O':[".b.","b.b","b.b","b.b",".b."],'R':["bb.","b.b","bb.","b.b","b.b"],
 'E':["bbb","b..","bb.","b..","bbb"],'A':[".b.","b.b","bbb","b.b","b.b"]}
def pub(on,word):
    w,h=32,26; g=grid(w,h,'7')
    for x in range(w): g[0][x]='8'; g[1][x]='6'; g[2][x]='6'; g[h-1][x]='8'
    for y in range(3,h-1):
        for x in range(w):
            if (x*7+y*3)%11==0: g[y][x]='6'
    for y in range(4,11):
        for x in range(1,31): g[y][x]='a'
    neon='b' if on else '8'
    x0=(w-(len(word)*4-1))//2
    for k,ch in enumerate(word):
        L=NEON[ch]
        for y in range(5):
            for x in range(3):
                if L[y][x]=='b': g[5+y][x0+k*4+x]=neon
    for lx in (1,29):   # rote Laternen
        g[12][lx]='8'; g[13][lx]='b' if on else '6'; g[13][lx+1]='b' if on else '6'; g[14][lx]='b'; g[14][lx+1]='b'
    for wx in (4,23):
        for y in range(15,20):
            for x in range(wx,wx+5): g[y][x]='b' if x==wx or x==wx+4 else 'c'
    for y in range(17,h-1):
        for x in range(14,18): g[y][x]='a'
    g[16][15]='b'; g[16][16]='b'
    return rows(g)
for i,wd in enumerate(("CLUB","DISCO","BORDELL","BAR")):
    S['pub%d_on'%i]=pub(1,wd); S['pub%d_off'%i]=pub(0,wd)
def warehouse():
    w,h=32,20; g=grid(w,h,'d')
    for x in range(w): g[0][x]='8'; g[1][x]='8' if x%2 else 'd'; g[h-1][x]='8'
    for y in range(2,h-1):
        for x in range(0,w,3): g[y][x]='8'
    for y in range(7,h-1):
        for x in range(10,22): g[y][x]='f' if y%3 else '8'
    for x in range(4,28): g[4][x]='2'
    return rows(g)
S['warehouse']=warehouse()
def crane():
    w,h=32,44; g=grid(w,h)
    for x in range(1,32): g[4][x]='c'; g[6][x]='c'
    for x in range(1,32,2): g[5][x]='c'
    for y in range(7,10):
        for x in range(0,3): g[y][x]='d'
    for y in range(0,4): g[y][5]='c'; g[y][6]='c'
    for y in range(7,12):
        for x in range(4,10): g[y][x]='c'
    g[8][6]='2'; g[8][7]='2'; g[9][6]='2'; g[9][7]='2'
    for y in range(12,42):
        g[y][4]='c'; g[y][9]='c'
        k=(y-12)%8
        if k<4: g[y][5+k]='c'
        else: g[y][8-(k-4)]='c'
    for y in range(7,21): g[y][28]='8'
    g[21][27]='a'; g[21][28]='a'; g[22][28]='a'; g[22][29]='a'
    for x in range(1,13): g[42][x]='d'; g[43][x]='8'
    return rows(g)
S['crane']=crane()
# Rotlichtviertel: Frauen in Minirock, Top und Stiefeln; Matrosen; eine rosa Katze (rot-weiss gerastert)
S['lady0']=[".cc..",".33..",".bb..","3bb3.",".aa..",".33..",".33..",".aa.."]
S['lady1']=[".cc..",".33..",".bb3.","3bb..",".aa..",".33..",".33..",".aa.."]
S['sailor0']=[".99..",".33..","2992.",".99..",".22..",".2.2.","2...2"]
S['sailor1']=[".99..",".33..",".992.",".99..",".22..","..2..",".2.2."]
def catspr(rows_):
    out=[]
    for y,r in enumerate(rows_):
        out.append(''.join(('b' if (x+y)%2==0 else '9') if c=='P' else c for x,c in enumerate(r)))
    return out
S['cat0']=catspr([".P.P.......",".PPP......P","PaPP.....P.",".PPPPPPPPP.","..PPPPPPPP.","..P.P..P.P.",".P...P.P..P"])
S['cat1']=catspr([".P.P.......",".PPP.....P.","PaPP.....P.",".PPPPPPPPP.","..PPPPPPPP.","...PP...PP.","...P.P..P.P"])

# Tankwart (blauer Overall, Muetze), bringt ein Mettbroetchen
S['att0']=[".22....",".33....",".2223b3",".222...",".22....",".2.2...","2...2.."]
S['att1']=[".22....",".33....",".2223b3",".222...",".22....","..2....",".2.2..."]
S['att2']=[".22....",".33....",".2222..",".222...",".22....",".2.2...","2...2.."]
S['att3']=[".22....",".33....",".2222..",".222...",".22....","..2....",".2.2..."]
# nachts: Kaffeetasse (weiss) mit Dampf
S['attc0']=[".22..9.",".33.9..",".22299.",".222...",".22....",".2.2...","2...2.."]
S['attc1']=[".22.9..",".33..9.",".22299.",".222...",".22....","..2....",".2.2..."]
# Pilot im Rettungs-Schlauchboot (eigene Gestaltung), 2 Paddelphasen
S['raft0']=["....dd......","....dd..8...","...eeee8....",".cccccccccc.","cbcccccccbcc",".cccccccccc."]
S['raft1']=["....dd......","..8.dd......","...8eee.....",".cccccccccc.","cbcccccccbcc",".cccccccccc."]
# U-Boot (eigene Gestaltung): flacher Rumpf, Turm mit Raketenluke; Sehrohr fuer getaucht
S['sub']=[
"..............d.............",
"..............8.............",
"...........dddddd...........",
"...........8888888..........",
"...........8a8a888..........",
"....dddddddd8888888ddddd....",
"..dd888888888888888888888dd.",
".d888888888888888888888888d.",
"d8888888888888888888888888aa",
".8888888888888888888888888a.",
]
S['peri']=["dd",".8",".8",".8",".8"]
# Flak-Geschuetz auf dem eigenen Traeger
S['cgun']=["...aaaa","..d8...","dddd...","8888...","d88d..."]
S['ruin0']=[
"....8...........8.......",
"..887..8d....7.887..d...",
".8d7887d878.8778d7888...",
"8778d878d78878d87878d78.",
]
# Nebelbank: gerastert, damit Dahinterliegendes durchscheint
random.seed(21)
fr=[]
for y in range(10):
    r=''
    for x in range(80):
        cy=5; dy=abs(y-cy)/5.0
        dens=max(0.0,1.0-dy*dy)*(0.6+0.4*math.sin(x*0.15+1.3))
        on=((x+y)%2==0) and random.random()<dens*1.3
        r+= '9' if on else '.'
    fr.append(r)
S['fog0']=fr
S['moon']=[
"....cccc....",
"..cccccc99..",
".cccccccc99.",
".cccccc9cc9.",
"ccccccccccc9",
"cc9ccccccc99",
"ccccccccc999",
"cccccccc9999",
".cccccc9999.",
".ccc999999..",
"..99999999..",
"....9999....",
]
S['twinkle']=["9"]

# Sinkende Schiffe: Bug (links) taucht zuerst ab
NSINK=14  # 14 Phasen, je 8 Bilder (1 MB RAM)
def sink_frames(name, wl, P):
    src=S.get(name+'_d',S[name]); h=len(src); w=max(len(r) for r in src)
    src=[r.ljust(w,'.') for r in src]
    cx=w*0.55
    frames=[]
    for k in range(NSINK):
        f=k/(NSINK-1)
        th=math.radians(3+37*min(1.0,f*1.7))
        drop=(max(0.0,f-0.4)/0.6)**1.4*(wl+0.45*w*0.65+2)*0.72
        rows=[]
        for Y in range(h+P):
            r=''
            for X in range(w):
                yy=Y-P-drop+0.5-wl; xx=X+0.5-cx
                sx=xx*math.cos(th)-yy*math.sin(th)+cx
                sy=xx*math.sin(th)+yy*math.cos(th)+wl
                ix,iy=int(math.floor(sx)),int(math.floor(sy))
                c='.'
                if 0<=ix<w and 0<=iy<h: c=src[iy][ix]
                if Y>P+wl: c='.'
                elif Y==P+wl and c!='.': c='9' if (X+k)%3 else 'd'
                r+=c
            rows.append(r)
        S['%s_s%d'%(name,k)]=rows
sink_frames('ship',8,12)
sink_frames('cruiser',13,18)

# Mast mit Radar fuer die Traegerinsel (eigene Gestaltung)
S['mast']=[
"...999..........",
"..9...9.........",
".....d..........",
".....d....b.....",
"..8888d8888bb...",
"......d...b.....",
"......d.........",
"....dddddd......",
"....8d88d8......",
"......d.........",
"......d.........",
"...ddddddd......",
"...8888888......",
"......d.........",
"......d.........",
"......d.........",
"......d.........",
]
# geparkter Harrier (dunkler)
S['harrier_p']=[r.replace('d','D').replace('8','f').replace('D','8').replace('2','f').replace('9','d') for r in S['harrier']]

def flip(rows): return [r[::-1] for r in rows]
S['harrier_l'] = flip(S['harrier'])
S['gmis_r'] = flip(S['gmis_l'])
S['tank_r'] = flip(S['tank'])
S['tank1_r'] = flip(S['tank1'])
S['jeep_r'] = flip(S['jeep'])
S['jeep1_r'] = flip(S['jeep1'])
# befreundete Harrier (Begleiter, dunklere Lackierung wie die geparkten)
S['ally_r'] = S['harrier_p']
S['ally_l'] = flip(S['harrier_p'])
# feindlicher Traeger (eigene Gestaltung): olivgrauer Rumpf, Insel vorn links, gelbe Decksmarkierung,
# drei geparkte Jets; Fassung 1 beschaedigt (Brandflecken, ein Jet fehlt)
def ecar(dmg):
    w,h=160,24; g=grid(w,h)
    # Insel
    for y in range(4,13):
        for x in range(22,38): g[y][x]='e'
    for x in range(22,38): g[4][x]='8'
    for x in range(24,36,3): g[7][x]='a'; g[7][x+1]='a'
    for y in range(0,4): g[y][29]='8'
    for x in range(26,33): g[1][x]='d'
    g[0][28]='b'; g[0][30]='b'
    # Deck
    for x in range(2,158): g[13][x]='8'
    for x in range(2,158): g[14][x]='d'; g[15][x]='d'
    for x in range(44,150,8):
        for k in range(4): g[14][x+k]='c'
    # Rumpf, Bug links schraeg, Heck rechts gerade
    for y in range(16,h):
        k=y-16
        for x in range(6+k*2,156-k):
            g[y][x]='e' if y<21 else '8'
        if y==18:
            for x in range(6+k*2,156-k): g[y][x]='b'
    # geparkte Jets (Mini-Silhouetten)
    jets=(60,96,128) if not dmg else (60,128)
    for jx in jets:
        for x in range(jx,jx+14): g[12][x]='e'
        g[11][jx+11]='e'; g[10][jx+12]='e'; g[11][jx+2]='e'; g[12][jx]='8'
    if dmg:
        for (x,y) in ((70,14),(100,14),(101,15),(140,17),(30,9),(31,10),(88,19),(120,15)):
            g[y][x]='a'; g[y][x+1]='a'
            if y>0: g[y-1][x]='b'
    return rows(g)
S['ecar']=ecar(0)
S['ecar_d']=ecar(1)

out=['/* automatisch erzeugt von gfx.py */']
for name,rows in S.items():
    w=max(len(r) for r in rows); h=len(rows)
    rows=[r.ljust(w,".") for r in rows]
    W=(w+15)//16
    data=[W,h,w]
    for r in rows:
        r=r.ljust(W*16,'.')
        for wi in range(W):
            m=0;p=[0,0,0,0]
            for b in range(16):
                ch=r[wi*16+b]
                if ch=='.': continue
                c=int(ch,16); bit=1<<(15-b); m|=bit
                for k in range(4):
                    if c>>k&1: p[k]|=bit
            data+= [m]+p
    out.append('static const unsigned short spr_%s[] = {%s};'%(name,','.join(str(v) for v in data)))
for n in ('ship','cruiser'):
    out.append('static const unsigned short *const spr_%s_sink[%d] = {%s};'%(n,NSINK,','.join('spr_%s_s%d'%(n,k) for k in range(NSINK))))
out.append('#define SINK_N %d'%NSINK)
open('gfx.h','w').write('\n'.join(out)+'\n')
print('ok',len(S))
