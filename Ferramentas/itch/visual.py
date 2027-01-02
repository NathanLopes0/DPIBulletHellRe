"""
O VISUAL DOS PROFESSORES NA VERSAO DO ITCH.IO: a mesma roupa, com outro rosto (cabelo, barba e oculos). Quem
chama e o trocar-nomes.py, antes de renomear os arquivos. Precisa do Pillow e do numpy (python3-pil e
python3-numpy).

Cada professor tem uma funcao que redesenha o rosto do cartao (DPIBH<Nome>.png) numa grade de 64 x 64, em que
cada celula vale 2 x 2 pontos. Depois, passar() leva a diferenca entre o cartao de antes e o de agora para cada
quadro da folha animada: acha onde a cabeca esta e troca so o que era igual ao cartao, e assim a boca aberta, a
mao na frente e o piscar ficam. Uma pose nova, com a mesma cabeca, ja sai com o rosto novo.
"""

import random
import re
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import numpy as np
from PIL import Image

# As figuras do Como Jogar em que um professor aparece, com a largura de um quadro.
FIGURAS = {'Andre': ['Assets/Manual/cadeado.png', 'Assets/Manual/perguntar.png',
                     'Assets/Idiomas/ingles/Manual/perguntar.png']}
LARGURA_DA_FIGURA = 290
CASA_NO_MINIMO = .8   # quanto da cabeca do cartao tem de ser achado num quadro
PASTA = Path('.')
VAZ = (0, 0, 0, 0)


def h(s): return tuple(int(s[i:i+2],16) for i in (0,2,4))+(255,)
def abrir(nome): return Image.open(PASTA/'Assets/Teachers'/f'DPIBH{nome}').convert('RGBA')


class G:
    """O cartao na grade: b e o de antes, n o de agora."""
    def __init__(s,n): s.b=abrir(f'{n}.png').resize((64,64),0); s.n=s.b.copy(); s.r=random.Random(7)
    def g(s,x,y): return s.b.getpixel((x,y))
    def p(s,x,y,c): s.n.putpixel((x,y),c if isinstance(c,tuple) else h(c))
    def tex(s,x,y,cs):  # mechas: tom por coluna com ruido
        s.p(x,y,s.r.choices(cs,[6,3,1.6][:len(cs)])[0])
    def faixa(s,linhas,cs):
        for y,x0,x1 in linhas:
            for x in range(x0,x1+1): s.tex(x,y,cs)


def lucas():
    g=G('Lucas'); P='ffd19d'; S='f2c28c'
    for y in range(14,22):
        for x in range(20,44):
            if g.g(x,y)==h('100820') and not (y==19 and x in(27,28,36,37)) : g.p(x,y,P)
    for y in range(16,21):
        for x in (25,29,34,38): g.p(x,y,S)
    C=['7a5233','98704a','634026']; E='553620'; velho={h(c) for c in('472b09','583a0b','76551b','987430','361e0a')}
    for y in range(7,17):
        for x in range(20,44):
            if g.g(x,y) in velho: g.tex(x,y,C)
    g.faixa([(6,27,36),(7,24,39),(8,22,41),(9,22,41),(10,21,42),(11,21,26),(11,32,42),(12,21,24),(12,36,42),(13,21,24),(13,39,42)],C)
    for y in range(14,18): g.tex(21,y,C); g.tex(22,y,C); g.tex(41,y,C); g.tex(42,y,C)
    for x in list(range(25,29))+list(range(35,39)): g.p(x,14,E)
    for x in range(28,36): g.p(x,23,'634026')
    for y,a,b in((27,30,33),(28,29,34),(29,30,33)):
        for x in range(a,b+1): g.tex(x,y,['634026',E])
    return g
def michel():
    g=G('Michel'); P='f2c593'; S='edb87c'; F=(h('543e34'),h('342620'),h('967864'))
    for y in range(8,30):
        for x in range(17,47):
            if g.g(x,y) in F:
                borda=g.g(x-1,y)[3]==0 or g.g(x+1,y)[3]==0 or y>=28
                g.p(x,y,S if borda else P)
    C=['342620','543e34','2a1c18']
    g.faixa([(2,27,36),(3,24,39),(4,22,41),(5,21,42),(6,20,43),(7,20,43),(8,20,43),(9,20,26),(9,35,43),(10,20,23),(10,40,43),(11,20,22),(11,41,43),(12,20,21),(12,42,43),(13,20,21),(13,42,43),(14,20,21),(14,42,43),(15,20,20),(15,43,43)],C)
    for x in range(27,37): g.p(x,23,'342620')
    for x in list(range(25,28))+list(range(36,39)): g.p(x,24,'342620')
    return g
def sabrina():
    g=G('Sabrina'); P='fae2d2'; H={h(c) for c in('1c1414','342624','543e38')}
    for y in range(13,22):
        for x in range(20,46):
            if g.g(x,y) in (h('ccac70'),h('aa8a56')): g.p(x,y,P)
    for y in range(24,50):
        for x in range(12,54):
            if g.g(x,y) in H:
                fica = (y<=26 and 17<=x<=47) or (y==27 and 18<=x<=46)
                if not fica: g.p(x,y,VAZ)
    C=['1c1414','342624','543e38']
    g.faixa([(9,24,42),(10,23,42),(11,23,31),(11,35,42)],C)
    return g
def ricardo():
    g=G('Ricardo'); K='2a2430'; C=['aeb5bd','ccd2d8','8e92a0']
    pele={h('ffd19d'),h('f2c28c')}
    for y in range(19,30):
        for x in range(20,44):
            if g.g(x,y) in pele and y<=28:
                lado = x<=23+(y-19)//3 or x>=40-(y-19)//3
                if 22<=x<=41 and (lado or y>=26 or (y in(22,23) and 27<=x<=37)): g.tex(x,y,C)
    for x0 in (24,33):
        for x in range(x0+1,x0+6): g.p(x,13,K); g.p(x,19,K)
        for y in range(14,19): g.p(x0,y,K); g.p(x0+6,y,K)
    for x in (31,32): g.p(x,15,K)
    for x in (22,23,40,41): g.p(x,15,K)
    return g
O=15   # as colunas das funcoes abaixo contam daqui
def cores(t): return {h(c) for c in t.split()}
def pinta(g,cel,cs):
    for c,y in cel: g.tex(c+O,y,cs)
def troca(g,de,para,y0,y1,c0=0,c1=38,fora=()):
    for y in range(y0,y1+1):
        for c in range(c0,c1+1):
            if (c,y) not in fora and g.g(c+O,y) in de: g.p(c+O,y,para)
def limpa(g,barba,pele,sombra,y0,y1,fora=()):
    for y in range(y0,y1+1):
        for c in range(0,36):
            x=c+O
            if (c,y) in fora or g.g(x,y) not in barba: continue
            g.p(x,y,sombra if g.g(x-1,y)[3]==0 or g.g(x+1,y)[3]==0 or g.g(x,y+1)[3]==0 or y==y1 else pele)
def barba(g,pele,cs,y0,yq,y1,bigode=()):
    for y in range(y0,y1+1):
        face=[x for x in range(O,52) if g.g(x,y)[3]]
        a,b=face[0],face[-1]
        for x in range(a,b+1):
            if g.g(x,y) in pele and (min(x-a,b-x)<=(y-y0)//2 or y>=yq): g.tex(x,y,cs)
    for c,y in bigode:
        if g.g(c+O,y) in pele: g.tex(c+O,y,cs)
def oculos(g,e,d,y0,y1,K,ponte,hastes=()):
    for a,b in(e,d):
        for c in range(a+1,b): g.p(c+O,y0,K); g.p(c+O,y1,K)
        for y in range(y0+1,y1): g.p(a+O,y,K); g.p(b+O,y,K)
    for c in range(e[1]+1,d[0]): g.p(c+O,ponte,K)
    for c in hastes: g.p(c+O,ponte,K)
def R_(y,a,b): return [(c,y) for c in range(a,b+1)]
def andre():
    g=G('Andre'); C=['823e2c','a25438','662c26']
    pinta(g,R_(1,9,24)+R_(2,7,26)+R_(3,5,28)+R_(4,4,29)+R_(5,4,29)+R_(6,4,10)+R_(6,22,29)+R_(7,4,7)+R_(7,26,29)+[(4,8),(5,8),(28,8),(29,8),(4,9),(29,9),(4,10),(29,10)],C)
    for c in list(range(8,14))+list(range(20,26)): g.p(c+O,11,'823e2c')
    barba(g,cores('ffd19d f2c28c'),C,19,27,29,R_(23,11,22)+R_(24,10,23)); return g
def salles():
    g=G('Salles'); C=['42180d','64321e','30100c']; P='ffd19d'
    troca(g,cores('100820'),P,12,18,4,28,{(c,y) for y in(15,16) for c in(11,12,22,23)})
    for y in range(13,18):
        for c in (9,13,20,24): g.p(c+O,y,'f2c28c')
    pinta(g,R_(4,9,24)+R_(5,7,26)+R_(6,6,27)+R_(7,5,27)+R_(8,5,14)+R_(8,21,27)+R_(9,5,10)+R_(9,24,27)+R_(10,5,7)+R_(10,26,27),C)
    for c in list(range(8,13))+list(range(21,26)): g.p(c+O,11,'42180d')
    pinta(g,R_(23,11,21)+R_(24,10,22),C); return g
def thiago():
    g=G('Thiago'); C=['2c1e18','463024','624634']
    pinta(g,R_(1,11,22)+R_(2,9,24)+R_(3,8,25)+R_(4,7,26)+R_(5,6,27)+R_(6,5,27)+R_(7,5,28)+R_(8,5,28)+R_(9,5,28)+[(5,10),(28,10)],C)
    oculos(g,(8,14),(18,24),14,19,'7a2e2a',16,(6,7,25,26))
    pinta(g,R_(27,12,20)+R_(28,13,19)+R_(29,14,18),C); return g
def luizinho():
    g=G('Luizinho'); C=['162e46','03091f','365870']
    troca(g,cores('919194'),'ffd19d',14,18)
    for c in list(range(9,14))+list(range(19,24)): g.p(c+O,13,'162e46')
    pinta(g,R_(4,10,22)+R_(5,8,24)+R_(6,7,25)+R_(7,6,25)+R_(8,6,11)+R_(8,20,25)+R_(9,6,8)+R_(9,24,25)+R_(10,6,7)+R_(11,6,7)+R_(12,6,7),C)
    pinta(g,R_(24,11,22)+R_(25,10,23),C); return g
def vladimir():
    g=G('Vladimir'); B=cores('767472 7c7874 aaa6a0 dedcd6 625e5a 9c9a96')
    limpa(g,B,'e2b086','ce9870',20,30,set(R_(23,11,20)))
    limpa(g,B,'ce9870','ce9870',31,31)
    oculos(g,(9,15),(18,24),14,19,'2a2430',16,(7,8,25)); return g
def arroyo():
    g=G('Arroyo'); C=['401e10','1f0802','643820']
    barba(g,cores('f2c593 edb87c'),C,18,27,29,R_(23,11,20)+R_(24,10,21)); return g
def julio():
    g=G('Julio'); C=['1f0a03','3c2113','603c26']
    limpa(g,cores('1f0a03 3c2113 603c26 140503 422614 0c0102 120101 3a1805'),'c9975d','bc7d4c',21,29)
    pinta(g,R_(1,11,22)+R_(2,9,24)+R_(3,8,25)+R_(4,7,26)+R_(5,7,26)+R_(6,7,26)+R_(7,7,26)+R_(8,7,26)+R_(9,7,10)+R_(9,23,26)+R_(10,7,8)+R_(10,25,26),C)
    oculos(g,(9,15),(18,24),14,19,'e8ecf0',16,(8,25)); return g
def marialucia():
    g=G('MariaLucia'); H=cores('100820 281d4a 0a0314 443670 06020c'); C=['100820','281d4a','443670']
    troca(g,cores('100820'),'f2c593',13,19,6,26,{(c,y) for y in(16,17) for c in(11,12,22,23)})
    for c in list(range(8,13))+list(range(20,25)): g.p(c+O,12,'281d4a')
    for y in range(20,38):
        for x in range(O,52):
            if g.g(x,y) in H: g.p(x,y,VAZ)
    pinta(g,R_(1,13,19)+R_(2,12,20)+R_(3,11,21)+R_(4,12,20)+R_(5,13,15),C); pinta(g,R_(4,13,19),['ffce5c'])
    return g
def vitor():
    g=G('Vitor'); B=cores('504c4a 96928e d6d4d0 767270 706e70 a6a4a4 424042 403a38')
    limpa(g,B,'f4d0b0','e4b896',20,31,set(R_(23,11,21)))
    for y in range(0,33):
        m=6 if y>=5 else 9-y//2
        for c in range(0,38):
            if (c<m or c>34-m+1) and g.g(c+O,y)[3] and not(y>=32): g.p(c+O,y,VAZ)
    for y in range(20,32):                                     # o queixo, sem a barba que o alargava
        m=max(0,(y-24))
        for c in range(0,38):
            if (c<6+m or c>27-m) and g.g(c+O,y)[3]: g.p(c+O,y,VAZ)
        if y<30: g.p(6+m+O,y,'e4b896'); g.p(27-m+O,y,'e4b896')
    return g
def goulart():
    g=G('Goulart'); C=['3e3e46','606068','222228']
    troca(g,cores('b8bac2'),'ffd19d',15,19)
    barba(g,cores('ffd19d f2c28c'),C,20,28,30,R_(24,13,22)+R_(25,12,23)); return g
def daniel():
    g=G('Daniel'); C=['c0a68a','aa9278','967456']
    limpa(g,cores('9e7e60 c0aa92'),'e6b48c','d09c74',16,29)
    pinta(g,R_(1,11,22)+R_(2,9,24)+R_(3,8,25)+R_(4,7,26)+R_(5,7,26)+R_(6,7,26)+R_(7,7,26)+R_(8,7,17)+R_(8,24,26)+R_(9,7,12)+R_(9,25,26)+R_(10,7,9)+R_(10,26,26)+[(7,11),(7,12),(26,11),(26,12),(7,13),(26,13),(7,14),(26,14)],C)
    pinta(g,R_(22,11,22)+R_(23,10,23)+[(10,24),(23,24)],['8a6a4e','967456']); return g
def mauro():
    g=G('Mauro'); C=['362620','523c30','422e26']
    troca(g,cores('b2becc'),'f0c49e',15,19)
    for y in range(20,29):
        for x in range(O,52):
            if g.g(x,y)==h('d6ac8e'): g.tex(x,y,C)
    barba(g,cores('f0c49e deaa82'),C,20,27,29); return g
def ferreira():
    g=G('Ferreira')
    limpa(g,cores('241914 32231b 241814'),'eac0a2','d4a486',16,30)
    oculos(g,(8,14),(18,24),14,19,'8c2f2a',16,(6,7,25,26)); return g
def hugo():
    g=G('Hugo')
    limpa(g,cores('3e2e26'),'f2c593','edb87c',14,31,{(c,y) for y in range(26,31) for c in range(12,22)})
    for y in range(26,31):
        for c in range(0,28):
            if g.g(c+O,y)==h('3e2e26') and (c<12 or c>21) and y>=29: g.p(c+O,y,'edb87c')
    oculos(g,(8,14),(19,25),14,19,'5c5c64',16,(6,7,26,27)); return g
T={'Andre':andre,'Salles':salles,'Ricardo':ricardo,'Thiago':thiago,'Luizinho':luizinho,'Vladimir':vladimir,'Arroyo':arroyo,'Julio':julio,'MariaLucia':marialucia,'Lucas':lucas,'Vitor':vitor,'Goulart':goulart,'Daniel':daniel,'Michel':michel,'Sabrina':sabrina,'Mauro':mauro,'Ferreira':ferreira,'Hugo':hugo}
# Cartoes desenhados ponto a ponto, e nao de 2 em 2: o que sobra do traco fino sai por cor, numa caixa.
# (cores, x0, x1, y0, y1, [caixas que ficam: as pupilas], cor nova)
CAB='100820 281d4a 0a0314 443670 06020c'; BJ='1f0a03 3c2113 603c26 140503 422614 0c0102 120101 3a1805 240903'
FINO={'Lucas':[('100820',40,87,31,44,[(55,57,35,40),(73,75,35,40)],'ffd19d')],
      'MariaLucia':[('100820',40,85,26,41,[(53,55,33,35),(75,77,33,35)],'f2c593'),(CAB,0,127,41,78,[],None)],
      'Luizinho':[('919194',40,87,26,40,[],'ffd19d')],
      'Julio':[(BJ,40,90,43,62,[],'c9975d')]}

def passar(base,novo,folha):
    """Leva a diferenca entre os dois cartoes para cada quadro: acha o deslocamento da cabeca e troca so o que
    esta igual ao cartao (a mao na frente e a boca aberta ficam)."""
    b=np.array(base); n=np.array(novo); f=np.array(folha); f0=f.copy()
    mud=np.argwhere((b!=n).any(2)); pes=np.argwhere(b[:60,:,3]>128)
    H,W=f.shape[:2]; rel=[]
    for fy in range(0,H,128):
        for fx in range(0,W,128):
            q=f[fy:fy+128,fx:fx+128]
            if not (q[:,:,3]>0).any(): continue
            best=None
            for dy in range(-5,6):
                for dx in (0,2,4,-2):
                    y=pes[:,0]+dy; x=pes[:,1]+dx; ok=(y>=0)&(y<128)&(x>=0)&(x<128)
                    k=(q[y[ok],x[ok]]==b[pes[ok,0],pes[ok,1]]).all(1).sum()
                    if best is None or k>best[0]: best=(k,dy,dx)
            casa,dy,dx=best
            torto=casa<.9*len(pes)
            if torto:
                # O quadro rasgado (o Ferreira com poucos FPS): cada linha foi para um lado. Desentorta, troca
                # o rosto e entorta de volta.
                vai=[]
                for Y in range(128):
                    by=Y-dy; cheio=np.flatnonzero(b[by,:,3]>128) if 0<=by<84 else []
                    conta=lambda d: sum((q[Y,X+d]==b[by,X]).all() for X in cheio if 0<=X+d<128)
                    vai.append(max(range(-16,17),key=lambda d:(conta(d),-abs(d))) if len(cheio) else 0)
                for Y,d in enumerate(vai): q[Y]=np.roll(q[Y],-d,0)
                f0[fy:fy+128,fx:fx+128]=q; dx=0
                y=pes[:,0]+dy; casa=(q[y,pes[:,1]]==b[pes[:,0],pes[:,1]]).all(1).sum()
            y=mud[:,0]+dy; x=mud[:,1]+dx
            ok=(y>=0)&(y<128)&(x>=0)&(x<128); m=mud[ok]; y=y[ok]; x=x[ok]
            o=b[m[:,0],m[:,1]]; a=q[y,x]
            ig=((a==o).all(1))|((a[:,3]==0)&(o[:,3]==0))
            q[y[ig],x[ig]]=n[m[ig,0],m[ig,1]]
            # O queixo e o cabelo que se mexem sozinhos: o ponto que nao bate segue o mais perto, na mesma
            # coluna, que tinha a cor dele (ou outra que saiu do desenho).
            col={}
            for (my,mx) in mud:
                if my>=40: col.setdefault(mx,[]).append(my)
            ficou={tuple(v) for v in n[40:84].reshape(-1,4)}
            saiu={tuple(b[my,mx]) for my,mx in mud if my>=40}-ficou
            for Y in range(40,88):
                for mx,ys in col.items():
                    X=mx+dx
                    if not 0<=X<128: continue
                    c=tuple(q[Y,X]); by=Y-dy
                    if c[3]==0 or (c!=tuple(f0[fy+Y,fx+X])) or (0<=by<128 and c==tuple(b[by,mx])): continue
                    bons=[my for my in ys if tuple(b[my,mx])==c] or ([my for my in ys if tuple(b[my,mx]) in saiu] if c in saiu else [])
                    if not bons: continue
                    my=min(bons,key=lambda v:abs(v-by))
                    if abs(my-by)<=8: q[Y,X]=n[my,mx]
            if torto:
                for Y,d in enumerate(vai): q[Y]=np.roll(q[Y],d,0)
            rel.append((round(casa/len(pes),2),dy,dx,int((~ig).sum()),int((~ok).sum())))
    return Image.fromarray(f),rel

def cartao(nome):
    """(de antes, de agora): o cartao inteiro, no tamanho do arquivo."""
    g=T[nome](); o=abrir(f'{nome}.png'); n=o.copy()
    for y in range(128):
        for x in range(128):
            c=(x//2,y//2)
            if g.b.getpixel(c)!=g.n.getpixel(c): n.putpixel((x,y),g.n.getpixel(c))
    for cs,x0,x1,y0,y1,fica,nova in FINO.get(nome,[]):
        cs=cores(cs)
        for y in range(y0,y1+1):
            for x in range(x0,x1+1):
                c=(x//2,y//2)
                if o.getpixel((x,y)) in cs and not any(a<=x<=b and p<=y<=q for a,b,p,q in fica):
                    if g.b.getpixel(c)==g.n.getpixel(c) or n.getpixel((x,y))==o.getpixel((x,y)):
                        n.putpixel((x,y),h(nova) if nova else VAZ)
                elif any(a<=x<=b and p<=y<=q for a,b,p,q in fica): n.putpixel((x,y),o.getpixel((x,y)))
    return o,n


def na_figura(base, novo, figura):
    """O mesmo, nas figuras do Como Jogar: o professor inteiro, em algum lugar de cada quadro."""
    b, n, f = np.array(base), np.array(novo), np.array(figura)
    pes = np.argwhere(b[:60, :, 3] > 128)[::7]
    mud = np.argwhere((b != n).any(2))
    for fx in range(0, f.shape[1], LARGURA_DA_FIGURA):
        q = f[2:-2, fx + 2:fx + LARGURA_DA_FIGURA - 2]   # sem a moldura
        melhor = (0, 0, 0)
        for dy in range(-30, 60):
            for dx in range(70, 90):
                p = pes[(pes[:, 0] + dy >= 0)]
                if len(p) < len(pes) * .4:
                    continue
                k = (q[p[:, 0] + dy, p[:, 1] + dx] == b[p[:, 0], p[:, 1]]).all(1).mean()
                melhor = max(melhor, (k, dy, dx))
        k, dy, dx = melhor
        if k < CASA_NO_MINIMO:
            raise SystemExit(f'visual.py: nao achei o professor no quadro {fx // LARGURA_DA_FIGURA} da figura')
        m = mud[mud[:, 0] + dy >= 0]
        a = q[m[:, 0] + dy, m[:, 1] + dx]
        o = b[m[:, 0], m[:, 1]]
        ig = (a == o).all(1) | (o[:, 3] == 0)
        m = m[ig]
        q[m[:, 0] + dy, m[:, 1] + dx] = n[m[:, 0], m[:, 1]]
    return Image.fromarray(f)


def _um(pasta, nome):
    """Troca os arquivos de um professor."""
    global PASTA
    PASTA = Path(pasta)
    base, novo = cartao(nome)
    folha, quadros = passar(base, novo, abrir(f'{nome}Animado.png'))
    pior = min(q[0] for q in quadros)
    if base == novo or pior < CASA_NO_MINIMO:
        raise SystemExit(f'visual.py: {nome}: a cabeca da folha nao e mais a do cartao (o pior quadro: {pior})')
    saida = {f'Assets/Teachers/DPIBH{nome}.png': novo, f'Assets/Teachers/DPIBH{nome}Animado.png': folha}
    for f in FIGURAS.get(nome, []):
        saida[f] = na_figura(base, novo, Image.open(PASTA / f).convert('RGBA'))
    for f, imagem in saida.items():
        imagem.save(PASTA / f)


def trocar_visual(pasta):
    """Troca o rosto dos professores em 'pasta'. Para se um deles estiver sem rosto novo."""
    professores = Path(pasta) / 'Assets/Teachers'
    todos = {m.group(1) for m in (re.match(r'DPIBH(\w+?)Animado\.png$', p.name) for p in professores.iterdir()) if m}
    if todos != set(T):
        raise SystemExit(f'visual.py: sem rosto novo ou sem folha: {sorted(todos ^ set(T))}')
    with ProcessPoolExecutor() as fila:
        list(fila.map(_um, [str(pasta)] * len(T), T))
    print(f'{len(T)} professores com o rosto novo')
