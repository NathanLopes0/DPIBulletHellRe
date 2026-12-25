#!/usr/bin/env python3
"""As animacoes dos professores de arte final, a partir do desenho parado.

Os professores de arte final (128x128, desenhados em pixels de 2x2) seguem o
mesmo molde de corpo: a cabeca, o tronco com a gola, os dois bracos abertos
para baixo e as duas pernas, separadas por um vao no meio. Este script acha
essas partes no desenho e as move, sem desenhar nada novo:

    Idle        0-3    a respiracao: o corpo de cima desce 2 px e volta
    Andando     4-7    o passo: uma perna sobe, o corpo balanca, os bracos
                       vao ao contrario
    Atacando    8-11   os bracos sobem, como quem lanca as questoes
    Perguntado  12-15  recebendo as perguntas: um aceno com a cabeca e a mao
                       levantada, de quem pede a vez - sem tremer nem piscar,
                       para nao parecer que doeu

Quem usa rabo de cavalo (RABOS: o Hugo) tem o rabo numa camada a parte, achada
pelas cores so dele: ela vai por tras do corpo, anda com a cabeca e balanca no
passo, no ataque e no aceno.

O quadro 0 e o desenho de sempre. Todo deslocamento e de 2 px: a grade do
desenho nao quebra. A folha (4x4 quadros de 128) vai para
Assets/Teachers/DPIBH<Nome>Animado.png e .json; o retrato parado continua sendo
o DPIBH<Nome>.png, que e o que os menus e o Hugo mostram. A ordem dos quadros e
a de PoseDoProfessor.h (Source/Regras): mudou aqui, muda la.

Quem tem cartao ou arte provisoria fica de fora (nao ha corpo para mexer). Um
professor desenhado de novo precisa rodar isto de novo:

    python3 Ferramentas/animar_professores.py            # todos da lista
    python3 Ferramentas/animar_professores.py Goulart    # so um
"""
from PIL import Image
import json
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
from desenhar_retratos import RABO_DO_HUGO  # noqa: E402

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PASTA = os.path.join(RAIZ, "Assets", "Teachers")
# Os de arte final, no molde de corpo inteiro.
# Quem tem rabo de cavalo, e as cores dele (as mesmas do desenho, que so o rabo usa).
RABOS = {"Hugo": RABO_DO_HUGO}
PROFESSORES = ["Andre", "Arroyo", "Goulart", "Hugo", "Julio", "Lucas", "Luizinho", "MariaLucia", "Michel", "Ricardo",
               "Sabrina", "Salles", "Thiago", "Vitor", "Vladimir", "Daniel", "Mauro"]

LADO = 128
ANIMACOES = [("Idle", 4), ("Andando", 4), ("Atacando", 4), ("Perguntado", 4)]


def opaco(px, x, y):
    return 0 <= x < LADO and 0 <= y < LADO and px[x, y][3] > 0


class Partes:
    """O desenho cortado em camadas: cada uma e um dicionario (x, y) -> cor."""

    def __init__(self, im, rabo=()):
        px = im.load()
        self.px = px
        cols = lambda y: [x for x in range(LADO) if opaco(px, x, y)]
        # Onde as pernas se separam: a primeira linha, de baixo do tronco, com o vao no meio.
        self.pernas = LADO
        for y in range(90, LADO):
            xs = cols(y)
            if xs and not opaco(px, 63, y) and not opaco(px, 64, y) and min(xs) < 60 < 68 < max(xs):
                self.pernas = y
                break
        # O tronco: nas linhas em que as maos aparecem soltas (com vao entre elas e o corpo), o
        # pedaco do meio e o tronco. A maior largura dele nessas linhas separa os bracos.
        def meio(y):
            e = d = 64
            while opaco(px, e - 1, y):
                e -= 1
            while opaco(px, d + 1, y):
                d += 1
            return e, d
        soltas = []
        for y in range(60, self.pernas):
            e, d = meio(y)
            xs = cols(y)
            if opaco(px, 64, y) and xs and min(xs) < e and max(xs) > d:
                soltas.append((y, e, d))
        self.troncoE = min(e for _, e, _ in soltas)
        self.troncoD = max(d for _, _, d in soltas)
        self.medida = max(y for y, _, _ in soltas) + 3
        # Os bracos: o que, entre o ombro e as pernas, fica fora do tronco.
        self.bracoE, self.bracoD, self.corpo, self.pernaE, self.pernaD = {}, {}, {}, {}, {}
        self.ombro = None
        for y in range(LADO):
            for x in range(LADO):
                if not opaco(px, x, y):
                    continue
                c = px[x, y]
                if y >= self.pernas:
                    (self.pernaE if x < 64 else self.pernaD)[(x, y)] = c
                elif 60 <= y < self.medida and x < self.troncoE:
                    self.bracoE[(x, y)] = c
                elif 60 <= y < self.medida and x > self.troncoD:
                    self.bracoD[(x, y)] = c
                else:
                    self.corpo[(x, y)] = c
        # O cabelo comprido que cai pelos lados (o da Maria Lucia) nao e braco: e o que tem cor de
        # cabelo (as cores da cabeca que nao estao na roupa nem na mao) e vem descendo, encostado,
        # do cabelo que ja e do corpo. Uma sombra solta no meio do braco nao encosta: fica no braco.
        # A roupa e a do meio do tronco: o cabelo que desce ate o peito (o da Sabrina) passa pelas
        # beiradas dele e nao pode virar roupa.
        roupa = {c for (x, y), c in self.corpo.items() if 64 <= y < self.pernas and 54 <= x <= 73}
        vizinhos = ((1, 0), (-1, 0), (0, 1), (0, -1))
        for braco in (self.bracoE, self.bracoD):
            fundo = max(y for (_, y) in braco)
            mao = {c for (x, y), c in braco.items() if y >= fundo - 6}
            cabelo = {c for (x, y), c in self.corpo.items() if y < 30} - mao - roupa
            desceu = True
            while desceu:
                desceu = False
                for (x, y), c in list(braco.items()):
                    if c in cabelo and any(self.corpo.get((x + a, y + b)) in cabelo for a, b in vizinhos):
                        self.corpo[(x, y)] = braco.pop((x, y))
                        desceu = True
        ys = [y for (_, y) in list(self.bracoE) + list(self.bracoD)]
        self.ombro = min(ys) if ys else 76
        # A pele do braco que ja entra na coluna do tronco (o sovaco, o pulso encostado) tambem e
        # braco: sem isso, quando ele sobe, fica uma mancha cor de pele no lugar.
        crescidos = []
        for braco, borda in ((self.bracoE, self.troncoE), (self.bracoD, self.troncoD)):
            pele = {c for (x, y), c in braco.items() if y >= max(y for (_, y) in braco) - 6}
            cresceu = True
            while cresceu:
                cresceu = False
                for (x, y), c in list(self.corpo.items()):
                    if y >= self.ombro and abs(x - borda) <= 6 and c in pele and any((x + a, y + b) in braco for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                        braco[(x, y)] = self.corpo.pop((x, y))
                        cresceu = True
                        crescidos.append((x, y))
        # O buraco que a pele deixa no tronco e tapado com a cor do tronco ao lado (para dentro):
        # com o braco no lugar ninguem ve o remendo; com o braco no alto, o tronco fica inteiro.
        for (x, y) in sorted(crescidos, key=lambda k: abs(k[0] - 64)):
            passo = 1 if x < 64 else -1
            xi = x + passo
            while (xi, y) not in self.corpo and abs(xi - 64) > 0:
                xi += passo
            if (xi, y) in self.corpo:
                self.corpo[(x, y)] = self.corpo[(xi, y)]
        # O fim do tronco (a barra da camisa, a bermuda): vai por baixo, parado, para que o vao
        # nao abra quando o corpo de cima sobe.
        # O rabo de cavalo (o do Hugo): as cores so dele viram uma camada a parte, que balanca.
        self.rabo = {}
        for camada in (self.corpo, self.bracoE, self.bracoD):
            for k, c in list(camada.items()):
                if c in rabo:
                    self.rabo[k] = camada.pop(k)
        self.barra = {k: c for k, c in self.corpo.items() if k[1] >= self.pernas - 8}


def mover(camada, dx=0, dy=0):
    return {(x + dx, y + dy): c for (x, y), c in camada.items()}


def erguer(braco, ombro, quanto):
    """O braco girado em volta do ombro: 0 e o de sempre (para baixo), 1 e meio erguido (cada
    coluna sobe metade do que desce, em passos de 2 px) e 2 e para cima - o braco espelhado na
    linha do ombro, com a mesma forma e grossura, a manga junto ao corpo e a mao la no alto."""
    if quanto >= 2:
        return {(x, 2 * ombro + 1 - y): c for (x, y), c in braco.items()}
    topo = {}
    for (x, y) in braco:
        topo[x] = min(topo.get(x, y), y)
    novo = {}
    for (x, y), c in braco.items():
        desce = topo[x] - ombro
        dy = -int(round(desce * quanto / 2.0 / 2.0)) * 2 if quanto <= 1 else -desce - int(round(desce * (quanto - 1) / 2.0)) * 2
        novo[(x, y + dy)] = c
    return novo


def compor(*camadas):
    """As camadas na ordem: a de depois cobre a de antes."""
    im = Image.new("RGBA", (LADO, LADO), (0, 0, 0, 0))
    px = im.load()
    for camada in camadas:
        for (x, y), c in camada.items():
            if 0 <= x < LADO and 0 <= y < LADO:
                px[x, y] = c
    return im


def quadros(base, rabo=()):
    p = Partes(base.convert("RGBA"), rabo)
    cabecaTronco = p.corpo
    e, d = p.bracoE, p.bracoD
    pe, pd = p.pernaE, p.pernaD
    q = []
    barra = p.barra
    # O rabo de cavalo anda com a cabeca e, da altura do elastico para baixo, balanca 'lado' pixels
    # (positivo = para fora do corpo). Ele fica atras da cabeca: a camada vai por baixo do corpo, e o
    # rabo parado fica por baixo do que balancou, para nao abrir buraco entre ele e a cabeca. Sem
    # rabo, a camada e vazia.
    preso = min((y for (_, y) in p.rabo), default=0) + 8
    fora = 1 if sum(x for (x, _) in p.rabo) >= 64 * len(p.rabo) else -1

    def balanco(lado, dy):
        parado = mover(p.rabo, 0, dy)
        parado.update({(x + (fora * lado if y >= preso else 0), y + dy): c for (x, y), c in p.rabo.items()})
        return parado

    # Idle: a respiracao.
    for dy in (0, 0, 2, 2):
        q.append(compor(barra, pe, pd, balanco(0, dy), mover(cabecaTronco, 0, dy), mover(e, 0, dy),
                        mover(d, 0, dy)))
    # Andando: o passo. A perna que sobe some um pouco por baixo do tronco; o rabo vai e volta.
    passos = [(-2, 0, -2, 2), (0, 0, 0, 0), (0, -2, 2, -2), (0, 0, 0, 0)]
    for i, (sobeE, sobeD, bE, bD) in enumerate(passos):
        bob = -2 if i in (1, 3) else 0
        q.append(compor(barra, mover(pe, 0, sobeE), mover(pd, 0, sobeD), balanco((2, 0, -2, 0)[i], bob),
                        mover(cabecaTronco, 0, bob), mover(e, 0, bob + bE), mover(d, 0, bob + bD)))
    # Atacando: os bracos sobem e voltam; no alto, o rabo abre para fora.
    for quanto, dy in ((1, 0), (2, -2), (2, -2), (1, 0)):
        q.append(compor(barra, pe, pd, balanco(2 if quanto == 2 else 0, dy), mover(cabecaTronco, 0, dy),
                        mover(erguer(e, p.ombro, quanto), 0, dy), mover(erguer(d, p.ombro, quanto), 0, dy)))
    # Perguntado: o aceno, e a mao (a da direita de quem olha) levantada; o rabo segue a cabeca.
    for aceno, quanto in ((2, 1), (0, 2), (2, 1), (0, 2)):
        cabeca = {k: c for k, c in cabecaTronco.items() if k[1] < p.ombro - 12}
        resto = {k: c for k, c in cabecaTronco.items() if k[1] >= p.ombro - 12}
        q.append(compor(barra, pe, pd, balanco(2 if aceno else 0, aceno), resto, mover(cabeca, 0, aceno), e,
                        erguer(d, p.ombro, quanto)))
    return q


def folha(base, nome, app="animar_professores.py", rabo=()):
    qs = quadros(base, rabo)
    colunas = 4
    linhas = (len(qs) + colunas - 1) // colunas
    f = Image.new("RGBA", (colunas * LADO, linhas * LADO), (0, 0, 0, 0))
    frames = []
    for i, im in enumerate(qs):
        x, y = (i % colunas) * LADO, (i // colunas) * LADO
        f.alpha_composite(im, (x, y))
        frames.append({"filename": f"{nome} {i}.png", "frame": {"x": x, "y": y, "w": LADO, "h": LADO},
                       "rotated": False, "trimmed": False,
                       "spriteSourceSize": {"x": 0, "y": 0, "w": LADO, "h": LADO},
                       "sourceSize": {"w": LADO, "h": LADO}, "duration": 150})
    tags, i = [], 0
    for anim, n in ANIMACOES:
        tags.append({"name": anim, "from": i, "to": i + n - 1, "direction": "forward"})
        i += n
    js = {"frames": frames, "meta": {"app": app, "version": "1.0", "image": f"{nome}.png", "format": "RGBA8888",
                                     "size": {"w": f.width, "h": f.height}, "scale": "1", "frameTags": tags}}
    return f, js, qs


def grava(professor):
    base = Image.open(os.path.join(PASTA, f"DPIBH{professor}.png"))
    nome = f"DPIBH{professor}Animado"
    f, js, _ = folha(base, nome, rabo=RABOS.get(professor, ()))
    f.save(os.path.join(PASTA, nome + ".png"))
    with open(os.path.join(PASTA, nome + ".json"), "w", encoding="utf-8") as arq:
        json.dump(js, arq, indent=1)
    print(f"  Assets/Teachers/{nome}.png  {f.width}x{f.height}  ({len(js['frames'])} quadros)")


if __name__ == "__main__":
    for professor in sys.argv[1:] or PROFESSORES:
        grava(professor)
