#!/usr/bin/env python3
"""O GORRO DE NATAL: o enfeite que os professores e o D do titulo usam em dezembro (Regras/Natal.h).

Um gorro de pixel art, de frente: a aba de pelo branco embaixo, o corpo vermelho subindo e caindo
para a direita, e o pompom branco na ponta. O jogo o desenha em qualquer tamanho, a partir da
largura da aba (Natal::kAbaDe e Natal::kAbaAte), com o pe da aba na ultima linha da imagem.

As formas saem de mascaras; o contorno escuro e o que fica em volta delas, para o gorro ler em cima
de qualquer cabelo ou cartao. Rodar de novo da a mesma imagem.

    python3 Ferramentas/gerar_natal.py
"""
from PIL import Image, ImageDraw
import os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SAIDA = os.path.join(RAIZ, "Assets", "Icons", "DPIBHGorroDeNatal.png")

LARGURA, ALTURA = 32, 27

VERMELHO = (200, 32, 46, 255)
VERMELHO_CLARO = (236, 78, 84, 255)
VERMELHO_ESCURO = (142, 18, 34, 255)
PELO = (246, 246, 240, 255)
PELO_SOMBRA = (200, 208, 216, 255)
CONTORNO = (52, 14, 22, 255)

# A aba: de x = ABA_DE ate ABA_ATE (exclusivo), com o pe na ultima linha.
ABA_DE, ABA_ATE = 3, 28


def mascara(desenhar):
    m = Image.new("1", (LARGURA, ALTURA), 0)
    desenhar(ImageDraw.Draw(m))
    return m


def corpo(d):
    d.polygon([(7, 20), (9, 14), (11, 10), (14, 6), (18, 3), (22, 2), (25, 3), (27, 5), (28, 8), (28, 11),
               (26, 11), (25, 8), (23, 6), (21, 7), (20, 10), (21, 15), (23, 20)], fill=1)


def pompom(d):
    d.ellipse((24, 9, 30, 15), fill=1)


def aba(d):
    d.rounded_rectangle((ABA_DE, 19, ABA_ATE - 1, ALTURA - 2), radius=3, fill=1)


def main():
    m_corpo, m_pompom, m_aba = mascara(corpo), mascara(pompom), mascara(aba)
    img = Image.new("RGBA", (LARGURA, ALTURA), (0, 0, 0, 0))
    px = img.load()

    for y in range(ALTURA):
        for x in range(LARGURA):
            if m_aba.getpixel((x, y)):
                # O pelo: a ultima linha e o lado direito na sombra, e uns tufos soltos.
                sombra = y >= ALTURA - 3 or x >= ABA_ATE - 2 or (x + 2 * y) % 7 == 0
                px[x, y] = PELO_SOMBRA if sombra else PELO
            elif m_pompom.getpixel((x, y)):
                px[x, y] = PELO_SOMBRA if (x >= 28 or y >= 14) else PELO
            elif m_corpo.getpixel((x, y)):
                # A luz vem da esquerda: a borda esquerda clara, a direita e a dobra escuras.
                esquerda = not m_corpo.getpixel((x - 2, y)) if x >= 2 else True
                direita = not m_corpo.getpixel((x + 2, y)) if x + 2 < LARGURA else True
                if esquerda:
                    px[x, y] = VERMELHO_CLARO
                elif direita or (y <= 8 and x >= 22):
                    px[x, y] = VERMELHO_ESCURO
                else:
                    px[x, y] = VERMELHO

    # O contorno: todo pixel vazio encostado numa forma.
    cheio = [[px[x, y][3] > 0 for x in range(LARGURA)] for y in range(ALTURA)]
    for y in range(ALTURA):
        for x in range(LARGURA):
            if cheio[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                vx, vy = x + dx, y + dy
                if 0 <= vx < LARGURA and 0 <= vy < ALTURA and cheio[vy][vx]:
                    px[x, y] = CONTORNO
                    break

    img.save(SAIDA)
    print(f"{SAIDA}: {LARGURA}x{ALTURA}, aba de {ABA_DE} a {ABA_ATE}")


if __name__ == "__main__":
    main()
