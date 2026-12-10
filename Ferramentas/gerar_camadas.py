#!/usr/bin/env python3
"""
Gera a arte de placeholder em CAMADAS para a criacao de personagem.

Cada peca sai como um atlas de 128x128 com quatro quadros de 64x64, na mesma
disposicao do DPIBHPlayer.png que o jogo ja le:

    quadro 0 = (0,0)    quadro 1 = (64,0)
    quadro 2 = (0,64)   quadro 3 = (64,64)

Tudo sai em LUMINANCIA (cinza + alfa), porque a cor e escolhida pelo aluno e
aplicada por multiplicacao na hora de compor: cinza 255 devolve a cor escolhida
tal e qual, e os tons mais escuros viram a sombra dela. Vale para o cabelo, para
a roupa, para o sapato, para a mochila e TAMBEM para o corpo, cujo tom de pele e
uma escolha como as outras.

O sapato ja saiu em cor final, numa camada fixa, para nao clarear junto com a
pele. Virou categoria, numa peca propria - o que tambem o separa da pele -, e o
tenis grafite padrao e o sapato de antes.

A ordem de composicao e: corpo, sapato, calca, camisa, mochila, cabelo. A mochila
vai entre a camisa e o cabelo: o cabelo comprido cai por cima dela.

Uma peca so sai em cor final: o CAPELO de quem passou no TCC (a "formatura" do
personagens.json). Ele nao e escolhido nem tingido - e preto, com a borla
dourada, para todo mundo - e vai por cima de tudo.

O PERSONAGEM E VISTO DE COSTAS. Ele olha para cima, para o professor, que fica
no topo da tela - e por isso o sprite original do jogo nao tem rosto: o que
aparece e a nuca. Nao ha olho nem boca para desenhar, e o cabelo cobre a cabeca
inteira em vez de parar numa franja. Isso APAGOU uma camada: a peca "rosto",
que so existia para os olhos nao serem tingidos junto com a pele.

A animacao segue a do sprite original: quadros 1 e 3 sao a pose neutra, 0 e 2
sao os passos, e a CABECA NAO SE MEXE em nenhum deles - por isso o cabelo e uma
imagem so, repetida nos quatro quadros.
"""

from PIL import Image
import os

L = 64  # lado do quadro

# ---------------------------------------------------------------- cores fixas
CONTORNO   = ( 38,  30,  30, 255)

# tons de luminancia das pecas tingiveis
BASE   = (255, 255, 255, 255)
SOMBRA = (185, 185, 185, 255)
BORDA  = (105, 105, 105, 255)


class ForaDoQuadro(Exception):
    pass


def ret(d, x0, y0, x1, y1, cor):
    """Retangulo cheio, inclusivo nas duas pontas.

    RECLAMA quando o desenho sai do quadro, em vez de cortar calado. Cortando,
    desenhei espetos de nove pixels acima de uma cabeca que so tinha cinco de
    folga e o cabelo saiu reto - e a imagem nao dizia que faltava nada.
    """
    if x0 < 0 or y0 < 0 or x1 >= L or y1 >= L:
        raise ForaDoQuadro('retangulo (%d,%d)-(%d,%d) sai do quadro de %d'
                           % (x0, y0, x1, y1, L))
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            d[(x, y)] = cor


def contornar(d, cor=CONTORNO):
    """Poe contorno em volta do que ja foi desenhado.

    Um pixel vazio que encosta (em cruz) num pixel cheio vira contorno. E o que
    da a leitura de pixel art: sem isso as pecas se misturam uma na outra quando
    sao da mesma cor.
    """
    novo = {}
    for (x, y) in d:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            p = (x + dx, y + dy)
            if p not in d and 0 <= p[0] < L and 0 <= p[1] < L:
                novo[p] = cor
    d.update(novo)
    return d


# ------------------------------------------------------------------ geometria
#
# O orcamento vertical do personagem, em pixels do quadro. Veio das proporcoes
# do DPIBHPlayer.png original: cabeca enorme, corpo curto.
CABECA_Y0, CABECA_Y1 = 5, 32
TORSO_Y0,  TORSO_Y1  = 36, 48
PERNA_Y0,  PERNA_Y1  = 49, 57
PE_Y0,     PE_Y1     = 58, 60

CX = 32                      # centro do personagem
CABECA_X0, CABECA_X1 = 20, 43
TORSO_X0,  TORSO_X1  = 24, 39

# O vao entre as pernas e de quatro pixels, e nao de dois: com dois, o contorno
# de uma perna encostava no da outra e o corpo inteiro lia como um bloco so -
# ficava impossivel ver onde a camisa acabava e a calca comecava.
PERNA_E = (25, 29)           # perna esquerda, em x
PERNA_D = (34, 38)
BRACO_E = (20, 23)
BRACO_D = (40, 43)


def passo(quadro):
    """Quanto cada perna sobe neste quadro, e quanto cada braco desce.

    Quadros 1 e 3 sao a pose parada. Com nove pixels de perna nao cabe passada
    de verdade: levantar um pe dois pixels e o que le como andar neste tamanho.
    """
    if quadro == 0:
        return {'pe_e': -2, 'pe_d': 0, 'braco_e': 1, 'braco_d': -1}
    if quadro == 2:
        return {'pe_e': 0, 'pe_d': -2, 'braco_e': -1, 'braco_d': 1}
    return {'pe_e': 0, 'pe_d': 0, 'braco_e': 0, 'braco_d': 0}


# ---------------------------------------------------------------------- corpo
#
# O CORPO TAMBEM SAI EM LUMINANCIA, porque o tom de pele e escolhido como
# qualquer outra cor. Por isso os olhos saem numa peca separada: tingidos junto
# com a pele, eles clareariam ou escureceriam com ela e deixariam de ser olhos.
# Os sapatos saem separados pelo mesmo motivo.
def _cabeca():
    """Os pixels da cabeca do corpo: um bloco com os cantos comidos, para arredondar. Sem o contorno,
    que o contornar() do corpo poe em volta."""
    d = {}
    ret(d, CABECA_X0, CABECA_Y0, CABECA_X1, CABECA_Y1, BASE)
    for canto_x, canto_y in ((CABECA_X0, CABECA_Y0), (CABECA_X1, CABECA_Y0),
                             (CABECA_X0, CABECA_Y1), (CABECA_X1, CABECA_Y1)):
        sx = 1 if canto_x == CABECA_X0 else -1
        sy = 1 if canto_y == CABECA_Y0 else -1
        for i in range(3):
            for j in range(3 - i):
                d.pop((canto_x + sx * i, canto_y + sy * j), None)
    return set(d)


def corpo(quadro):
    d = {}
    p = passo(quadro)

    # cabeca
    for pixel in _cabeca():
        d[pixel] = BASE

    # orelhas
    ret(d, CABECA_X0 - 2, 17, CABECA_X0 - 1, 21, BASE)
    ret(d, CABECA_X1 + 1, 17, CABECA_X1 + 2, 21, BASE)

    # A NUCA, e nao um rosto: visto de costas, o que aparece abaixo do cabelo e
    # a sombra da base da cabeca. E a PROPRIA pele mais escura, entao acompanha
    # o tom escolhido em vez de ser uma cor fixa por cima dele.
    ret(d, CABECA_X0 + 2, CABECA_Y1 - 3, CABECA_X1 - 2, CABECA_Y1, SOMBRA)

    # pescoco e torso
    ret(d, 28, 33, 35, 35, SOMBRA)
    ret(d, TORSO_X0, TORSO_Y0, TORSO_X1, TORSO_Y1, BASE)

    # bracos, cada um com o seu deslocamento
    for (x0, x1), dy in ((BRACO_E, p['braco_e']), (BRACO_D, p['braco_d'])):
        ret(d, x0, TORSO_Y0 + 1 + dy, x1, TORSO_Y1 + dy, BASE)

    # pernas e pes descalcos: o sapato e uma camada por cima, para que um dia
    # "descalco" seja uma opcao sem redesenhar o corpo.
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0, PERNA_Y0, x1, PE_Y1 + dy, BASE)

    return contornar(d, BORDA)


# --------------------------------------------------------------------- cabelo
#
# DE COSTAS o cabelo cobre a cabeca INTEIRA, parando um pouco acima da nuca -
# nao ha franja, porque franja e coisa de quem esta de frente.
#
# A cabeca nao se mexe, entao o cabelo e o MESMO nos quatro quadros.

# Ate onde o cabelo desce. Abaixo disto aparece a nuca.
CABELO_Y1 = CABECA_Y1 - 4


def _calota(d, y0=CABECA_Y0 - 2, y1=CABELO_Y1):
    """A massa de cabelo que cobre o cranio, com os cantos de cima comidos."""
    ret(d, CABECA_X0 - 1, y0, CABECA_X1 + 1, y1, BASE)
    # a parte de baixo mais escura, para a cabeca nao sair chapada
    ret(d, CABECA_X0 - 1, y1 - 4, CABECA_X1 + 1, y1, SOMBRA)
    for canto in (CABECA_X0 - 1, CABECA_X1 + 1):
        s = 1 if canto == CABECA_X0 - 1 else -1
        for i in range(3):
            for j in range(3 - i):
                d.pop((canto + s * i, y0 + j), None)
    return d


def _cobrir_cabeca(d, cor, ate=CABELO_Y1):
    """Poe cabelo, na cor dada, em todo pixel da cabeca ate a linha `ate` que o corte deixou de fora.

    O cabelo que cobre a cabeca inteira esconde tambem o contorno dela: o contornar() do cabelo,
    um pixel para fora, cai em cima do contorno do corpo. Um corte que deixa um pixel da cabeca de
    fora - uma onda que desce, uma carreira de tranca que nao chega a borda - deixa aparecer ali o
    contorno do cranio, por cima do cabelo."""
    for pixel in _cabeca():
        if pixel[1] <= ate and pixel not in d:
            d[pixel] = cor
    return d


def cabelo_curto():
    d = _calota({})
    # barra irregular embaixo, para o corte nao sair reto como um capacete
    for x in range(CABECA_X0 - 1, CABECA_X1 + 2):
        if (x // 3) % 2 == 0:
            ret(d, x, CABELO_Y1 + 1, x, CABELO_Y1 + 1, SOMBRA)
    return contornar(d, BORDA)


def cabelo_longo():
    # De costas, cabelo comprido e uma massa SO: ele desce pelas costas em vez
    # de emoldurar um rosto que nao esta a vista.
    d = _calota({})

    # DESCE ATE O OMBRO, E NAO ALEM, e mais estreito que o torso. Na primeira
    # versao ele ia ate a cintura e era mais largo que o corpo: cobria a camisa
    # inteira, e escolher roupa deixava de ter efeito visivel.
    ret(d, CABECA_X0 + 2, 14, CABECA_X1 - 2, TORSO_Y0 + 3, BASE)
    ret(d, CABECA_X0 + 2, TORSO_Y0, CABECA_X1 - 2, TORSO_Y0 + 3, SOMBRA)
    # ponta levemente afinada, para nao terminar num corte reto
    for x in (CABECA_X0 + 2, CABECA_X1 - 2):
        d.pop((x, TORSO_Y0 + 3), None)
    return contornar(d, BORDA)


def cabelo_coque():
    d = _calota({})
    # O coque ocupa toda a folga que existe acima da cabeca - cinco pixels - e
    # nem um a mais. Ver ForaDoQuadro.
    ret(d, CX - 5, 0, CX + 4, CABECA_Y0 - 1, BASE)
    ret(d, CX - 5, CABECA_Y0 - 2, CX + 4, CABECA_Y0 - 1, SOMBRA)
    for canto_x, s in ((CX - 5, 1), (CX + 4, -1)):
        d.pop((canto_x, 0), None)
        d.pop((canto_x + s, 0), None)
        d.pop((canto_x, 1), None)
    return contornar(d, BORDA)


def cabelo_espetado():
    d = _calota({}, y0=CABECA_Y0)

    # Espetos de tres pixels de largura com dois de folga entre eles: colados,
    # os contornos de dois espetos vizinhos preenchiam o vao e o cabelo virava
    # uma coroa serrilhada. A altura cabe nos quatro pixels que sobram.
    alturas = [2, 4, 3, 4, 2, 3, 4, 2]
    x = CABECA_X0 - 1
    for h in alturas:
        if x + 2 > CABECA_X1 + 1:
            break
        ret(d, x, CABECA_Y0 - h, x + 2, CABECA_Y0, BASE)
        d.pop((x, CABECA_Y0 - h), None)          # ponta afinada
        d.pop((x + 2, CABECA_Y0 - h), None)
        x += 5
    return contornar(d, BORDA)


def cabelo_raspado():
    """Cabelo bem curto, colado no cranio. De costas e so uma sombra na cabeca."""
    d = {}
    ret(d, CABECA_X0, CABECA_Y0 - 1, CABECA_X1, CABELO_Y1 - 2, BASE)
    ret(d, CABECA_X0, CABELO_Y1 - 5, CABECA_X1, CABELO_Y1 - 2, SOMBRA)
    for canto in (CABECA_X0, CABECA_X1):
        s = 1 if canto == CABECA_X0 else -1
        for i in range(3):
            for j in range(3 - i):
                d.pop((canto + s * i, CABECA_Y0 - 1 + j), None)
    return contornar(d, BORDA)


def cabelo_careca():
    """Sem cabelo: a cabeca do corpo, na cor da pele, aparece inteira."""
    return {}


def cabelo_medio():
    """Na altura do pescoco, reto embaixo: cobre a nuca, mas nao chega ao ombro."""
    d = _calota({}, y1=CABECA_Y1 + 1)
    ret(d, CABECA_X0 - 1, CABECA_Y1 - 3, CABECA_X1 + 1, CABECA_Y1 + 1, SOMBRA)
    # as pontas, um pouco desfiadas
    for x in range(CABECA_X0 - 1, CABECA_X1 + 2, 4):
        d.pop((x, CABECA_Y1 + 1), None)
    return contornar(d, BORDA)


def cabelo_chanel():
    """O chanel: mais cheio embaixo, cortado reto na altura do queixo."""
    d = _calota({}, y1=CABECA_Y1)
    ret(d, CABECA_X0 - 2, 14, CABECA_X0 - 1, CABECA_Y1, BASE)
    ret(d, CABECA_X1 + 1, 14, CABECA_X1 + 2, CABECA_Y1, BASE)
    ret(d, CABECA_X0 - 2, CABECA_Y1 - 2, CABECA_X1 + 2, CABECA_Y1, SOMBRA)
    return contornar(d, BORDA)


def cabelo_rabo():
    """Rabo de cavalo: preso embaixo da cabeca, descendo grosso pelo meio das costas."""
    d = _calota({})
    # o elastico, na base do cabelo, e o rabo que sai dele e afina ate o meio das costas
    ret(d, CX - 3, CABELO_Y1 - 2, CX + 2, CABELO_Y1 - 1, BORDA)
    for y in range(CABELO_Y1, TORSO_Y0 + 9):
        meia = 4 if y < CABELO_Y1 + 6 else (3 if y < CABELO_Y1 + 12 else 2)
        if y >= TORSO_Y0 + 7:
            meia = 1
        ret(d, CX - meia, y, CX + meia - 1, y, BASE)
        # a mecha do meio, mais escura, para o rabo ter volume
        d[(CX - 1, y)] = SOMBRA
    return contornar(d, BORDA)


def cabelo_marias():
    """Maria-chiquinha: dois tufos presos atras das orelhas, caindo ate o ombro."""
    d = _calota({})
    for lado in (-1, 1):
        borda = CABECA_X0 - 1 if lado < 0 else CABECA_X1 + 1
        # o elastico, colado na cabeca
        ret(d, min(borda, borda + 2 * lado), 19, max(borda, borda + 2 * lado), 20, BORDA)
        # o tufo: tres de largura, descendo e abrindo um pixel
        for y in range(21, TORSO_Y0 + 4):
            abre = 1 if y > 28 else 0
            x0 = borda + (1 + abre) * lado
            ret(d, min(x0, x0 + 2 * lado), y, max(x0, x0 + 2 * lado), y, BASE if y < TORSO_Y0 + 1 else SOMBRA)
    return contornar(d, BORDA)


def cabelo_black():
    """Black power: o volume redondo passa da cabeca para todos os lados."""
    d = {}
    cx, cy, rx, ry = 31.5, 15.5, 16.0, 15.5
    for y in range(0, CABELO_Y1 + 2):
        for x in range(14, 50):
            dx, dy = (x - cx) / rx, (y - cy) / ry
            # a borda ondulada: o raio muda com o angulo
            if dx * dx + dy * dy <= 1.0 - 0.06 * ((x * 7 + y * 3) % 3):
                d[(x, y)] = BASE
    # a parte de baixo, sobre a nuca, mais escura
    for (x, y) in list(d):
        if y >= CABELO_Y1 - 3:
            d[(x, y)] = SOMBRA
    # a textura dos cachos: pequenos arcos de sombra, sem formar grade
    for (x, y) in list(d):
        if (x * 7 + y * 13 + (x * y) % 5) % 17 == 0 and (x + 1, y + 1) in d:
            d[(x, y)] = SOMBRA
            d[(x + 1, y + 1)] = SOMBRA
    return contornar(d, BORDA)


def cabelo_cacheado():
    """Cacheado, na altura do ombro: mais cheio embaixo, com a borda em cachos e as voltas marcadas."""
    d = _calota({}, y1=CABECA_Y1)
    # o volume abre para os lados conforme desce
    for y in range(12, CABECA_Y1 + 3):
        abre = 1 + (y - 12) // 6
        ret(d, CABECA_X0 - 1 - abre, y, CABECA_X1 + 1 + abre, y, BASE)
    # a borda de baixo em cachos: meias-luas de tres pixels
    for x in range(CABECA_X0 - 4, CABECA_X1 + 5, 3):
        ret(d, x, CABECA_Y1 + 3, x + 1, CABECA_Y1 + 3, BASE)
    # as voltas dos cachos: pequenos arcos de sombra, espalhados sem grade
    voltas = [(23, 10), (29, 8), (36, 11), (41, 9), (21, 16), (27, 15), (33, 17), (39, 15),
              (24, 21), (30, 22), (36, 21), (42, 22), (19, 27), (26, 28), (32, 27), (38, 28), (44, 27)]
    for x, y in voltas:
        for px, py in ((x, y), (x + 1, y + 1), (x - 1, y + 1)):
            if (px, py) in d:
                d[(px, py)] = SOMBRA
    return contornar(d, BORDA)


def cabelo_tranca():
    """Uma tranca so, do alto da nuca ate o meio das costas, em gomos."""
    d = _calota({})
    y = 22
    while y < TORSO_Y1 - 1:
        lado = ((y - 22) // 3) % 2
        ret(d, CX - 3 + lado, y, CX + 1 + lado, y + 2, BASE)
        ret(d, CX - 3 + lado, y + 2, CX + 1 + lado, y + 2, SOMBRA)
        y += 3
    ret(d, CX - 2, y, CX + 1, y + 1, SOMBRA)                # o elastico na ponta
    ret(d, CX - 1, y + 2, CX, y + 3, BASE)                  # o pincel
    return contornar(d, BORDA)


def cabelo_dreads():
    """Dreads: mechas grossas e separadas, caindo da nuca ate o ombro."""
    d = _calota({})
    for i, x in enumerate(range(CABECA_X0 - 1, CABECA_X1 + 1, 3)):
        fim = TORSO_Y0 + 1 + (i * 5) % 4
        ret(d, x, CABELO_Y1 - 2, x + 1, fim, BASE)
        ret(d, x, fim - 1, x + 1, fim, SOMBRA)
    return contornar(d, BORDA)


def cabelo_moicano():
    """Moicano: as laterais raspadas, e a crista no meio, espetada para cima."""
    # o raspado dos lados, bem escuro: so a sombra do cabelo, cobrindo a cabeca ate o alto - comecando
    # uma linha abaixo, o contorno do cranio aparecia por cima dele
    d = _cobrir_cabeca({}, BORDA, ate=CABELO_Y1 - 2)
    # a crista: do alto da cabeca ate a nuca, com as pontas acima
    ret(d, CX - 3, CABECA_Y0 - 1, CX + 2, CABELO_Y1, BASE)
    for x, h in ((CX - 3, 3), (CX - 1, 5), (CX + 1, 4)):
        ret(d, x, CABECA_Y0 - h, x + 1, CABECA_Y0 - 1, BASE)
    ret(d, CX - 3, CABELO_Y1 - 3, CX + 2, CABELO_Y1, SOMBRA)
    return contornar(d, BORDA)


def cabelo_cacheado_curto():
    """Cacheado curto: um volume redondo e baixo, pouco maior que a cabeca, com a borda em ondas."""
    import math
    d = {}
    # embaixo, o cabelo cobre a cabeca de lado a lado, como os outros cortes: sem isto a pele
    # aparecia nos cantos, onde o circulo ja fecha
    ret(d, CABECA_X0 - 1, 16, CABECA_X1 + 1, CABELO_Y1, BASE)
    cx, cy, r = 31.5, 15.0, 13.6
    for y in range(CABECA_Y0 - 4, CABELO_Y1 + 2):
        for x in range(CABECA_X0 - 4, CABECA_X1 + 5):
            dx, dy = x - cx, (y - cy) * 1.08
            # a borda em ondas: o raio sobe e desce a cada cacho, uns oito na volta inteira
            ang = math.atan2(dy, dx)
            if math.hypot(dx, dy) <= r + 1.1 * math.cos(ang * 9.0):
                d[(x, y)] = BASE
    # onde a onda desce, nos cantos de cima, a cabeca ficava de fora
    _cobrir_cabeca(d, BASE)
    # as ondas deixam um pixel solto aqui e ali, fora da massa: sai quem tem menos de dois vizinhos
    for p in [p for p in d if sum((p[0] + ax, p[1] + ay) in d for ax, ay in ((1, 0), (-1, 0), (0, 1), (0, -1))) < 2]:
        d.pop(p)
    # a parte de baixo, sobre a nuca, mais escura
    for (x, y) in list(d):
        if y >= CABELO_Y1 - 2:
            d[(x, y)] = SOMBRA
    # os cachos: pequenos "c" de sombra numa grade desencontrada
    for y in range(CABECA_Y0 - 1, CABELO_Y1 - 3, 4):
        for x in range(CABECA_X0 - 1 + (y // 4) % 2 * 2, CABECA_X1 + 1, 4):
            for px, py in ((x, y), (x + 1, y - 1), (x + 1, y + 1)):
                if d.get((px, py)) == BASE:
                    d[(px, py)] = SOMBRA
    return contornar(d, BORDA)


def cabelo_calvo():
    """Calvo: o alto da cabeca sem cabelo, e a coroa que sobra em volta, da altura da orelha a nuca."""
    d = {}
    topo = 17
    ret(d, CABECA_X0 - 1, topo, CABECA_X1 + 1, CABELO_Y1, BASE)
    ret(d, CABECA_X0 - 1, CABELO_Y1 - 3, CABECA_X1 + 1, CABELO_Y1, SOMBRA)
    # nos lados a coroa sobe um pouco: e onde a calvicie comeca por ultimo
    ret(d, CABECA_X0 - 1, topo - 4, CABECA_X0 + 1, topo - 1, BASE)
    ret(d, CABECA_X1 - 1, topo - 4, CABECA_X1 + 1, topo - 1, BASE)
    # a borda de cima rala e irregular: o cabelo nao acaba numa linha reta
    for x in range(CABECA_X0 + 2, CABECA_X1 - 1):
        if (x * 5) % 7 < 3:
            d.pop((x, topo), None)
    return contornar(d, BORDA)


def cabelo_coques():
    """Dois coques, um de cada lado do alto da cabeca: duas bolas com contorno proprio."""
    # a calota comeca mais baixo que a dos outros cortes: os coques ficam POR CIMA da cabeca, e nao
    # afundados nela (afundados, liam como orelhas de gato)
    d = _calota({}, y0=CABECA_Y0 + 1)
    # ...mas cobre a cabeca inteira: entre os dois coques, o alto dela aparecia
    _cobrir_cabeca(d, BASE)
    for cx in (CABECA_X0 + 4, CABECA_X1 - 4):
        cy, r = 4.6, 4.7
        bola = [(x, y) for y in range(0, 10) for x in range(cx - 5, cx + 6)
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r]
        for x, y in bola:
            d[(x, y)] = BASE
        # o contorno da bola por dentro da calota: sem ele, coque e cabeca viram uma massa so
        for x, y in bola:
            if any((x + ax, y + ay) not in bola for ax, ay in ((1, 0), (-1, 0), (0, 1), (0, -1))) and y > 4:
                d[(x, y)] = BORDA
        # a volta do cabelo enrolado, e o elastico na base
        d[(cx - 1, 3)] = SOMBRA
        d[(cx, 4)] = SOMBRA
        d[(cx + 1, 5)] = SOMBRA
    return contornar(d, BORDA)


def cabelo_nago():
    """Trancas nago: as carreiras coladas no couro, do alto da cabeca ate a nuca."""
    d = {}
    for i, x in enumerate(range(CABECA_X0, CABECA_X1, 3)):
        # a carreira acompanha a curva da cabeca: nas pontas ela comeca mais baixo
        dist = min(x - CABECA_X0, CABECA_X1 - 1 - x)
        y0 = CABECA_Y0 - 1 + max(0, 3 - dist)
        # a ultima vai ate a borda da cabeca: as carreiras de dois com vao de um nao fecham os 24
        # pixels dela, e sem isto o lado direito da cabeca aparecia de alto a baixo
        x1 = CABECA_X1 if x + 1 >= CABECA_X1 - 1 else x + 1
        ret(d, x, y0, x1, CABELO_Y1 + 2, BASE)
        # o trancado: um ponto escuro a cada dois, trocando de lado
        for y in range(y0 + i % 2, CABELO_Y1 + 2, 2):
            d[(x + (y // 2) % 2, y)] = SOMBRA
    # o couro entre as carreiras, escuro como as linhas da divisao: com ele, nenhum pixel da cabeca
    # fica de fora
    _cobrir_cabeca(d, BORDA, ate=CABELO_Y1 + 2)
    # o contorno entra no vao de um pixel entre as carreiras: sao as linhas da divisao
    return contornar(d, BORDA)


# --------------------------------------------------------------------- camisa
def _mangas(d, quadro, ate):
    """Mangas sobre os bracos, descendo ate a linha dada."""
    p = passo(quadro)
    for (x0, x1), dy in ((BRACO_E, p['braco_e']), (BRACO_D, p['braco_d'])):
        ret(d, x0 - 1, TORSO_Y0 + dy, x1 + 1, ate + dy, BASE)
        ret(d, x0 - 1, ate - 1 + dy, x1 + 1, ate + dy, SOMBRA)


def camisa_camiseta(quadro):
    d = {}
    ret(d, TORSO_X0 - 1, TORSO_Y0 - 1, TORSO_X1 + 1, TORSO_Y1, BASE)
    ret(d, TORSO_X0 - 1, TORSO_Y1 - 2, TORSO_X1 + 1, TORSO_Y1, SOMBRA)
    _mangas(d, quadro, TORSO_Y0 + 5)
    # gola
    ret(d, CX - 3, TORSO_Y0 - 1, CX + 2, TORSO_Y0, SOMBRA)
    return contornar(d, BORDA)


def camisa_regata(quadro):
    d = {}
    ret(d, TORSO_X0 + 1, TORSO_Y0 - 1, TORSO_X1 - 1, TORSO_Y1, BASE)
    ret(d, TORSO_X0 + 1, TORSO_Y1 - 2, TORSO_X1 - 1, TORSO_Y1, SOMBRA)
    # alcas no lugar das mangas
    ret(d, TORSO_X0 + 1, TORSO_Y0 - 2, TORSO_X0 + 3, TORSO_Y0, BASE)
    ret(d, TORSO_X1 - 3, TORSO_Y0 - 2, TORSO_X1 - 1, TORSO_Y0, BASE)
    return contornar(d, BORDA)


def camisa_moletom(quadro):
    d = {}
    ret(d, TORSO_X0 - 2, TORSO_Y0 - 2, TORSO_X1 + 2, TORSO_Y1 + 1, BASE)
    ret(d, TORSO_X0 - 2, TORSO_Y1 - 2, TORSO_X1 + 2, TORSO_Y1 + 1, SOMBRA)
    _mangas(d, quadro, TORSO_Y1)
    # capuz atras do pescoco
    ret(d, CX - 5, TORSO_Y0 - 3, CX + 4, TORSO_Y0 - 1, SOMBRA)
    # cordao
    ret(d, CX - 2, TORSO_Y0 + 1, CX - 2, TORSO_Y0 + 4, SOMBRA)
    ret(d, CX + 1, TORSO_Y0 + 1, CX + 1, TORSO_Y0 + 4, SOMBRA)
    return contornar(d, BORDA)


def camisa_manga_longa(quadro):
    """Camiseta de manga comprida: as mangas descem ate o punho."""
    d = {}
    ret(d, TORSO_X0 - 1, TORSO_Y0 - 1, TORSO_X1 + 1, TORSO_Y1, BASE)
    ret(d, TORSO_X0 - 1, TORSO_Y1 - 2, TORSO_X1 + 1, TORSO_Y1, SOMBRA)
    _mangas(d, quadro, TORSO_Y1 - 1)
    ret(d, CX - 3, TORSO_Y0 - 1, CX + 2, TORSO_Y0, SOMBRA)
    return contornar(d, BORDA)


def camisa_listrada(quadro):
    """Camiseta listrada: faixas de sombra atravessando as costas."""
    d = camisa_camiseta(quadro)
    for (x, y), cor in list(d.items()):
        if cor == BASE and (y - TORSO_Y0) % 4 == 2:
            d[(x, y)] = SOMBRA
    return d


def camisa_social(quadro):
    """Camisa social: a gola dobrada, a pala nas costas e as mangas compridas."""
    d = {}
    ret(d, TORSO_X0 - 1, TORSO_Y0 - 1, TORSO_X1 + 1, TORSO_Y1 + 1, BASE)
    _mangas(d, quadro, TORSO_Y1 - 1)
    # a pala: a costura que atravessa os ombros
    ret(d, TORSO_X0 - 1, TORSO_Y0 + 2, TORSO_X1 + 1, TORSO_Y0 + 2, SOMBRA)
    # a gola em pe, atras do pescoco
    ret(d, CX - 4, TORSO_Y0 - 3, CX + 3, TORSO_Y0 - 1, BASE)
    ret(d, CX - 4, TORSO_Y0 - 1, CX + 3, TORSO_Y0 - 1, SOMBRA)
    # a prega no meio das costas
    ret(d, CX - 1, TORSO_Y0 + 3, CX, TORSO_Y1, SOMBRA)
    return contornar(d, BORDA)


def camisa_jaqueta(quadro):
    """Jaqueta: mais larga que o corpo, com a gola, a barra e a costura do meio."""
    d = {}
    ret(d, TORSO_X0 - 2, TORSO_Y0 - 2, TORSO_X1 + 2, TORSO_Y1 + 2, BASE)
    _mangas(d, quadro, TORSO_Y1)
    ret(d, CX - 5, TORSO_Y0 - 3, CX + 4, TORSO_Y0 - 1, SOMBRA)     # a gola
    ret(d, TORSO_X0 - 2, TORSO_Y1, TORSO_X1 + 2, TORSO_Y1 + 2, SOMBRA)   # a barra
    ret(d, CX - 1, TORSO_Y0, CX - 1, TORSO_Y1 - 1, SOMBRA)         # a costura
    return contornar(d, BORDA)


# O numero da camisa de time, em pixels: tres de largura, cinco de altura.
_ALGARISMOS = {
    '1': ['.#.', '##.', '.#.', '.#.', '###'],
    '0': ['###', '#.#', '#.#', '#.#', '###'],
}


def camisa_time(quadro):
    """Camisa de time, com o 10 nas costas."""
    d = camisa_camiseta(quadro)
    # a gola em V, e o numero no meio das costas
    x0, y0 = CX - 4, TORSO_Y0 + 3
    for i, alg in enumerate('10'):
        for dy, linha in enumerate(_ALGARISMOS[alg]):
            for dx, c in enumerate(linha):
                if c == '#':
                    d[(x0 + i * 5 + dx, y0 + dy)] = BORDA
    return d


def camisa_xadrez(quadro):
    """Camisa xadrez de flanela: a social, com as faixas cruzando as costas e as mangas."""
    d = camisa_social(quadro)
    for (x, y), cor in list(d.items()):
        if cor == BORDA:
            continue
        vertical = (x - TORSO_X0) % 5 in (0, 1)
        horizontal = (y - TORSO_Y0) % 5 in (0, 1)
        if vertical and horizontal:
            d[(x, y)] = BORDA          # onde as faixas se cruzam, o tom mais escuro
        elif vertical or horizontal:
            d[(x, y)] = SOMBRA
    return d


def camisa_jaleco(quadro):
    """Jaleco de laboratorio: comprido ate a coxa, com a gola, a meia-cinta e a fenda atras."""
    d = {}
    ret(d, TORSO_X0 - 2, TORSO_Y0 - 2, TORSO_X1 + 2, PERNA_Y0 + 4, BASE)
    _mangas(d, quadro, TORSO_Y1)
    ret(d, CX - 5, TORSO_Y0 - 3, CX + 4, TORSO_Y0 - 1, SOMBRA)          # a gola
    ret(d, CX - 4, TORSO_Y1 - 2, CX + 3, TORSO_Y1 - 1, SOMBRA)          # a meia-cinta
    ret(d, CX - 1, TORSO_Y1, CX - 1, PERNA_Y0 + 4, BORDA)               # a fenda
    return contornar(d, BORDA)


def camisa_sueter(quadro):
    """Sueter de trico: manga comprida, a tranca no meio das costas e a barra e os punhos canelados."""
    d = {}
    ret(d, TORSO_X0 - 1, TORSO_Y0 - 1, TORSO_X1 + 1, TORSO_Y1 + 1, BASE)
    _mangas(d, quadro, TORSO_Y1 - 1)
    ret(d, CX - 3, TORSO_Y0 - 2, CX + 2, TORSO_Y0 - 1, SOMBRA)          # a gola
    # a tranca: duas linhas em zigue-zague, uma espelhando a outra
    for y in range(TORSO_Y0 + 1, TORSO_Y1 - 1):
        z = (y // 2) % 2
        d[(CX - 2 + z, y)] = SOMBRA
        d[(CX + 1 - z, y)] = SOMBRA
    # o canelado: listrinhas em pe na barra e nos punhos
    for (x, y), cor in list(d.items()):
        if y >= TORSO_Y1 - 1 and x % 2 == 0:
            d[(x, y)] = SOMBRA
    return contornar(d, BORDA)


# As letras da camisa do DPI, como os algarismos da camisa de time.
_LETRAS = {
    'D': ['##.', '#.#', '#.#', '#.#', '##.'],
    'P': ['###', '#.#', '###', '#..', '#..'],
    'I': ['###', '.#.', '.#.', '.#.', '###'],
}


def camisa_dpi(quadro):
    """A camiseta do departamento, com DPI nas costas."""
    d = camisa_camiseta(quadro)
    x0, y0 = CX - 6, TORSO_Y0 + 3
    for i, letra in enumerate('DPI'):
        for dy, linha in enumerate(_LETRAS[letra]):
            for dx, c in enumerate(linha):
                if c == '#':
                    d[(x0 + i * 4 + dx, y0 + dy)] = BORDA
    return d


# ---------------------------------------------------------------------- calca
def calca_longa(quadro):
    d = {}
    p = passo(quadro)
    ret(d, TORSO_X0, TORSO_Y1 - 1, TORSO_X1, PERNA_Y0 + 1, BASE)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PERNA_Y0, x1 + 1, PERNA_Y1 + dy, BASE)
        ret(d, x0 - 1, PERNA_Y1 - 1 + dy, x1 + 1, PERNA_Y1 + dy, SOMBRA)
    return contornar(d, BORDA)


def calca_bermuda(quadro):
    d = {}
    p = passo(quadro)
    ret(d, TORSO_X0, TORSO_Y1 - 1, TORSO_X1, PERNA_Y0 + 1, BASE)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PERNA_Y0, x1 + 1, PERNA_Y0 + 3, BASE)
        ret(d, x0 - 1, PERNA_Y0 + 2, x1 + 1, PERNA_Y0 + 3, SOMBRA)
    return contornar(d, BORDA)


def calca_saia(quadro):
    d = {}
    ret(d, TORSO_X0, TORSO_Y1 - 1, TORSO_X1, PERNA_Y0, BASE)
    # abre para fora conforme desce
    for i, y in enumerate(range(PERNA_Y0, PERNA_Y0 + 5)):
        ret(d, TORSO_X0 - i, y, TORSO_X1 + i, y, BASE)
    ret(d, TORSO_X0 - 4, PERNA_Y0 + 4, TORSO_X1 + 4, PERNA_Y0 + 4, SOMBRA)
    return contornar(d, BORDA)


def calca_short(quadro):
    """Short: so a cintura e um palmo de perna."""
    d = {}
    ret(d, TORSO_X0, TORSO_Y1 - 1, TORSO_X1, PERNA_Y0 + 1, BASE)
    ret(d, TORSO_X0, PERNA_Y0, TORSO_X1, PERNA_Y0 + 1, SOMBRA)
    return contornar(d, BORDA)


def calca_pantalona(quadro):
    """Pantalona: as pernas abrem conforme descem, ate cobrir o sapato pela metade."""
    d = {}
    p = passo(quadro)
    ret(d, TORSO_X0, TORSO_Y1 - 1, TORSO_X1, PERNA_Y0 + 1, BASE)
    for (x0, x1), dy, s in ((PERNA_E, p['pe_e'], -1), (PERNA_D, p['pe_d'], 1)):
        for y in range(PERNA_Y0, PE_Y0 + 1 + dy):
            abre = (y - PERNA_Y0) // 3
            xa, xb = (x0 - 1 - abre, x1 + 1) if s < 0 else (x0 - 1, x1 + 1 + abre)
            ret(d, xa, y, xb, y, BASE)
        ret(d, x0 - 3, PE_Y0 - 1 + dy, x1 + 3, PE_Y0 + dy, SOMBRA)
    return contornar(d, BORDA)


def calca_rasgada(quadro):
    """Calca rasgada: a comprida, com os joelhos abertos - a pele aparece por baixo."""
    d = calca_longa(quadro)
    p = passo(quadro)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        joelho = PERNA_Y0 + 3
        for x in range(x0 + 1, x1):
            d.pop((x, joelho), None)
            d.pop((x, joelho + 1), None)
        d[(x0, joelho)] = BORDA
        d[(x1, joelho + 1)] = BORDA
    return d


def calca_saia_longa(quadro):
    """Saia longa: abre da cintura ate o tornozelo."""
    d = {}
    ret(d, TORSO_X0, TORSO_Y1 - 1, TORSO_X1, PERNA_Y0, BASE)
    for i, y in enumerate(range(PERNA_Y0, PE_Y0)):
        abre = min(i // 2 + 1, 5)
        ret(d, TORSO_X0 - abre, y, TORSO_X1 + abre, y, BASE)
    ret(d, TORSO_X0 - 5, PE_Y0 - 2, TORSO_X1 + 5, PE_Y0 - 1, SOMBRA)
    return contornar(d, BORDA)


def calca_cargo(quadro):
    """Calca cargo: a comprida, com o bolso grande do lado de fora de cada coxa."""
    d = calca_longa(quadro)
    for xa in (PERNA_E[0] - 1, PERNA_D[1] - 1):
        ret(d, xa, PERNA_Y0 + 2, xa + 2, PERNA_Y0 + 5, SOMBRA)
        ret(d, xa, PERNA_Y0 + 2, xa + 2, PERNA_Y0 + 2, BORDA)           # a aba do bolso
    return d


def calca_jogger(quadro):
    """Calca de moletom: solta na coxa, com o cos de elastico e o punho justo no tornozelo."""
    d = {}
    p = passo(quadro)
    ret(d, TORSO_X0, TORSO_Y1 - 1, TORSO_X1, PERNA_Y0 + 1, BASE)
    ret(d, TORSO_X0, PERNA_Y0 + 1, TORSO_X1, PERNA_Y0 + 1, SOMBRA)       # o cos
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PERNA_Y0, x1 + 1, PERNA_Y1 - 2 + dy, BASE)
        ret(d, x0, PERNA_Y1 - 1 + dy, x1, PERNA_Y1 + dy, SOMBRA)         # o punho, mais justo
    return contornar(d, BORDA)


def calca_saia_plissada(quadro):
    """Saia plissada: a saia, com as pregas descendo da cintura ate a barra."""
    d = calca_saia(quadro)
    for (x, y), cor in list(d.items()):
        if cor == BASE and y >= PERNA_Y0 and (x - CX) % 3 == 0:
            d[(x, y)] = SOMBRA
    return d


# --------------------------------------------------------------------- sapato
#
# O sapato era uma camada fixa, em cor final. Virou categoria: a peca sai em luminancia, e a cor e
# escolhida - o tenis grafite padrao e o sapato de antes.
def sapato_tenis(quadro):
    d = {}
    p = passo(quadro)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PE_Y0 + dy, x1 + 1, PE_Y1 + dy, BASE)
        ret(d, x0 - 1, PE_Y1 + dy, x1 + 1, PE_Y1 + dy, SOMBRA)
    return contornar(d, BORDA)


def sapato_cano_alto(quadro):
    """Tenis de cano alto: sobe pela canela, com a sola clara."""
    d = {}
    p = passo(quadro)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PE_Y0 - 3 + dy, x1 + 1, PE_Y1 + dy, BASE)
        ret(d, x0 - 1, PE_Y0 - 2 + dy, x1 + 1, PE_Y0 - 2 + dy, SOMBRA)
    d = contornar(d, BORDA)
    # a sola branca, que nao se tinge: cinza claro fixo nao existe aqui, entao vai a base
    return d


def sapato_bota(quadro):
    """Bota: cobre a canela inteira, com o salto marcado."""
    d = {}
    p = passo(quadro)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PERNA_Y0 + 3 + dy, x1 + 1, PE_Y1 + dy, BASE)
        ret(d, x0 - 1, PERNA_Y0 + 3 + dy, x1 + 1, PERNA_Y0 + 4 + dy, SOMBRA)
        ret(d, x0 - 1, PE_Y1 + dy, x1 + 1, PE_Y1 + dy, SOMBRA)
    return contornar(d, BORDA)


def sapato_chinelo(quadro):
    """Chinelo: so a sola e a tira - o pe aparece."""
    d = {}
    p = passo(quadro)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PE_Y1 + dy, x1 + 1, PE_Y1 + dy, BASE)
        ret(d, x0, PE_Y0 + dy, x0, PE_Y1 - 1 + dy, SOMBRA)
        ret(d, x1, PE_Y0 + dy, x1, PE_Y1 - 1 + dy, SOMBRA)
    return contornar(d, BORDA)


def sapato_social(quadro):
    """Sapato social: baixo e liso, com a costura em cima e o salto marcado."""
    d = {}
    p = passo(quadro)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        ret(d, x0 - 1, PE_Y0 + 1 + dy, x1 + 1, PE_Y1 + dy, BASE)
        ret(d, x0, PE_Y0 + 1 + dy, x1, PE_Y0 + 1 + dy, SOMBRA)          # a costura
        ret(d, x0 + 1, PE_Y1 + dy, x1 - 1, PE_Y1 + dy, BORDA)           # o salto
    return contornar(d, BORDA)


def sapato_sandalia(quadro):
    """Sandalia: a sola, a tira do tornozelo e a do calcanhar - o pe aparece entre elas."""
    d = {}
    p = passo(quadro)
    for (x0, x1), dy in ((PERNA_E, p['pe_e']), (PERNA_D, p['pe_d'])):
        meio = (x0 + x1) // 2
        ret(d, x0 - 1, PE_Y1 + dy, x1 + 1, PE_Y1 + dy, BASE)            # a sola
        ret(d, x0, PE_Y0 - 1 + dy, x1, PE_Y0 - 1 + dy, BASE)            # a tira do tornozelo
        ret(d, meio, PE_Y0 + dy, meio, PE_Y1 - 1 + dy, SOMBRA)          # a do calcanhar
    return contornar(d, BORDA)


# --------------------------------------------------------------------- mochila
#
# De costas, a mochila e o que mais aparece depois do cabelo. Ela vai entre a camisa e o cabelo: o
# cabelo comprido cai por cima dela.
def mochila_nenhuma(quadro):
    return {}


def mochila_mochila(quadro):
    """A mochila: o corpo nas costas, o bolso da frente e as alcas nos ombros."""
    d = {}
    ret(d, TORSO_X0 + 1, TORSO_Y0 - 1, TORSO_X1 - 1, TORSO_Y1 + 1, BASE)
    ret(d, TORSO_X0 + 3, TORSO_Y0 + 6, TORSO_X1 - 3, TORSO_Y1, SOMBRA)       # o bolso
    ret(d, TORSO_X0 + 3, TORSO_Y0 + 6, TORSO_X1 - 3, TORSO_Y0 + 6, BORDA)    # o ziper do bolso
    ret(d, TORSO_X0 + 1, TORSO_Y0 - 1, TORSO_X1 - 1, TORSO_Y0, SOMBRA)       # a tampa
    ret(d, CX - 2, TORSO_Y0 - 3, CX + 1, TORSO_Y0 - 2, SOMBRA)               # a alca de mao
    return contornar(d, BORDA)


def mochila_bolsa(quadro):
    """A bolsa de lado: a alca atravessa as costas, e a bolsa fica no quadril."""
    d = {}
    for i in range(TORSO_Y1 - TORSO_Y0 + 2):
        x = TORSO_X0 + i
        ret(d, x, TORSO_Y0 - 1 + i, x + 1, TORSO_Y0 - 1 + i, SOMBRA)
    ret(d, TORSO_X1 - 3, TORSO_Y1 - 3, TORSO_X1 + 4, TORSO_Y1 + 3, BASE)
    ret(d, TORSO_X1 - 3, TORSO_Y1 - 3, TORSO_X1 + 4, TORSO_Y1 - 2, SOMBRA)
    return contornar(d, BORDA)


def mochila_pochete(quadro):
    """Pochete: a cinta na cintura e a bolsinha atras, no meio das costas."""
    d = {}
    ret(d, TORSO_X0 - 1, TORSO_Y1 - 2, TORSO_X1 + 1, TORSO_Y1 - 1, SOMBRA)   # a cinta
    ret(d, CX - 5, TORSO_Y1 - 4, CX + 4, TORSO_Y1 + 1, BASE)                 # a bolsinha
    ret(d, CX - 5, TORSO_Y1 - 2, CX + 4, TORSO_Y1 - 2, BORDA)                # o ziper
    return contornar(d, BORDA)


def mochila_ecobag(quadro):
    """Ecobag: a sacola de pano pendurada no ombro esquerdo, com as duas alcas compridas."""
    d = {}
    x0, x1 = TORSO_X0 - 6, TORSO_X0 + 1
    for xa in (TORSO_X0 - 1, TORSO_X0 + 1):                                  # as alcas
        ret(d, xa, TORSO_Y0 - 1, xa, TORSO_Y0 + 5, SOMBRA)
    ret(d, x0, TORSO_Y0 + 5, x1, TORSO_Y1 + 4, BASE)                         # a sacola
    ret(d, x0, TORSO_Y1 + 2, x1, TORSO_Y1 + 4, SOMBRA)                       # o fundo
    ret(d, x0 + 2, TORSO_Y0 + 8, x1 - 2, TORSO_Y0 + 9, SOMBRA)               # a estampa
    return contornar(d, BORDA)


# ------------------------------------------------------------------- formatura
#
# O capelo de quem passou no TCC. Cor final, como o sapato era: preto com a borla dourada. Vai por
# cima de tudo, inclusive do cabelo mais alto - e o que a pessoa ganhou.
CAPELO      = ( 34,  34,  42, 255)
CAPELO_LUZ  = ( 74,  74,  92, 255)
CAPELO_FUNDO= ( 20,  20,  26, 255)
BORLA       = (232, 188,  62, 255)
BORLA_S     = (176, 132,  40, 255)


def capelo(quadro):
    d = {}
    # a copa, abracando o alto da cabeca
    ret(d, CABECA_X0 + 1, 5, CABECA_X1 - 1, 10, CAPELO)
    ret(d, CABECA_X0 + 1, 9, CABECA_X1 - 1, 10, CAPELO_FUNDO)
    # a placa: um losango achatado, mais largo que a cabeca
    for y in range(0, 8):
        meia = 17 - abs(y - 3) * 4 if y <= 3 else 17 - (y - 3) * 4
        if meia <= 0:
            continue
        ret(d, CX - meia, y, CX + meia - 1, y, CAPELO_LUZ if y < 3 else CAPELO)
    # o botao no meio, e o cordao ate a beirada da direita
    ret(d, CX - 1, 3, CX, 3, BORLA)
    ret(d, CX + 1, 3, CX + 12, 3, BORLA_S)
    # a borla, caindo do lado
    ret(d, CX + 12, 4, CX + 12, 12, BORLA)
    ret(d, CX + 11, 13, CX + 13, 16, BORLA)
    ret(d, CX + 11, 16, CX + 13, 16, BORLA_S)
    return contornar(d, CONTORNO)


# ------------------------------------------------------------------- escrever
PECAS = {
    'corpo':            corpo,
    'sapato_tenis':     sapato_tenis,
    'sapato_cano_alto': sapato_cano_alto,
    'sapato_bota':      sapato_bota,
    'sapato_chinelo':   sapato_chinelo,
    'sapato_social':    sapato_social,
    'sapato_sandalia':  sapato_sandalia,
    'mochila_nenhuma':  mochila_nenhuma,
    'mochila_mochila':  mochila_mochila,
    'mochila_bolsa':    mochila_bolsa,
    'mochila_pochete':  mochila_pochete,
    'mochila_ecobag':   mochila_ecobag,
    'capelo':           capelo,
    'cabelo_curto':     lambda q: cabelo_curto(),
    'cabelo_longo':     lambda q: cabelo_longo(),
    'cabelo_coque':     lambda q: cabelo_coque(),
    'cabelo_espetado':  lambda q: cabelo_espetado(),
    'cabelo_raspado':   lambda q: cabelo_raspado(),
    'cabelo_careca':    lambda q: cabelo_careca(),
    'cabelo_medio':     lambda q: cabelo_medio(),
    'cabelo_chanel':    lambda q: cabelo_chanel(),
    'cabelo_rabo':      lambda q: cabelo_rabo(),
    'cabelo_marias':    lambda q: cabelo_marias(),
    'cabelo_black':     lambda q: cabelo_black(),
    'cabelo_cacheado':  lambda q: cabelo_cacheado(),
    'cabelo_tranca':    lambda q: cabelo_tranca(),
    'cabelo_dreads':    lambda q: cabelo_dreads(),
    'cabelo_moicano':   lambda q: cabelo_moicano(),
    'cabelo_cacheado_curto': lambda q: cabelo_cacheado_curto(),
    'cabelo_calvo':     lambda q: cabelo_calvo(),
    'cabelo_coques':    lambda q: cabelo_coques(),
    'cabelo_nago':      lambda q: cabelo_nago(),
    'camisa_camiseta':  camisa_camiseta,
    'camisa_regata':    camisa_regata,
    'camisa_moletom':   camisa_moletom,
    'camisa_manga_longa': camisa_manga_longa,
    'camisa_listrada':  camisa_listrada,
    'camisa_social':    camisa_social,
    'camisa_jaqueta':   camisa_jaqueta,
    'camisa_time':      camisa_time,
    'camisa_xadrez':    camisa_xadrez,
    'camisa_jaleco':    camisa_jaleco,
    'camisa_sueter':    camisa_sueter,
    'camisa_dpi':       camisa_dpi,
    'calca_longa':      calca_longa,
    'calca_bermuda':    calca_bermuda,
    'calca_saia':       calca_saia,
    'calca_short':      calca_short,
    'calca_pantalona':  calca_pantalona,
    'calca_rasgada':    calca_rasgada,
    'calca_saia_longa': calca_saia_longa,
    'calca_cargo':      calca_cargo,
    'calca_jogger':     calca_jogger,
    'calca_saia_plissada': calca_saia_plissada,
}

CANTOS = [(0, 0), (L, 0), (0, L), (L, L)]


def atlas(func):
    im = Image.new('RGBA', (L * 2, L * 2), (0, 0, 0, 0))
    px = im.load()
    for q, (cx, cy) in enumerate(CANTOS):
        for (x, y), cor in func(q).items():
            px[cx + x, cy + y] = cor
    return im


def json_do_atlas(nome):
    """O mesmo formato de atlas do Piskel que o DrawAnimatedComponent ja le."""
    quadros = []
    for q, (cx, cy) in enumerate(CANTOS):
        quadros.append(
            '    "%s%d.png": { "frame": { "x": %d, "y": %d, "w": %d, "h": %d },'
            ' "rotated": false, "trimmed": false,'
            ' "spriteSourceSize": { "x": 0, "y": 0, "w": %d, "h": %d },'
            ' "sourceSize": { "w": %d, "h": %d } }'
            % (nome, q, cx, cy, L, L, L, L, L, L))
    return ('{\n  "frames": {\n' + ',\n'.join(quadros) + '\n  },\n'
            '  "meta": { "app": "gerar_camadas.py", "version": "1.0",'
            ' "image": "%s.png", "format": "RGBA8888",'
            ' "size": { "w": %d, "h": %d } }\n}\n' % (nome, L * 2, L * 2))


def main(destino):
    os.makedirs(destino, exist_ok=True)
    for nome, func in PECAS.items():
        atlas(func).save(os.path.join(destino, nome + '.png'))
        with open(os.path.join(destino, nome + '.json'), 'w', encoding='utf-8') as f:
            f.write(json_do_atlas(nome))
        print('  ' + nome)
    print('%d pecas em %s' % (len(PECAS), destino))


if __name__ == '__main__':
    import sys
    main(sys.argv[1] if len(sys.argv) > 1 else '.')
