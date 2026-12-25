#!/usr/bin/env python3
"""As animacoes dos professores de arte final, a partir do desenho parado.

Os professores de arte final (128x128, desenhados em pixels de 2x2) seguem o
mesmo molde de corpo: a cabeca, o tronco com a gola, os dois bracos abertos
para baixo e as duas pernas, separadas por um vao no meio. Este script acha
essas partes no desenho e as move, sem desenhar nada novo:

    Idle        0-23   a respiracao, com a cabeca um pouco atrasada; pisca, olha
                       para os lados e, quem usa oculos, brilha a lente (3 s)
    Andando     24-31  o passo: uma perna sobe e avanca, o corpo balanca, os bracos
                       vao ao contrario
    Atacando    32-41  prepara, ergue o objeto da materia (objetos_das_materias.py),
                       segura e arremessa
    Perguntado  42-49  recebendo as perguntas: acena com a mao levantada, de quem pede
                       a vez, e responde - sem tremer nem mudar de cor, para nao
                       parecer que doeu

Quem usa rabo de cavalo (RABOS: o Hugo) tem o rabo numa camada a parte, achada
pelas cores so dele: ela vai por tras do corpo, anda com a cabeca e balanca no
passo, no ataque e no aceno.

O quadro 0 e o desenho de sempre. Todo deslocamento e de 2 px: a grade do
desenho nao quebra. O rosto se mexe no proprio desenho: os olhos sao achados pelo
branco deles, e a boca, pela cor. A folha (8 quadros de 128 por linha) vai para
Assets/Teachers/DPIBH<Nome>Animado.png e .json; o retrato parado continua sendo
o DPIBH<Nome>.png, que e o que os menus e o Hugo mostram. O jogo le quantos
quadros cada animacao tem nas frameTags do .json (PosesDaFolha.h).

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
from objetos_das_materias import objeto  # noqa: E402

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PASTA = os.path.join(RAIZ, "Assets", "Teachers")
# Os de arte final, no molde de corpo inteiro.
# Quem tem rabo de cavalo, e as cores dele (as mesmas do desenho, que so o rabo usa).
RABOS = {"Hugo": RABO_DO_HUGO}
PROFESSORES = ["Andre", "Arroyo", "Goulart", "Hugo", "Julio", "Lucas", "Luizinho", "MariaLucia", "Michel", "Ricardo",
               "Sabrina", "Salles", "Thiago", "Vitor", "Vladimir", "Daniel", "Mauro"]

LADO = 128
COLUNAS = 8
ANIMACOES = [("Idle", 24), ("Andando", 8), ("Atacando", 10), ("Perguntado", 8)]
# Quem usa oculos: a lente brilha uma vez por respiracao.
OCULOS = {"Daniel", "Goulart", "Lucas", "Luizinho", "MariaLucia", "Mauro", "Sabrina", "Salles"}
# Quem tem barba no queixo: ela desce quando a boca abre.
BARBAS = {"Daniel", "Hugo", "Julio", "Michel", "Vitor", "Vladimir"}
# O gorro de Natal acha a cabeca nas primeiras linhas opacas do quadro (Natal::NaCabeca): nada do que o
# professor ergue chega a menos disto do alto da cabeca.
FOLGA_DO_GORRO = 14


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


def achar_olhos(im):
    """Os dois olhos, como caixas (x0, y0, x1, y1), pelo branco deles e a pupila encostada. Vazio em
    quem esta de oculos escuros."""
    px = im.load()

    def branco(x, y):
        return px[x, y][3] > 0 and min(px[x, y][:3]) >= 248

    def escuro(x, y):
        return px[x, y][3] > 0 and max(px[x, y][:3]) < 70

    pontos = [(x, y) for y in range(24, 42) for x in range(40, 92) if branco(x, y)]
    olhos = []
    for direito in (False, True):
        g = [p for p in pontos if (p[0] >= 64) == direito]
        if not g:
            return []
        x0, x1 = min(x for x, _ in g), max(x for x, _ in g)
        y0, y1 = min(y for _, y in g), max(y for _, y in g)
        # A pupila que passa do branco, para cada lado e para baixo.
        while x1 - x0 < 9 and any(escuro(x1 + 1, y) and (escuro(x1, y) or branco(x1, y)) for y in range(y0, y1 + 1)):
            x1 += 1
        while y1 - y0 < 7 and any(escuro(x, y1 + 1) and escuro(x, y1) for x in range(x0, x1 + 1)):
            y1 += 1
        while x1 - x0 < 9 and any(escuro(x0 - 1, y) and (escuro(x0, y) or branco(x0, y)) for y in range(y0, y1 + 1)):
            x0 -= 1
        olhos.append((x0, y0, x1, y1))
    return olhos


def labio(c):
    return c[3] > 0 and c[0] > 175 and 60 < c[1] < 135 and c[2] < 135 and c[0] - c[1] > 75


def tem_dentes(px, boca):
    x0, y0, x1, y1 = boca
    return any(min(px[x, y][:3]) >= 235 for x in range(x0, x1 + 1) for y in range(y0, y1 + 1))


def descer_queixo(px, y1, quanto):
    """A barba embaixo da boca (que acaba na linha y1) desce com o queixo, por cima do pescoco: sem
    isso a boca aberta come a barba. Abaixo dos ombros ela fica na largura do tronco, para Partes nao
    a tomar por braco."""
    def pele(c):
        return c[0] > 170 and c[0] - c[2] >= 66

    barba = {(x, y): px[x, y] for y in range(y1 + 1, 64) for x in range(42, 84)
             if px[x, y][3] and not pele(px[x, y])}
    for (x, y), c in barba.items():
        if y + quanto < 60 or 52 <= x <= 75:
            px[x, y + quanto] = c


def achar_boca(im):
    """A caixa (x0, y0, x1, y1) dos labios, pela cor, ou None."""
    px = im.load()
    g = [(x, y) for y in range(44, 56) for x in range(44, 84) if labio(px[x, y])]
    if not g:
        return None
    return min(x for x, _ in g), min(y for _, y in g), max(x for x, _ in g), max(y for _, y in g)


def expressao(im, olhos, boca, palpebra=0, olhar=0, fala=0, brilho=None, barba=False):
    """O retrato com o rosto mexido. 'palpebra': 0 aberta, 1 no meio, 2 fechada. 'olhar': -1 esquerda,
    1 direita. 'fala': quanto a boca abre, de 0 a 2, e
    com 'barba' o queixo desce junto. 'brilho': o quadro (0 a 2) do brilho da lente."""
    im = im.copy()
    px = im.load()
    for x0, y0, x1, y1 in olhos:
        abaixo = px[(x0 + x1) // 2, y1 + 1]
        pele = abaixo if min(abaixo[:3]) > 90 else px[x0 - 1, y1]
        if olhar:
            pupila = [(x, y) for x in range(x0, x1 + 1) for y in range(y0, y1 + 1) if max(px[x, y][:3]) < 70]
            if pupila:
                cor = px[pupila[0]]
                dx = x0 - min(x for x, _ in pupila) if olhar < 0 else x1 - max(x for x, _ in pupila)
                for p in pupila:
                    px[p] = BRANCO
                for x, y in pupila:
                    px[x + dx, y] = cor
        altura = y1 - y0 + 1
        fecha = (0, altura // 4 * 2, altura)[palpebra]
        cilio = tuple(c // 2 for c in pele[:3]) + (255,)
        for y in range(y0, y0 + fecha):
            for x in range(x0, x1 + 1):
                px[x, y] = cilio if palpebra == 2 and y > y1 - 2 else pele
    if fala and boca and barba:
        descer_queixo(px, boca[3], 2 * (fala - 1))
    if fala and boca and tem_dentes(px, boca):
        # O sorriso aberto: os dentes ficam, e so o labio de baixo desce, em curva. Sem isso a boca que
        # abre vira uma segunda boca, embaixo do sorriso.
        y1 = boca[3]
        baixo = [x for x in range(boca[0], boca[2] + 1) if labio(px[x, y1])]
        e, d = min(baixo), max(baixo)
        meio = (e + d) // 2
        topo = y1 - 1 if labio(px[meio, y1 - 1]) else y1
        for passo in range(fala + 1):
            y = topo + 2 * passo
            # O labio largo fecha aos poucos; o estreito, so no fim, para nao acabar em ponta.
            canto = 2 * passo if d - e >= 18 else 2 * (passo == fala)
            for x in range(e + canto, d - canto + 1):
                px[x, y] = px[x, y + 1] = LABIO if passo == fala else DENTRO_DA_BOCA
    elif fala and boca:
        x0, y0, x1, y1 = boca
        canto = 2 if x1 - x0 > 12 else 0
        for x in range(x0 + canto, x1 - canto + 1):
            for y in range(y1 + 1 - (0 if y1 - y0 > 2 else 1), y1 + 1 + 2 * fala):
                px[x, y] = DENTRO_DA_BOCA
            for y in range(y1 + 1 + 2 * fala, y1 + 3 + 2 * fala):
                px[x, y] = LABIO
    if brilho is not None:
        cx, cy = (olhos[1][2] + 3, olhos[1][1] - 1) if olhos else (77, 32)  # sem olhos, os oculos escuros do Daniel
        raio = (2, 6, 4)[brilho]
        for i in range(-raio, raio + 2):
            for j in (0, 1):
                for x, y in ((cx + i, cy + j), (cx + j, cy + i)):
                    if opaco(px, x, y):
                        px[x, y] = BRANCO
    return im


BRANCO = (255, 255, 255, 255)
DENTRO_DA_BOCA = (110, 30, 42, 255)
LABIO = (224, 125, 98, 255)


class Boneco:
    """O professor pronto para posar: cada pose diz quanto cada parte se desloca (em passos de 2 px)."""

    def __init__(self, base, professor, rabo=()):
        self.base = base.convert("RGBA")
        self.olhos = [] if professor == "Daniel" else achar_olhos(self.base)  # os oculos dele sao escuros
        self.boca = achar_boca(self.base)
        self.barba = professor in BARBAS
        self.objeto = objeto(professor)
        self.rabo = rabo
        self.guardadas = {}
        self.topo = next(y for y in range(LADO) if any(self.base.getpixel((x, y))[3] for x in range(LADO)))

    def partes(self, rosto):
        chave = tuple(sorted(rosto.items()))
        if chave not in self.guardadas:
            self.guardadas[chave] = Partes(expressao(self.base, self.olhos, self.boca, barba=self.barba, **rosto), self.rabo)
        return self.guardadas[chave]

    def pose(self, cabeca=0, tronco=0, pernaE=(0, 0), pernaD=(0, 0), bracoE=0, bracoD=0, ergueE=0, ergueD=0,
             objeto=None, rabo=0, **rosto):
        """'cabeca' e 'tronco' descem; 'braco*' desce o braco inteiro e 'ergue*' o gira (erguer); 'objeto'
        e o deslocamento dele em relacao a mao da direita de quem olha; 'rabo' balanca o rabo de cavalo."""
        p = self.partes(rosto)
        corte = p.ombro - 12
        acima = {k: c for k, c in p.corpo.items() if k[1] < corte}
        abaixo = {k: c for k, c in p.corpo.items() if k[1] >= corte}
        # O pescoco vai por baixo dos dois, para o vao nao abrir quando a cabeca se afasta do tronco.
        pescoco = mover({k: c for k, c in abaixo.items() if k[1] < corte + 4}, 0, min(cabeca, tronco))
        e = mover(erguer(p.bracoE, p.ombro, ergueE), 0, tronco + bracoE)
        d = mover(erguer(p.bracoD, p.ombro, ergueD), 0, tronco + bracoD)
        im = compor(p.barra, mover(p.pernaE, *pernaE), mover(p.pernaD, *pernaD), self.balanco(p, rabo, cabeca),
                    pescoco, mover(abaixo, 0, tronco), mover(acima, 0, cabeca), e, d)
        if objeto is not None and self.objeto is not None:
            alto = ergueD >= 1.5
            mao = min(y for _, y in d) if alto else max(y for _, y in d)
            colunas = [x for x, y in d if abs(y - mao) < 6]
            x = sum(colunas) // len(colunas) - 14 + objeto[0] + (14 if alto else 4)
            y = mao - (24 if alto else 10) + objeto[1]
            limite = LADO - self.objeto.width
            im.alpha_composite(self.objeto, (min(limite, max(0, x)), min(limite, max(self.topo + FOLGA_DO_GORRO, y))))
        return im

    @staticmethod
    def balanco(p, lado, dy):
        """O rabo de cavalo anda com a cabeca e, da altura do elastico para baixo, balanca 'lado' pixels
        (positivo = para fora do corpo). Ele fica atras da cabeca, e o rabo parado vai por baixo do que
        balancou, para nao abrir buraco entre ele e a cabeca. Sem rabo, a camada e vazia."""
        preso = min((y for (_, y) in p.rabo), default=0) + 8
        fora = 1 if sum(x for (x, _) in p.rabo) >= 64 * len(p.rabo) else -1
        rabo = mover(p.rabo, 0, dy)
        rabo.update({(x + (fora * lado if y >= preso else 0), y + dy): c for (x, y), c in p.rabo.items()})
        return rabo


def quadros(base, professor, rabo=()):
    b = Boneco(base, professor, rabo)
    q = []
    # Idle: duas respiracoes de 12 quadros. O tronco desce primeiro, e a cabeca, dois quadros depois.
    for i in range(24):
        rosto = {}
        if i in (8, 9, 10):
            rosto["palpebra"] = 2 if i == 9 else 1
        if 13 <= i <= 17:
            rosto["olhar"] = -1 if i <= 15 else 1
        if professor in OCULOS and 19 <= i <= 21:
            rosto["brilho"] = i - 19
        q.append(b.pose(cabeca=2 if i % 12 >= 7 else 0, tronco=2 if i % 12 >= 5 else 0,
                        rabo=2 if i // 3 % 4 == 3 else 0, **rosto))
    # Andando: a perna sobe e avanca, o corpo sobe no meio do passo, e a cabeca chega um quadro depois.
    pernas = [((0, -2), (0, 0)), ((2, -6), (-2, 0)), ((2, -2), (-2, 0)), ((0, 0), (0, 0)),
              ((0, 0), (0, -2)), ((2, 0), (-2, -6)), ((2, 0), (-2, -2)), ((0, 0), (0, 0))]
    for i, (e, d) in enumerate(pernas):
        braco = (2, 4, 2, 0, -2, -4, -2, 0)[i]
        q.append(b.pose(cabeca=(0, 0, -2, -2)[i % 4], tronco=(0, -2, -2, 0)[i % 4], pernaE=e, pernaD=d,
                        bracoE=-braco, bracoD=braco, rabo=(2, 2, 0, 0, -2, -2, 0, 0)[i]))
    # Atacando: abaixa, ergue o objeto, segura no alto, arremessa e volta.
    q += [b.pose(cabeca=2, tronco=2, ergueE=0.5, ergueD=0.5),
          b.pose(cabeca=2, ergueE=0.5, ergueD=1, objeto=(0, 0), fala=1),
          b.pose(tronco=-2, ergueE=1, ergueD=2, objeto=(0, 0), fala=1),
          b.pose(cabeca=-2, tronco=-2, ergueE=2, ergueD=2, objeto=(0, -2), fala=2, rabo=2),
          b.pose(cabeca=-2, tronco=-2, ergueE=2, ergueD=2, objeto=(0, -4), fala=2, rabo=2),
          b.pose(cabeca=-2, tronco=-2, ergueE=2, ergueD=2, objeto=(0, -2), fala=2),
          b.pose(tronco=2, ergueE=1, ergueD=1, objeto=(4, 6), fala=2),
          b.pose(cabeca=2, tronco=2, ergueE=0.5, fala=1),
          b.pose(cabeca=2),
          b.pose()]
    # Perguntado: o aceno com a mao da direita de quem olha, e a resposta.
    for i in range(8):
        q.append(b.pose(cabeca=(0, 2, 2, 0)[i % 4], ergueD=(1, 1.5, 2, 1.5, 2, 1.5, 2, 1)[i],
                        fala=(0, 1, 2, 1, 0, 2, 1, 0)[i], olhar=1 if i in (3, 4, 5) else 0))
    return q


def folha(base, professor, nome, app="animar_professores.py", rabo=()):
    qs = quadros(base, professor, rabo)
    colunas = COLUNAS
    linhas = (len(qs) + colunas - 1) // colunas
    f = Image.new("RGBA", (colunas * LADO, linhas * LADO), (0, 0, 0, 0))
    frames = []
    for i, im in enumerate(qs):
        x, y = (i % colunas) * LADO, (i // colunas) * LADO
        f.alpha_composite(im, (x, y))
        frames.append({"filename": f"{nome} {i}.png", "frame": {"x": x, "y": y, "w": LADO, "h": LADO},
                       "rotated": False, "trimmed": False,
                       "spriteSourceSize": {"x": 0, "y": 0, "w": LADO, "h": LADO},
                       "sourceSize": {"w": LADO, "h": LADO}, "duration": 100})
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
    f, js, _ = folha(base, professor, nome, rabo=RABOS.get(professor, ()))
    f.save(os.path.join(PASTA, nome + ".png"))
    with open(os.path.join(PASTA, nome + ".json"), "w", encoding="utf-8") as arq:
        json.dump(js, arq, indent=1)
    print(f"  Assets/Teachers/{nome}.png  {f.width}x{f.height}  ({len(js['frames'])} quadros)")


if __name__ == "__main__":
    for professor in sys.argv[1:] or PROFESSORES:
        grava(professor)
