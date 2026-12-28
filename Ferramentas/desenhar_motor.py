#!/usr/bin/env python3
"""O motor do jogo: a forma do Lucas Ferreira na Fase Final da prova final do semestre (INF 216,
Documentacao/requisitos-semestre.md, D21), as maos dele e os tiros dela.

O jogo caiu, e quem o segura e o motor. A cabeca e a mesma do boneco (Ferramentas/desenhar_ferreira.py),
na mesma grade, mas cada celula vira 4x4 pixels em vez de 2x2: ele dobra de tamanho sem virar outro
desenho. A metade direita do rosto ainda nao foi renderizada - e so a malha -, atras dele gira a
engrenagem do motor, dos lados flutuam as chaves do bloco de codigo, e do pescoco para baixo ele se
desfaz em pixels. As maos sao os dois controles do jogo: o ponteiro do mouse e o direcional.

    python3 Ferramentas/desenhar_motor.py        # grava as tres folhas em Assets/

  Teachers/DPIBHFerreiraMotor        288x256  (72x64 celulas), 6 por linha
      Parado (6)     a engrenagem gira um dente, as chaves boiam, os pixels caem
      Atacando (3)   a boca acesa
      Malha (6)      so a malha: como ele se monta, e como se ve no escuro do desenhar()
      Rachando (4)   o break: as rachaduras, e as cores que se separam
  Teachers/DPIBHFerreiraMotorMaos    104x104  (26x26 celulas), 7 por linha
      Mouse, MouseAperta, Direcional, Cima, Baixo, Esquerda, Direita
  Teachers/Projectiles/DPIBHFerreiraMotorTiros  22x22
      Pixel (a parede do direcional), Alca (a da selecao), Quadro (a casa do passo), Foton (o anel do
      desenhar), Lixo (o tiro de sempre, corrompido), e QuadroAzul e QuadroRosa (a casa do passo do
      segundo e do terceiro professor em campo)

Os nomes das animacoes sao os que FerreiraMotor.cpp usa; um teste confere os dos tiros.
"""
import json
import math
import os
import random
import sys

from PIL import Image

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import desenhar_ferreira as df  # noqa: E402  (o boneco)

ESCALA = 4
LARGURA, ALTURA = 72, 64        # as celulas de um quadro do motor
MAO = 26                        # e de um das maos
MEIO = LARGURA // 2             # a coluna em que o rosto vira malha
CABECA_X, CABECA_Y = 4, 13      # onde a grade do boneco comeca, na do motor
PASTA = df.PASTA

FUNDO_DA_MALHA = (6, 26, 38, 255)
MALHA, MALHA_LUZ = (38, 150, 178, 255), (120, 244, 255, 255)
MAGENTA, MAGENTA_ESCURO, MAGENTA_LUZ = (232, 52, 196, 255), (112, 22, 104, 255), (255, 170, 240, 255)
ACO, ACO_LUZ, ACO_ESCURO, TRACO = (46, 52, 84, 255), (84, 94, 146, 255), (26, 28, 50, 255), (10, 10, 20, 255)
AMARELO = (255, 222, 96, 255)
BRANCO = (246, 250, 255, 255)
VERMELHO = (240, 62, 70, 255)
VERDE = (96, 236, 140, 255)


# ---- As partes -----------------------------------------------------------------------------------

def cabeca():
    """A cabeca do boneco, na grade do motor: um dicionario (x, y) -> cor."""
    c = {(x + CABECA_X, y + CABECA_Y): cor for (x, y), cor in df.corpo().items() if y < df.CABECA_ATE - 1}
    return c


def borda(camada):
    return {p for p in camada if any((p[0] + a, p[1] + b) not in camada for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)))}


def olhos(c):
    """As celulas claras dos olhos: o que ha de mais branco no rosto (o fone da orelha fica mais embaixo)."""
    return {p for p, cor in c.items() if min(cor[:3]) > 225 and p[1] < CABECA_Y + 18}


def feicoes(c):
    """Onde a pele encontra o cabelo, a barba, as sobrancelhas e a boca: o que faz da malha um rosto."""
    def pele(p):
        return p in c and c[p][0] > 190 and c[p][2] > 110
    return {p for p in c if pele(p) and any(q in c and not pele(q) for q in
                                            ((p[0] + 1, p[1]), (p[0] - 1, p[1]), (p[0], p[1] + 1), (p[0], p[1] - 1)))}


def malha(c, de=0):
    """O que esta a direita da coluna 'de' sem textura: o fundo escuro e os triangulos da malha."""
    saida = dict(c)
    beira = borda(c)
    abertos, tracos = olhos(c), feicoes(c)
    for (x, y) in c:
        if x < de:
            continue
        cor = FUNDO_DA_MALHA
        if (x, y) in beira or (x, y) in tracos:
            cor = MALHA_LUZ
        elif x % 6 == 0 or y % 6 == 0 or (x + y) % 6 == 0:
            cor = MALHA
        if (x, y) in abertos:
            cor = BRANCO
        saida[(x, y)] = cor
    if de:
        # A costura entre a textura e a malha: a linha de quem ainda esta renderizando.
        for (x, y) in c:
            if x == de:
                saida[(x, y)] = MAGENTA_LUZ if y % 3 else BRANCO
    return saida


def engrenagem(giro, cores=(ACO, ACO_LUZ, ACO_ESCURO), dentes=12, raio=25.5):
    """A do motor, atras da cabeca. 'giro': de 0 a 1, a fracao de um dente."""
    corpo, luz, sombra = cores
    cx, cy = LARGURA / 2 - 0.5, 31.0
    camada = {}
    for y in range(ALTURA):
        for x in range(LARGURA):
            dx, dy = x - cx, y - cy
            r = math.hypot(dx, dy)
            a = (math.degrees(math.atan2(dy, dx)) / 360.0 * dentes + giro) % 1.0
            fora = raio + (4.0 if 0.22 < a < 0.78 else 0.0)
            if r > fora or r < raio - 9.0:
                continue
            camada[(x, y)] = luz if dy < -dx * 0.3 and r > raio - 3 else (sombra if r < raio - 6.5 else corpo)
    for p in borda(camada):
        camada[p] = TRACO
    # O aro aceso, por dentro do traco.
    for (x, y) in list(camada):
        r = math.hypot(x - cx, y - cy)
        if raio - 5.0 < r < raio - 4.0:
            camada[(x, y)] = MAGENTA
    return camada


CHAVE = ["...xxx", "..xx..", "..xx..", "..xx..", "..xx..", "..xx..", "..xx..", ".xx...", "xx....", "xx....", ".xx...",
         "..xx..", "..xx..", "..xx..", "..xx..", "..xx..", "..xx..", "...xxx"]


def chave(x0, y0, espelhada, cor=MAGENTA, luz=MAGENTA_LUZ):
    camada = {}
    for j, linha in enumerate(CHAVE):
        texto = linha[::-1] if espelhada else linha
        for i, ch in enumerate(texto):
            if ch == "x":
                camada[(x0 + i, y0 + 2 * j)] = cor
                camada[(x0 + i, y0 + 2 * j + 1)] = cor
    contorno = {}
    for (x, y) in camada:
        for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            if (x + a, y + b) not in camada:
                contorno[(x + a, y + b)] = TRACO
    for (x, y) in camada:
        if (x - 1, y) not in camada and not espelhada or (x + 1, y) not in camada and espelhada:
            camada[(x, y)] = luz
    return {**contorno, **camada}


def controles(aceso):
    """O alto da engrenagem: os botoes do editor - tocar, pausar, parar. O de agora fica aceso."""
    camada = {}
    for x in range(25, 47):
        for y in range(1, 9):
            camada[(x, y)] = TRACO if x in (25, 46) or y in (1, 8) else ACO_ESCURO
    tocar = ["x..", "xx.", "xxx", "xx.", "x.."]
    pausar = ["x.x", "x.x", "x.x", "x.x", "x.x"]
    parar = ["...", "xxx", "xxx", "xxx", "..."]
    for k, (mapa, cor) in enumerate(((tocar, VERDE), (pausar, AMARELO), (parar, VERMELHO))):
        apagada = tuple(v // 3 for v in cor[:3]) + (255,)
        for j, linha in enumerate(mapa):
            for i, ch in enumerate(linha):
                if ch == "x":
                    camada[(28 + 6 * k + i, 2 + j + 1 - 1)] = cor if k == aceso else apagada
    return camada


def desfeito(c, passo, so_malha=False):
    """Do pescoco para baixo, os pixels que caem e somem; 'passo' de 0 a 5, num laco."""
    sorte = random.Random(216)
    camada = {}
    base = max(y for _, y in c)
    for k in range(46):
        x = sorte.randint(24, 47)
        fase = sorte.random()
        u = (fase + passo / 6.0) % 1.0
        y = base - 2 + int(u * 20)
        cor = sorte.choice((df.BARBA, df.JAQUETA_LUZ, df.FORRO, df.PELE)) if x < MEIO and not so_malha else MALHA
        if u > 0.72 and k % 2:
            continue
        lado = 2 if u < 0.45 else 1
        for a in range(lado):
            for b in range(lado):
                if y + b < ALTURA:
                    camada[(x + a, y + b)] = cor
    return camada


def boca(c, abre):
    """A boca aberta e acesa, no meio da barba."""
    camada = {}
    y0 = CABECA_Y + 23
    for y in range(y0 - abre, y0 + abre + 1):
        meia = 6 - abs(y - y0)
        for x in range(MEIO - meia, MEIO + meia):
            camada[(x, y)] = BRANCO if abs(y - y0) < abre - 1 and abs(x - MEIO) < meia - 2 else MALHA_LUZ
    return {p: cor for p, cor in camada.items() if p in c}


def rachaduras(c, quanto):
    sorte = random.Random(42)
    camada = {}
    for _ in range(2 + quanto):
        x, y = sorte.randint(22, 50), CABECA_Y + sorte.randint(2, 14)
        for _ in range(7 + 4 * quanto):
            if (x, y) in c:
                camada[(x, y)] = BRANCO if quanto > 1 else MAGENTA_LUZ
                if (x + 1, y) in c:
                    camada[(x + 1, y)] = MAGENTA
            x += sorte.choice((-1, 0, 1))
            y += sorte.choice((0, 1, 1))
    return camada


def deslocado(camada, dx, cor):
    """O fantasma de uma cor so, para o lado: a separacao das cores."""
    return {(x + dx, y): cor for (x, y) in camada}


# ---- Os quadros ----------------------------------------------------------------------------------

def imagem(camadas, w, h):
    im = Image.new("RGBA", (w * ESCALA, h * ESCALA), (0, 0, 0, 0))
    juntas = {}
    for camada in camadas:
        juntas.update(camada)
    for (x, y), cor in juntas.items():
        if 0 <= x < w and 0 <= y < h and cor[3]:
            im.paste(cor, (x * ESCALA, y * ESCALA, (x + 1) * ESCALA, (y + 1) * ESCALA))
    return im


def boia(k, de=6):
    return int(round(1.6 * math.sin(2 * math.pi * k / de)))


def do_motor():
    c = cabeca()
    rosto, so_malha = malha(c, MEIO), malha(c)
    escura = ((8, 30, 44, 255), (20, 74, 96, 255), (6, 20, 30, 255))
    quadros = {"Parado": [], "Atacando": [], "Malha": [], "Rachando": []}
    for k in range(6):
        d = boia(k)
        quadros["Parado"].append([engrenagem(k / 6.0), controles(0), desfeito(c, k), rosto,
                                  chave(1, 14 + d, False), chave(LARGURA - 7, 14 - d, True)])
    for k in range(3):
        quadros["Atacando"].append([engrenagem(k / 3.0), controles(0), desfeito(c, 2 * k), rosto, boca(c, 2 + k % 2),
                                    chave(0, 14, False, MAGENTA_LUZ, BRANCO), chave(LARGURA - 6, 14, True, MAGENTA_LUZ, BRANCO)])
    for k in range(6):
        d = boia(k)
        quadros["Malha"].append([engrenagem(k / 6.0, escura), controles(1), desfeito(c, k, True), so_malha,
                                 chave(1, 14 + d, False, MALHA, MALHA_LUZ), chave(LARGURA - 7, 14 - d, True, MALHA, MALHA_LUZ)])
    for k in range(4):
        dx = (2, -3, 4, -2)[k]
        quadros["Rachando"].append([engrenagem(0.25 * k), controles(2), deslocado(c, -dx, (255, 40, 80, 255)),
                                    deslocado(c, dx, (40, 220, 255, 255)), rosto, rachaduras(c, k),
                                    chave(1 - k, 14 + 2 * k, False, VERMELHO, AMARELO),
                                    chave(LARGURA - 7 + k, 14 + k, True, VERMELHO, AMARELO)])
    return {nome: [imagem(q, LARGURA, ALTURA) for q in qs] for nome, qs in quadros.items()}


PONTEIRO = ["kk..............", "kwk.............", "kwwk............", "kwwwk...........", "kwwwwk..........", "kwwwwwk.........",
            "kwwwwwwk........", "kwwwwwwwk.......", "kwwwwwwwwk......", "kwwwwwwwwwk.....", "kwwwwwwwwwwk....", "kwwwwwwkkkkkk...",
            "kwwwkwwk........", "kwwkkwwwk.......", "kwk..kwwk.......", "kk...kwwwk......", "......kwwk......", "......kkkk......"]


def mouse(aperta):
    """O ponteiro, com a sombra; apertando, os riscos do clique. A ponta fica no meio do quadro."""
    camada = {}
    cx = cy = MAO // 2 - 5
    cores = {"k": TRACO, "w": BRANCO if not aperta else (170, 246, 255, 255)}
    for j, linha in enumerate(PONTEIRO):
        for i, ch in enumerate(linha):
            if ch != ".":
                camada[(cx + i + 1, cy + j + 2)] = (4, 6, 14, 150)
    for j, linha in enumerate(PONTEIRO):
        for i, ch in enumerate(linha):
            if ch != ".":
                camada[(cx + i, cy + j)] = cores[ch]
    if aperta:
        for p in ((cx - 4, cy), (cx - 5, cy), (cx, cy - 4), (cx, cy - 5), (cx - 3, cy - 3), (cx - 4, cy - 4),
                  (cx + 4, cy - 3), (cx + 5, cy - 4), (cx - 3, cy + 4), (cx - 4, cy + 5)):
            camada[p] = MALHA_LUZ
    return camada


def direcional(apertada):
    """A cruz do controle, vista de frente; o braco apertado acende."""
    camada = {}
    m = MAO // 2
    def cheio(x0, y0, x1, y1, cor):
        for x in range(x0, x1):
            for y in range(y0, y1):
                camada[(x, y)] = cor
    cheio(m - 4, m - 11, m + 4, m + 11, TRACO)
    cheio(m - 11, m - 4, m + 11, m + 4, TRACO)
    cheio(m - 3, m - 10, m + 3, m + 10, ACO)
    cheio(m - 10, m - 3, m + 10, m + 3, ACO)
    for x in range(m - 3, m + 3):
        camada[(x, m - 10)] = ACO_LUZ
    for x in list(range(m - 10, m - 3)) + list(range(m + 3, m + 10)):
        camada[(x, m - 3)] = ACO_LUZ
    bracos = {"Cima": (m - 3, m - 10, m + 3, m - 3), "Baixo": (m - 3, m + 3, m + 3, m + 10),
              "Esquerda": (m - 10, m - 3, m - 3, m + 3), "Direita": (m + 3, m - 3, m + 10, m + 3)}
    if apertada in bracos:
        cheio(*bracos[apertada], AMARELO)
    pontas = {"Cima": [(0, -8), (-1, -7), (0, -7), (-1, -8)], "Baixo": [(0, 7), (-1, 7), (0, 6), (-1, 6)],
              "Esquerda": [(-8, 0), (-8, -1), (-7, 0), (-7, -1)], "Direita": [(7, 0), (7, -1), (6, 0), (6, -1)]}
    for nome, ps in pontas.items():
        for a, b in ps:
            camada[(m + a, m + b)] = TRACO if nome == apertada else BRANCO
    cheio(m - 1, m - 1, m + 1, m + 1, ACO_ESCURO)
    return camada


def das_maos():
    q = {"Mouse": [mouse(False)], "MouseAperta": [mouse(True)], "Direcional": [direcional("")]}
    for lado in ("Cima", "Baixo", "Esquerda", "Direita"):
        q[lado] = [direcional(lado)]
    return {nome: [imagem([c], MAO, MAO) for c in cs] for nome, cs in q.items()}


def dos_tiros():
    """Os tiros, em celulas de 2 px: quadrados, como o que ainda nao tem arte."""
    mapas = {
        "Pixel": (["...........", ".kkkkkkkkk.", ".kccccccck.", ".kcwwccbck.", ".kcwcccbck.", ".kcccccbck.", ".kccccccbk.",
                   ".kcccccbck.", ".kcbbbbbck.", ".kkkkkkkkk.", "..........."],
                  {"c": (60, 214, 240, 255), "w": BRANCO, "b": (22, 118, 166, 255)}),
        "Alca": (["...........", "..kkkkkkk..", ".kwwwwwwwk.", ".kwbbbbbwk.", ".kwbbbbbwk.", ".kwbbwbbwk.", ".kwbbbbbwk.",
                  ".kwbbbbbwk.", ".kwwwwwwwk.", "..kkkkkkk..", "..........."],
                 {"w": BRANCO, "b": (70, 120, 255, 255)}),
        "Quadro": (["kkkkkkkkkkk", "kaaaaaaaaak", "kaooooooosk", "kaoyyyyyosk", "kaoykkkyosk", "kaoykykyosk", "kaoykkkyosk",
                    "kaoyyyyyosk", "kaooooooosk", "kassssssssk", "kkkkkkkkkkk"],
                   {"a": (255, 214, 150, 255), "o": (242, 130, 40, 255), "y": (255, 190, 80, 255), "s": (160, 66, 20, 255)}),
        "Foton": (["....kkk....", "..kkyyykk..", ".kyyyyyyyk.", ".kyywwwyyk.", "kyywwwwwyyk", "kyywwwwwyyk", "kyywwwwwyyk",
                   ".kyywwwyyk.", ".kyyyyyyyk.", "..kkyyykk..", "....kkk...."],
                  {"y": (255, 214, 70, 255), "w": BRANCO}),
        "Lixo": (["...kkk.....", "..kmmmkkk..", ".kmmwmmgk..", "kkmwwmmggk.", "kmmmmkmmgk.", "kgmmkkkmmkk", ".kgmmkmmmmk",
                  ".kggmmmwmk.", "..kkmmwwmk.", "...kkmmmk..", ".....kkk..."],
                 {"m": MAGENTA, "w": BRANCO, "g": (70, 220, 240, 255)}),
    }
    casa = mapas["Quadro"][0]
    mapas["QuadroAzul"] = (casa, {"a": (190, 232, 255, 255), "o": (48, 132, 240, 255), "y": (110, 196, 255, 255), "s": (22, 58, 150, 255)})
    mapas["QuadroRosa"] = (casa, {"a": (255, 200, 236, 255), "o": (226, 62, 164, 255), "y": (255, 132, 208, 255), "s": (124, 22, 92, 255)})
    saida = {}
    for nome, (mapa, cores) in mapas.items():
        im = Image.new("RGBA", (22, 22), (0, 0, 0, 0))
        for j, linha in enumerate(mapa):
            for i, ch in enumerate(linha):
                if ch != ".":
                    im.paste(cores.get(ch, TRACO), (2 * i, 2 * j, 2 * i + 2, 2 * j + 2))
        saida[nome] = [im]
    return saida


# ---- As folhas -----------------------------------------------------------------------------------

def grava(nome, animacoes, colunas):
    quadros, tags = [], []
    for animacao, qs in animacoes.items():
        tags.append({"name": animacao, "from": len(quadros), "to": len(quadros) + len(qs) - 1, "direction": "forward"})
        quadros += qs
    w, h = quadros[0].size
    linhas = (len(quadros) + colunas - 1) // colunas
    folha = Image.new("RGBA", (colunas * w, linhas * h), (0, 0, 0, 0))
    frames = []
    base = os.path.basename(nome)
    for i, q in enumerate(quadros):
        x, y = (i % colunas) * w, (i // colunas) * h
        folha.paste(q, (x, y))
        frames.append({"filename": f"{base} {i}.png", "frame": {"x": x, "y": y, "w": w, "h": h}, "rotated": False,
                       "trimmed": False, "spriteSourceSize": {"x": 0, "y": 0, "w": w, "h": h},
                       "sourceSize": {"w": w, "h": h}, "duration": 100})
    folha.save(os.path.join(PASTA, nome + ".png"))
    with open(os.path.join(PASTA, nome + ".json"), "w", encoding="utf-8") as f:
        json.dump({"frames": frames, "meta": {"app": "desenhar_motor.py", "version": "1.0", "image": base + ".png",
                                              "format": "RGBA8888", "size": {"w": folha.width, "h": folha.height},
                                              "scale": "1", "frameTags": tags}}, f, indent=1)
    print(f"  Assets/Teachers/{nome}.png  {folha.width}x{folha.height}  ({len(quadros)} quadros)")


if __name__ == "__main__":
    grava("DPIBHFerreiraMotor", do_motor(), 6)
    grava("DPIBHFerreiraMotorMaos", das_maos(), 7)
    grava(os.path.join("Projectiles", "DPIBHFerreiraMotorTiros"), dos_tiros(), 7)
