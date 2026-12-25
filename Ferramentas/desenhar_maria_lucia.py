#!/usr/bin/env python3
"""A roupa da Maria Lucia (INF 221 - Engenharia de Software), em arte final.

O rosto, o cabelo e os bracos sao os do desenho dela (Assets/Teachers/DPIBHMariaLucia.png, feito no
Aseprite) e nao mudam. Este script desenha, por cima, a roupa: a camiseta roxa da Min@s Tech, o
projeto que ela orienta na UFV, uma calca leve e larga, clara, de barra solta, e a sandalia.

Ele le e grava o mesmo arquivo: apaga tudo do pescoco para baixo, menos os bracos, e desenha de novo.
Rodar outra vez da o mesmo desenho.

A grade e a dos outros retratos, de pixels de 2x2 (64x64 "pixels de desenho"). So o nome do projeto
sai em pixels de 1x1, para caber no peito e dar para ler.

    python3 Ferramentas/desenhar_maria_lucia.py     # grava Assets/Teachers/DPIBHMariaLucia.png

Depois dele, Ferramentas/animar_professores.py MariaLucia refaz as animacoes.
"""
from PIL import Image
import os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ARQUIVO = os.path.join(RAIZ, "Assets", "Teachers", "DPIBHMariaLucia.png")

COLUNA = 20   # a primeira coluna das linhas da ROUPA, na grade
CORES = {
    "r": (124, 72, 176, 255), "R": (94, 50, 142, 255), "g": (150, 100, 202, 255),    # a camiseta
    "c": (242, 197, 147, 255), "o": (215, 155, 109, 255),                            # a pele
    "l": (232, 236, 242, 255), "L": (200, 208, 222, 255),                            # a calca
    "s": (170, 125, 22, 255), "S": (152, 85, 11, 255),                               # a sandalia
}
# '.' deixa o que estiver ali (o cabelo e os bracos) e ' ' apaga.
ROUPA = {
    33: "......RRccccccccRR......",
    34: ".....rrRRccccccRRrr.....",
    35: "...rrrrrrRRccRRrrrrrr...",
    36: "..rrrrrrrrrRRrrrrrrrrr..",
    37: ".grrRrrrrrrrrrrrrrrRrrg.",
    38: ".rrrRrrrrrrrrrrrrrrRrrr.",
    39: "..RRRrrrrrrrrrrrrrrRRR..",
    40: ".....rrrrrrrrrrrrrr.....",
    50: ".....rrrrrrrrrrrrrR.....",
    51: ".....RRRRRRRRRRRRRR.....",
    52: "     lllllLllLlllll     ",
    53: "     lllllLLLLlllll     ",
    54: "     llllLL  LLllll     ",
    55: "     lllLlL  LlLlll     ",
    56: "     lllLlL  LlLlll     ",
    57: "    llllLlL  LlLllll    ",
    58: "    llLlLlL  LlLlLll    ",
    59: "    llLlLlL  LlLlLll    ",
    60: "    LLLLLLL  LLLLLLL    ",
    61: "      cccc    cccc      ",
    62: "      ScSc    cScS      ",
    63: "      ssss    ssss      ",
}
ROUPA.update({Y: ".....rrrrrrrrrrrrrr....." for Y in range(41, 50)})

# O nome do projeto, em pixels de 1x1: '#' e branco, e 'a', a cor da arroba.
NOME = [
    "#...#.#.#..#..aaa...###",
    "##.##.#.##.#.a...a.#...",
    "#.#.#.#.##.#.a.aaa.#...",
    "#.#.#.#.#.##.a.a.a..##.",
    "#...#.#.#.##.a.aaa....#",
    "#...#.#.#..#.a........#",
    "#...#.#.#..#..aaaa.###.",
    ".......................",
    "...###.####..##..#..#..",
    "....#..#....#..#.#..#..",
    "....#..###..#....####..",
    "....#..#....#..#.#..#..",
    "....#..####..##..#..#..",
]
CORES_DO_NOME = {"#": (255, 252, 246, 255), "a": (255, 206, 92, 255)}
NOME_X, NOME_Y = 53, 80


def retrato():
    """O retrato, 128x128."""
    im = Image.open(ARQUIVO).convert("RGBA")
    px = im.load()
    for Y, linha in ROUPA.items():
        assert len(linha) == 24, (Y, len(linha))
        for i, ch in enumerate(linha):
            if ch == ".":
                continue
            for dy in (0, 1):
                for dx in (0, 1):
                    px[2 * (COLUNA + i) + dx, 2 * Y + dy] = (0, 0, 0, 0) if ch == " " else CORES[ch]
    for dy, linha in enumerate(NOME):
        for dx, ch in enumerate(linha):
            if ch != ".":
                px[NOME_X + dx, NOME_Y + dy] = CORES_DO_NOME[ch]
    return im


def grava():
    retrato().save(ARQUIVO)
    print("  Assets/Teachers/DPIBHMariaLucia.png  128x128")


if __name__ == "__main__":
    grava()
