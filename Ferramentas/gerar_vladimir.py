#!/usr/bin/env python3
"""O Vladimir (INF 331 - Linguagens Formais e Automatos): o retrato e os projeteis.

O RETRATO e arte final, feito de uma foto, e quem o desenha e
desenhar_retratos.py; este script so o grava junto com o resto. O motivo
do antigo cartao provisorio (o automato de dois estados) ficou no objeto que ele
ergue no ataque (objetos_das_materias.py). Os projeteis continuam PROVISORIOS, no estilo de placeholder dos outros
gerar_*.py: trocar os PNG basta - os json de quadro continuam valendo.

OS PROJETEIS SAO OS SIMBOLOS DO ALFABETO. Num chefe de linguagens formais, a
rajada E uma palavra, e cada tiro e uma letra dela - entao "a" e "b" nao sao
enfeite de placeholder, sao o desenho certo. A folha tem oito quadros de 32x32
em 4x2, no mesmo arranjo dos projeteis do Salles.
"""
from PIL import Image, ImageDraw, ImageFont
import json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import desenhar_retratos  # noqa: E402  (o retrato em arte final)

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

CARTAO = (74, 94, 128, 255)
BORDA  = (150, 180, 220, 255)
TINTA  = (228, 238, 250, 255)
ESTADO = (122, 170, 220, 255)
ACEITA = (122, 210, 180, 255)
TRACO  = (40, 52, 70, 255)

# Uma cor por simbolo: e assim que o jogador le "(ab)*" na tela sem precisar
# distinguir as letras no meio do tiroteio. A letra confirma de perto, a cor
# conta de longe.
COR_A = (236, 196, 110, 255)   # ambar
COR_B = (150, 170, 240, 255)   # azul


def quadro_json(nome, w, h, quadros=1, lado=None):
    """O mesmo formato que o leitor de sprites do projeto espera.

    Com "quadros" > 1 a folha e lida como uma grade de 4 colunas, igual a dos
    projeteis do Salles - 4 em cima, o resto embaixo.
    """
    # UM QUADRO SO E A FOLHA INTEIRA, quadrada ou nao: o diagrama do automato
    # e mais largo que alto, e um quadro quadrado o desenharia esticado.
    largo, alto = (lado, lado) if lado else (w, h)
    frames = []
    for i in range(quadros):
        x, y = (i % 4) * largo, (i // 4) * alto
        frames.append({
            "filename": f"{nome} {i}.placeholder",
            "frame": {"x": x, "y": y, "w": largo, "h": alto},
            "rotated": False, "trimmed": False,
            "spriteSourceSize": {"x": 0, "y": 0, "w": largo, "h": alto},
            "sourceSize": {"w": largo, "h": alto},
            "duration": 120,
        })
    return {
        "frames": frames,
        "meta": {"app": "gerar_vladimir.py", "version": "1.0",
                 "image": f"{nome}.png", "format": "RGBA8888",
                 "size": {"w": w, "h": h}, "scale": "1"},
    }


def vladimir():
    """O retrato do professor: a arte final, de desenhar_retratos.py (o cartao ficou para tras)."""
    return desenhar_retratos.retrato("Vladimir")


def simbolo(letra, cor):
    """Um simbolo do alfabeto: 32x32, a letra num disco da cor dela."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([2, 2, 29, 29], fill=cor, outline=TRACO, width=2)
    # O brilho de cima da ao disco um volume que o circulo chapado nao tem.
    d.arc([6, 6, 25, 25], start=200, end=330, fill=(255, 255, 255, 120), width=2)
    d.text((13, 11), letra, fill=TRACO)
    return im


# A VARIAVEL S DA GRAMATICA, e a palavra vazia. O S e quadrado e roxo, e nao
# redondo: ele NAO E LETRA do alfabeto - e o que ainda vai virar letras -, e o
# aluno precisa ver isso de longe. A vazia e um epsilon apagado, que some logo.
COR_S = (190, 150, 240, 255)
CARLITO = os.path.join(RAIZ, "Assets", "Fonts", "Carlito-Regular.ttf")


def variavel():
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle([2, 2, 29, 29], radius=6, fill=COR_S, outline=TRACO, width=2)
    d.text((16, 16), "S", fill=TRACO, font=ImageFont.truetype(CARLITO, 20), anchor="mm")
    return im


def vazia():
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([4, 4, 27, 27], outline=(200, 200, 220, 150), width=2)
    d.text((16, 15), "\u03b5", fill=(220, 220, 240, 200), font=ImageFont.truetype(CARLITO, 20), anchor="mm")
    return im


def alfabeto():
    """A folha dos simbolos, em 4x4: 4 quadros de "a", 4 de "b", 4 do S e 4 da
    palavra vazia.

    QUATRO DE CADA, e nao um, porque o leitor de animacao do projeto recebe uma
    LISTA de quadros por animacao ("animacoes": {"A": [0,1,2,3]}). Com um quadro
    so a animacao existe e nao anima; com quatro da para pulsar depois sem mexer
    em arquivo nenhum.

    AS DUAS LINHAS DE BAIXO VIERAM DEPOIS, com a gramatica da fase 2, e ficam
    DEPOIS das letras: os quadros 0 a 7 continuam onde estavam.
    """
    folha = Image.new("RGBA", (128, 128), (0, 0, 0, 0))
    for i in range(4):
        folha.alpha_composite(simbolo("a", COR_A), (i * 32, 0))
        folha.alpha_composite(simbolo("b", COR_B), (i * 32, 32))
        folha.alpha_composite(variavel(), (i * 32, 64))
        folha.alpha_composite(vazia(), (i * 32, 96))
    return folha


def grava(im, nome, pasta, quadros=1, lado=None):
    destino = os.path.join(RAIZ, pasta)
    os.makedirs(destino, exist_ok=True)
    im.save(os.path.join(destino, nome + ".png"))
    with open(os.path.join(destino, nome + ".json"), "w", encoding="utf-8") as f:
        json.dump(quadro_json(nome, im.width, im.height, quadros, lado), f, indent=1)
    print(f"  {pasta}/{nome}.png  {im.width}x{im.height}  ({quadros} quadro(s))")


# ---------------------------------------------------------------------------
# A FASE 1: O AUTOMATO FINITO DESENHADO NO CAMPO
#
# Os tres estados sao aneis GRANDES, maiores que o cartao do professor (128 px):
# ele pousa DENTRO do estado em que esta, e o anel fica aparecendo em volta.
# O nome do estado fica embaixo, fora do cartao, para ser lido com ele em cima.
#
# O DIAGRAMA E UMA FIGURA SO, e nao uma seta por projetil: os estados tem lugar
# fixo no campo (Automato::kCentros, em Vladimir.cpp), entao as transicoes
# tambem tem - e uma figura so e o que deixa o desenho ser o da disciplina, com
# os lacos e as setas curvas, em vez de seis tiros parados.
# ---------------------------------------------------------------------------

LADO_DO_ESTADO = 192
RAIO_DO_ESTADO = 84

# Onde os estados ficam no campo (1200 x 800) e onde o diagrama comeca. Tem de
# bater com Vladimir::kCentrosDosEstados e kCentroDoDiagrama - ha teste.
CENTROS = [(220, 170), (600, 260), (980, 170)]
DIAGRAMA_X0, DIAGRAMA_Y0 = 100, 30
DIAGRAMA_W, DIAGRAMA_H = 1000, 400


def fonte(tamanho):
    return ImageFont.load_default(size=tamanho)


def estado(q, aceita, ativo):
    """Um estado do automato: o anel, o anel duplo se aceita, e o nome embaixo."""
    s = 2   # desenhado no dobro e reduzido: o anel sai liso
    im = Image.new("RGBA", (LADO_DO_ESTADO * s, LADO_DO_ESTADO * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c = LADO_DO_ESTADO * s // 2
    r = RAIO_DO_ESTADO * s
    cor = (235, 245, 255, 255) if ativo else ESTADO
    if ativo:
        d.ellipse([c - r, c - r, c + r, c + r], fill=(122, 170, 220, 60))
    d.ellipse([c - r, c - r, c + r, c + r], outline=cor, width=(8 if ativo else 5) * s // 2 * 2)
    if aceita:
        r2 = r - 12 * s
        d.ellipse([c - r2, c - r2, c + r2, c + r2], outline=ACEITA if not ativo else cor, width=4 * s)
    im = im.resize((LADO_DO_ESTADO, LADO_DO_ESTADO), Image.LANCZOS)

    # O NOME, numa placa embaixo do anel: q0, q1, q2.
    d = ImageDraw.Draw(im)
    c = LADO_DO_ESTADO // 2
    d.rounded_rectangle([c - 22, 162, c + 22, 186], radius=6, fill=CARTAO, outline=cor, width=2)
    d.text((c, 174), f"q{q}", fill=TINTA, font=fonte(16), anchor="mm")
    return im


def estados():
    """A folha dos estados: q0, q1, q2 e os tres acesos, em 4 colunas."""
    folha = Image.new("RGBA", (LADO_DO_ESTADO * 4, LADO_DO_ESTADO * 2), (0, 0, 0, 0))
    for i in range(6):
        q, ativo = i % 3, i >= 3
        x, y = (i % 4) * LADO_DO_ESTADO, (i // 4) * LADO_DO_ESTADO
        folha.alpha_composite(estado(q, q == 2, ativo), (x, y))
    return folha


def _bezier(p0, p1, p2, n=48):
    pts = []
    for i in range(n + 1):
        u = i / n
        x = (1 - u) ** 2 * p0[0] + 2 * (1 - u) * u * p1[0] + u * u * p2[0]
        y = (1 - u) ** 2 * p0[1] + 2 * (1 - u) * u * p1[1] + u * u * p2[1]
        pts.append((x, y))
    return pts


def _na_borda(centro, rumo, folga=0):
    import math
    (cx, cy), (rx, ry) = centro, rumo
    n = math.hypot(rx, ry) or 1.0
    r = RAIO_DO_ESTADO + folga
    return (cx + rx / n * r, cy + ry / n * r)


def _seta(d, pts, cor, s):
    import math
    d.line(pts, fill=cor, width=3 * s, joint="curve")
    (x1, y1), (x2, y2) = pts[-4], pts[-1]
    a = math.atan2(y2 - y1, x2 - x1)
    L, W = 16 * s, 8 * s
    d.polygon([(x2, y2),
               (x2 - L * math.cos(a) + W * math.sin(a), y2 - L * math.sin(a) - W * math.cos(a)),
               (x2 - L * math.cos(a) - W * math.sin(a), y2 - L * math.sin(a) + W * math.cos(a))], fill=cor)


def _rotulo(d, onde, letra, s):
    cor = COR_A if letra == "a" else COR_B
    x, y = onde
    d.ellipse([x - 13 * s, y - 13 * s, x + 13 * s, y + 13 * s], fill=cor, outline=TRACO, width=2 * s)
    d.text((x, y), letra, fill=TRACO, font=fonte(18 * s), anchor="mm")


def diagrama():
    """As transicoes de "termina em ab", desenhadas entre os tres estados.

    Esmaecido de proposito: e o mapa, e nao um tiro - o que machuca sao as
    letras. Cada seta leva a letra que a dispara, na cor dela.
    """
    s = 2
    im = Image.new("RGBA", (DIAGRAMA_W * s, DIAGRAMA_H * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    q = [((x - DIAGRAMA_X0) * s, (y - DIAGRAMA_Y0) * s) for x, y in CENTROS]
    cor = (200, 215, 235, 150)
    R = RAIO_DO_ESTADO * s

    def borda(i, alvo, folga=6):
        (cx, cy) = q[i]
        return _na_borda((cx / s, cy / s), (alvo[0] - cx, alvo[1] - cy), folga)

    def em_s(p):
        return (p[0] * s, p[1] * s)

    def arco(i, j, curva, letra):
        meio = ((q[i][0] + q[j][0]) / 2, (q[i][1] + q[j][1]) / 2)
        dx, dy = q[j][0] - q[i][0], q[j][1] - q[i][1]
        import math
        n = math.hypot(dx, dy)
        ctrl = (meio[0] - dy / n * curva * s, meio[1] + dx / n * curva * s)
        a, b = em_s(borda(i, ctrl)), em_s(borda(j, ctrl))
        pts = _bezier(a, ctrl, b)
        _seta(d, pts, cor, s)
        _rotulo(d, pts[len(pts) // 2], letra, s)

    def laco(i, para_cima, letra):
        cx, cy = q[i]
        sinal = -1 if para_cima else 1
        a = (cx - 34 * s, cy + sinal * (R - 10 * s))
        b = (cx + 34 * s, cy + sinal * (R - 10 * s))
        ctrl = (cx, cy + sinal * (R + 110 * s))
        pts = _bezier(a, ctrl, b)
        _seta(d, pts, cor, s)
        _rotulo(d, (cx, cy + sinal * (R + 52 * s)), letra, s)

    arco(0, 1, 40, "a")     # q0 -a-> q1
    arco(1, 2, 40, "b")     # q1 -b-> q2
    arco(2, 1, 40, "a")     # q2 -a-> q1
    arco(2, 0, 150, "b")    # q2 -b-> q0, por cima
    laco(0, False, "b")     # q0 -b-> q0
    laco(1, False, "a")     # q1 -a-> q1

    # A SETA DE ENTRADA, que marca o estado inicial.
    cx, cy = q[0]
    pts = [(cx - R - 70 * s, cy), (cx - R - 40 * s, cy), (cx - R - 8 * s, cy), (cx - R - 4 * s, cy)]
    _seta(d, pts, cor, s)
    return im.resize((DIAGRAMA_W, DIAGRAMA_H), Image.LANCZOS)


# ---- O COMPILADOR (a fase 2, Compilador.h) ----------------------------------
#
# TRES FAMILIAS, no desenho das outras fases. O LEXEMA que cai e um disco, como
# as letras do alfabeto - e tiro. O NO da arvore e um anel vazado, como os
# estados do automato da fase 1 - e mapa, e nao machuca. A INSTRUCAO e o disco
# esticado numa capsula, para caber a palavra. A cor diz o que e: verde o
# operador, roxo o resto, e o a e o b nas cores deles. Os identificadores a e b
# nao tem disco aqui: sao as proprias letras do Vladimir (alfabeto()), que caem e
# trocam no Intercambio como toda letra.

LEXEMAS = [("X", "x"), ("Igual", "="), ("Mais", "+"), ("Menos", "-"), ("Vezes", "*"),
           ("Fim", ";")] + [(f"N{d}", str(d)) for d in range(1, 10)]
INSTRUCOES = ["LOAD", "PUSH", "ADD", "SUB", "MUL", "STORE"]
LADO_DA_FICHA = 48


COR_DO_OPERADOR = ACEITA


def cor_do_lexema(texto):
    return {"a": COR_A, "b": COR_B}.get(texto, COR_DO_OPERADOR if texto in "+-*" else COR_S)


def _peca(desenha):
    """Uma peca de 48 x 48, desenhada em quatro vezes o tamanho e reduzida."""
    s = 4
    im = Image.new("RGBA", (LADO_DA_FICHA * s, LADO_DA_FICHA * s), (0, 0, 0, 0))
    desenha(ImageDraw.Draw(im), s, LADO_DA_FICHA * s / 2)
    return im.resize((LADO_DA_FICHA, LADO_DA_FICHA), Image.LANCZOS)


def _texto(d, c, texto, tamanho, cor):
    letra = ImageFont.truetype(CARLITO, tamanho)
    # Pelo meio da tinta, e nao da linha: o * e escrito no alto dela.
    x0, y0, x1, y1 = d.textbbox((c, c), texto, font=letra, anchor="mm")
    d.text((2 * c - (x0 + x1) / 2, 2 * c - (y0 + y1) / 2), texto, fill=cor, font=letra, anchor="mm",
           stroke_width=tamanho // 40, stroke_fill=cor)


def lexema(texto):
    """O lexema que cai: o disco do simbolo(), com o texto no meio."""
    def desenha(d, s, c):
        r = 15 * s
        d.ellipse([c - r, c - r, c + r, c + r], fill=cor_do_lexema(texto), outline=TRACO, width=2 * s)
        r = 11 * s
        d.arc([c - r, c - r, c + r, c + r], start=200, end=330, fill=(255, 255, 255, 120), width=2 * s)
        _texto(d, c, texto, 22 * s, TRACO)
    return _peca(desenha)


def instrucao(texto):
    """A instrucao: uma capsula na cor do no de onde ela sai."""
    cor = COR_S if texto in ("LOAD", "PUSH", "STORE") else COR_DO_OPERADOR

    def desenha(d, s, c):
        d.rounded_rectangle([c - 23 * s, c - 11 * s, c + 23 * s, c + 11 * s], radius=11 * s, fill=cor,
                            outline=TRACO, width=2 * s)
        _texto(d, c, texto, (13 if texto == "STORE" else 15) * s, TRACO)
    return _peca(desenha)


def no_da_arvore(texto):
    """O no da arvore: um estado() pequeno, com o texto dentro. A raiz, o =, tem o anel duplo da
    aceitacao: e onde a linha termina."""
    def desenha(d, s, c):
        r = 20 * s
        d.ellipse([c - r, c - r, c + r, c + r], fill=(30, 38, 54, 235), outline=ESTADO, width=3 * s)
        if texto == "=":
            r = 15 * s
            d.ellipse([c - r, c - r, c + r, c + r], outline=ACEITA, width=2 * s)
        _texto(d, c, texto, 23 * s, cor_do_lexema(texto))
    return _peca(desenha)


def fichas():
    """Os lexemas, as instrucoes e os nos da arvore, quatro por linha."""
    nos = [t for _, t in LEXEMAS if t != ";"] + ["a", "b"]
    todas = [lexema(t) for _, t in LEXEMAS] + [instrucao(i) for i in INSTRUCOES] + [no_da_arvore(t) for t in nos]
    L = LADO_DA_FICHA
    linhas = (len(todas) + 3) // 4
    f = Image.new("RGBA", (4 * L, linhas * L), (0, 0, 0, 0))
    for k, im in enumerate(todas):
        f.alpha_composite(im, ((k % 4) * L, (k // 4) * L))
    return f, len(todas)


if __name__ == "__main__":
    desenhar_retratos.grava("Vladimir")
    grava(alfabeto(), "DPIBHVladimirSimbolo", "Assets/Teachers/Projectiles",
          quadros=16, lado=32)
    grava(estados(), "DPIBHVladimirEstado", "Assets/Teachers/Projectiles",
          quadros=6, lado=LADO_DO_ESTADO)
    grava(diagrama(), "DPIBHVladimirDiagrama", "Assets/Teachers/Projectiles")
    folha, n = fichas()
    grava(folha, "DPIBHVladimirFicha", "Assets/Teachers/Projectiles", quadros=n, lado=LADO_DA_FICHA)

