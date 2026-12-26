#!/usr/bin/env python3
"""O cabelo do Julio (INF 420 - Inteligencia Artificial), em arte final.

O resto do retrato (Assets/Teachers/DPIBHJulio.png, feito no Aseprite) nao muda. Este script desenha,
por cima, o cabelo: cheio no alto, com a linha da testa reta, e o degrade nos lados, que clareia do
cabelo ate a pele antes de chegar na orelha.

Ele le e grava o mesmo arquivo, e rodar outra vez da o mesmo desenho. A grade e a dos outros
retratos, de pixels de 2x2 (64x64 "pixels de desenho").

    python3 Ferramentas/desenhar_julio.py     # grava Assets/Teachers/DPIBHJulio.png

Depois dele, Ferramentas/animar_professores.py Julio refaz as animacoes.
"""
from PIL import Image
import os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ARQUIVO = os.path.join(RAIZ, "Assets", "Teachers", "DPIBHJulio.png")

COLUNA = 23   # a primeira coluna das linhas do CABELO, na grade
CORES = {
    "H": (31, 10, 3, 255), "h": (58, 32, 18, 255),                                   # o cabelo e o brilho
    "1": (66, 38, 20, 255), "2": (104, 68, 40, 255), "3": (142, 99, 60, 255),        # o degrade
    "4": (174, 126, 77, 255), "s": (201, 151, 93, 255),                              # ate a pele
}
# '.' deixa o que estiver ali.
CABELO = {
    5:  "...HHHHHHHHHHHH...",
    6:  ".HHHhhHHHhhHHhHHH.",
    7:  ".HHhHHHhhHHHhHHHH.",
    8:  "1HHHHhHHHHHhHHHHH1",
    9:  "11HHHHHHHHHHHHHH11",
    10: "221HssssssssssH122",
    11: "322ssssssssssss223",
    12: "33..............33",
    13: "43..............34",
}


def retrato():
    """O retrato, 128x128."""
    im = Image.open(ARQUIVO).convert("RGBA")
    px = im.load()
    for Y, linha in CABELO.items():
        assert len(linha) == 18, (Y, len(linha))
        for i, ch in enumerate(linha):
            if ch != ".":
                for dy in (0, 1):
                    for dx in (0, 1):
                        px[2 * (COLUNA + i) + dx, 2 * Y + dy] = CORES[ch]
    return im


def grava():
    retrato().save(ARQUIVO)
    print("  Assets/Teachers/DPIBHJulio.png  128x128")


if __name__ == "__main__":
    grava()
