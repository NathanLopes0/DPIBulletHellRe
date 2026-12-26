#!/usr/bin/env python3
"""O Hugo (TCC - Trabalho de Conclusao de Curso): o retrato e os projeteis.

O RETRATO e arte final, feito de uma foto, e quem o desenha e
desenhar_retratos.py; este script so o grava junto com o resto. Os projeteis
continuam PROVISORIOS, no estilo de placeholder dos outros gerar_*.py: trocar os
PNG basta - os json de quadro continuam valendo.

    Hugo        o cartao do professor: o capelo da formatura em cima de uma
                monografia encadernada.
    Pagina      uma folha A4 com as linhas do texto - o que sai da monografia.
    Monografia  o volume encadernado, de capa azul e lombada com "TCC".
    Pergunta    o balao da pergunta de banca, com o ponto de interrogacao.
    Materias    um ladrilho de cada professor, COPIADO da folha de projeteis
                dele (MATERIAS, abaixo): no TCC o Hugo atira a materia do
                orientador e as da banca, e cada uma tem de ser reconhecida
                pelo projetil que o aluno ja enfrentou.
"""
from PIL import Image, ImageDraw, ImageFont
import json, os, sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
import desenhar_retratos  # noqa: E402  (o retrato em arte final)

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

CARTAO = (70, 58, 92, 255)
BORDA  = (196, 170, 230, 255)
TINTA  = (240, 234, 250, 255)
PRETO  = (28, 24, 36, 255)
PAPEL  = (244, 242, 232, 255)
LINHA  = (150, 150, 170, 255)
CAPA   = (46, 84, 160, 255)
CAPA_CLARA = (90, 130, 210, 255)
DOURADO = (236, 196, 80, 255)
BALAO  = (250, 226, 120, 255)
BALAO_BORDA = (170, 120, 30, 255)


def quadro_json(nome, w, h, quadros=1, lado=None):
    lado = lado or w
    colunas = max(1, w // lado)
    frames = []
    for i in range(quadros):
        x, y = (i % colunas) * lado, (i // colunas) * lado
        frames.append({
            "filename": f"{nome} {i}.placeholder",
            "frame": {"x": x, "y": y, "w": lado, "h": lado},
            "rotated": False, "trimmed": False,
            "spriteSourceSize": {"x": 0, "y": 0, "w": lado, "h": lado},
            "sourceSize": {"w": lado, "h": lado},
            "duration": 140,
        })
    return {
        "frames": frames,
        "meta": {"app": "gerar_hugo.py", "version": "1.0",
                 "image": f"{nome}.png", "format": "RGBA8888",
                 "size": {"w": w, "h": h}, "scale": "1"},
    }


def hugo():
    """O retrato do professor: a arte final, de desenhar_retratos.py (o cartao ficou para tras)."""
    return desenhar_retratos.retrato("Hugo")


def pagina():
    """A PAGINA: a folha com as linhas do texto e a dobra no canto."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.polygon([(8, 3), (20, 3), (25, 8), (25, 29), (8, 29)], fill=PAPEL, outline=PRETO)
    d.polygon([(20, 3), (20, 8), (25, 8)], fill=LINHA, outline=PRETO)
    for y in range(11, 27, 3):
        d.line([11, y, 22, y], fill=LINHA, width=1)
    return im


def monografia():
    """A MONOGRAFIA: o volume em pe, de frente, com o titulo dourado."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([6, 3, 26, 29], fill=CAPA, outline=PRETO)
    d.rectangle([6, 3, 9, 29], fill=CAPA_CLARA, outline=PRETO)
    d.rectangle([12, 8, 23, 12], fill=DOURADO)
    d.line([12, 16, 23, 16], fill=CAPA_CLARA, width=1)
    d.line([12, 19, 21, 19], fill=CAPA_CLARA, width=1)
    return im


def pergunta():
    """A PERGUNTA DE BANCA: o balao amarelo com a interrogacao."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse([3, 3, 28, 25], fill=BALAO, outline=BALAO_BORDA, width=2)
    d.polygon([(10, 22), (8, 30), (16, 24)], fill=BALAO, outline=BALAO_BORDA)
    # a interrogacao, em pixels grossos
    d.arc([11, 7, 21, 17], 200, 360, fill=PRETO, width=3)
    d.arc([11, 7, 21, 17], 0, 70, fill=PRETO, width=3)
    d.line([16, 16, 16, 18], fill=PRETO, width=3)
    d.rectangle([15, 20, 17, 22], fill=PRETO)
    return im


# De onde vem o ladrilho de cada professor: a folha e o quadro dela. Na ordem
# de Golpe::Materia (sem o Generico), que e a ordem dos quadros 3 a 12.
MATERIAS = [
    ("Andre",      "DPIBHAndreBaloes",         0),   # o balao do BOCA
    ("Salles",     "DPIBHSallesPilha",         0),   # um bloco da pilha
    ("Ricardo",    "DPIBHRicardoLogica",       1),   # o bit 1
    ("Thiago",     "DPIBHThiagoDados",         0),   # uma casa da tabela
    ("Luizinho",   "DPIBHLuizinhoMemoria",     1),   # a celula viva do heap
    ("Vladimir",   "DPIBHVladimirSimbolo",     0),   # o simbolo a
    ("Julio",      "DPIBHJulioToken",          8),   # o agente
    ("MariaLucia", "DPIBHMariaLuciaRequisito", 0),   # o post-it (o bug era menos a cara dela)
    ("Lucas",      "DPIBHLucasCodigo",         8),   # a promessa
    ("Vitor",      "DPIBHVitorTarefa",         20),  # o pacote
]

# Os professores que entraram depois: os ladrilhos vao no FIM da folha (o 22 em diante), para nenhum
# quadro de antes mudar de numero (Poder::kQuadroDoArroyo, kQuadroDoGoulart, kQuadroDoDaniel, kQuadroDoMichel,
# kQuadroDaSabrina, kQuadroDoFerreira, kQuadroDoMauro).
MATERIAS_NOVAS = [
    ("Arroyo",     "DPIBHArroyoNos",           0),   # o no da arvore de recursao (a folha saiu com as
                                                     # fases novas: fica o ladrilho que ja esta aqui)
    ("Goulart",    "DPIBHGoulartProcessos",    0),   # o cartao do processo P1
    ("Daniel",     "DPIBHDanielDados",         0),   # o monstrinho de fogo, um dado do catalogo
    ("Michel",     "DPIBHMichelNeuronios",     0),   # o neuronio da rede
    ("Sabrina",    "DPIBHSabrinaBases",        0),   # a base A, o nucleotideo
    ("Ferreira",   "DPIBHFerreiraTiros",       1),   # a moeda do jogo: so no retrato do poder dele
    ("Mauro",      "DPIBHMauroBalas",          0),   # a bala de caramelo: so no poder dele, que da nota
]


def ladrilho(folha, quadro, aqui=None, lado=30.0):
    """O quadro 'quadro' da folha de outro professor, cabendo em 'lado' px (de 32). Se a folha de origem nao
    existe mais (a do professor foi refeita), fica o ladrilho que ja esta na DPIBHHugoTcc, no quadro
    'aqui': a folha se regera sem mudar o que o aluno ja conhece."""
    pasta = os.path.join(RAIZ, "Assets", "Teachers", "Projectiles")
    origem = os.path.join(pasta, folha + ".png")
    if not os.path.exists(origem) and aqui is not None:
        atual = Image.open(os.path.join(pasta, "DPIBHHugoTcc.png")).convert("RGBA")
        x, y = (aqui % 4) * 32, (aqui // 4) * 32
        return atual.crop((x, y, x + 32, y + 32))
    im = Image.open(origem).convert("RGBA")
    with open(os.path.join(pasta, folha + ".json"), encoding="utf-8") as f:
        r = json.load(f)["frames"][quadro]["frame"]
    recorte = im.crop((r["x"], r["y"], r["x"] + r["w"], r["y"] + r["h"]))
    recorte = recorte.crop(recorte.getbbox() or (0, 0, r["w"], r["h"]))
    escala = lado / max(recorte.width, recorte.height)
    recorte = recorte.resize((max(1, round(recorte.width * escala)), max(1, round(recorte.height * escala))),
                             Image.NEAREST)
    saida = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    saida.alpha_composite(recorte, ((32 - recorte.width) // 2, (32 - recorte.height) // 2))
    return saida


# ---- OS ALVOS DOS OBJETIVOS (Objetivo.h): o que o aluno derruba para abrir o
# escudo do Hugo. Cores proprias, para nao se confundir com nenhuma materia.
VERDE = (90, 200, 120, 255)
VERMELHO = (220, 70, 70, 255)
AZUL_BALAO = (110, 170, 240, 255)


def fonte(tamanho):
    caminho = os.path.join(RAIZ, "Assets", "Fonts", "Carlito-Regular.ttf")
    try:
        return ImageFont.truetype(caminho, tamanho)
    except OSError:
        return ImageFont.load_default()


def assinatura():
    """A ASSINATURA: a folha da proposta com o rabisco e a linha de assinar."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([5, 4, 26, 28], fill=PAPEL, outline=PRETO)
    d.line([8, 22, 23, 22], fill=PRETO, width=1)
    d.line([(9, 19), (12, 13), (14, 19), (17, 12), (19, 18), (22, 14)], fill=CAPA, width=2)
    d.ellipse([20, 23, 26, 29], fill=VERDE, outline=PRETO)
    return im


def slide(numero, aceso=True):
    """O SLIDE da defesa: a tela do projetor com o numero dele. Aceso, e o da vez; apagado, o tiro o
    atravessa (Objetivo::SlideDaVez)."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    tela, faixa, tinta, metal = ((PAPEL, CAPA, PRETO, LINHA) if aceso else
                                 ((74, 78, 112, 205), (92, 98, 142, 205), (178, 184, 218, 235), (104, 108, 140, 205)))
    d.rectangle([1, 2, 30, 4], fill=metal)                       # o rolo da tela
    d.rectangle([3, 5, 28, 24], fill=tela)
    d.rectangle([3, 5, 28, 7], fill=faixa)                       # a barra do titulo
    d.line([15, 25, 15, 28], fill=metal, width=2)                # o pe
    d.line([10, 29, 21, 29], fill=metal, width=2)
    f = ImageFont.truetype(os.path.join(RAIZ, "Assets", "Fonts", "SairaSemiCondensed-SemiBold.ttf"), 20)
    d.fontmode = "1"
    caixa = d.textbbox((0, 0), numero, font=f)
    w, h = caixa[2] - caixa[0], caixa[3] - caixa[1]
    d.text((16 - w / 2 - caixa[0], 16 - h / 2 - caixa[1]), numero, font=f, fill=tinta)
    return im


def correcao():
    """A CORRECAO: o X vermelho da banca numa folha."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([5, 4, 26, 28], fill=PAPEL, outline=PRETO)
    d.line([9, 8, 22, 24], fill=VERMELHO, width=3)
    d.line([22, 8, 9, 24], fill=VERMELHO, width=3)
    return im


def bug():
    """O BUG dos experimentos: um besouro vermelho, de patas abertas."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    for y in (11, 16, 21):
        d.line([4, y - 2, 27, y + 2], fill=PRETO, width=2)
    d.ellipse([9, 7, 22, 27], fill=VERMELHO, outline=PRETO, width=2)
    d.ellipse([12, 3, 19, 10], fill=PRETO)
    d.line([15, 9, 15, 26], fill=PRETO, width=1)
    return im


# ---- OS OBJETIVOS DE ANDAR (Objetivo::Tipo): o que o aluno PEGA, e nao
# derruba. O verde e o mesmo do selo da assinatura: e o que se quer. Nenhum
# tem contorno vermelho - sao enfeites, e o tiro os atravessa.
def referencia():
    """A REFERENCIA: um livro verde de lado, com o marcador dourado."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([6, 5, 25, 27], fill=VERDE, outline=PRETO, width=2)
    d.rectangle([6, 5, 9, 27], fill=(50, 140, 80, 255), outline=PRETO)
    d.rectangle([12, 9, 22, 13], fill=PAPEL)
    d.polygon([(19, 3), (23, 3), (23, 12), (21, 10), (19, 12)], fill=DOURADO, outline=PRETO)
    return im


def versao():
    """A VERSAO FINAL: a monografia encadernada com a fita dourada e o visto."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle([5, 4, 26, 28], fill=CAPA, outline=PRETO, width=2)
    d.rectangle([5, 4, 9, 28], fill=CAPA_CLARA, outline=PRETO)
    d.line([18, 4, 18, 28], fill=DOURADO, width=3)
    d.line([(11, 16), (15, 21), (24, 10)], fill=VERDE, width=3)
    return im


def caixa():
    """A SECRETARIA: a bandeja de protocolo, onde a versao final e entregue."""
    im = Image.new("RGBA", (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.polygon([(3, 14), (29, 14), (26, 27), (6, 27)], fill=(150, 110, 70, 255), outline=PRETO)
    d.rectangle([8, 6, 24, 15], fill=PAPEL, outline=PRETO)
    d.line([11, 9, 21, 9], fill=LINHA)
    d.line([11, 12, 19, 12], fill=LINHA)
    d.ellipse([22, 2, 30, 10], fill=VERDE, outline=PRETO)
    return im


def folha():
    """Quatro quadros por linha, de 32 px. As linhas novas vao sempre no FIM.

        0 Pagina   1 Monografia   2 Pergunta   3 a 12 as materias (MATERIAS)
        13 Assinatura   14 a 16 os slides 1 a 3   17 Correcao   18 Bug
        19 Referencia   20 Versao   21 Caixa   22 Arroyo   23 Goulart   24 Daniel   25 Michel   26 Sabrina
        27 Ferreira (a moeda do poder)   28 Mauro (o caramelo do poder)
        (MATERIAS_NOVAS)
        29 a restricao "<=", o que o Hugo atira com o Mauro   30 a 32 os slides apagados
        33 o espinho, o que o Hugo atira com o Lucas Ferreira
    """
    desenhos = ([pagina(), monografia(), pergunta()] + [ladrilho(f, q, 3 + i) for i, (_, f, q) in enumerate(MATERIAS)] +
                [assinatura(), slide("1"), slide("2"), slide("3"), correcao(), bug()] +
                [referencia(), versao(), caixa()] + [ladrilho(f, q, 22 + i) for i, (_, f, q) in enumerate(MATERIAS_NOVAS)] +
                [ladrilho("DPIBHMauroRestricoes", 0, 29, 32.0)] + [slide(n, aceso=False) for n in "123"] +
                [ladrilho("DPIBHFerreiraFisica", 1, 33)])
    f = Image.new("RGBA", (128, 32 * ((len(desenhos) + 3) // 4)), (0, 0, 0, 0))
    for i, im in enumerate(desenhos):
        f.alpha_composite(im, ((i % 4) * 32, (i // 4) * 32))
    return f, len(desenhos)


def grava(im, nome, pasta, quadros=1, lado=None):
    destino = os.path.join(RAIZ, pasta)
    os.makedirs(destino, exist_ok=True)
    im.save(os.path.join(destino, nome + ".png"))
    with open(os.path.join(destino, nome + ".json"), "w", encoding="utf-8") as f:
        json.dump(quadro_json(nome, im.width, im.height, quadros, lado), f, indent=1)
    print(f"  {pasta}/{nome}.png  {im.width}x{im.height}  ({quadros} quadro(s))")


if __name__ == "__main__":
    desenhar_retratos.grava("Hugo")
    f, n = folha()
    grava(f, "DPIBHHugoTcc", "Assets/Teachers/Projectiles", quadros=n, lado=32)
