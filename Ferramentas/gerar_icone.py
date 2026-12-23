#!/usr/bin/env python3
"""O ICONE DO JOGO NO WINDOWS: a Duvida do aluno num azulejo com o degrade do titulo.

Escreve Ferramentas/icone/icone.ico, que o icone.rc poe dentro do DPIBulletHellRe.exe. O Explorer,
a barra de tarefas e a janela usam esse icone: o SDL pega o primeiro do executavel.

Cada tamanho e desenhado na sua grade e so ampliado em numero inteiro, para o pixel ficar inteiro:

    16                a grade de 16, com um balao menor, feito a mao
    20, 40            a de 20, com o mesmo balao
    24, 48, 96        a de 24, com a Duvida de Assets/Player/PlayerProjectile1.png
    32, 64, 128, 256  a de 32, com a mesma Duvida

Rodar de novo depois de mudar o desenho:

    python3 Ferramentas/gerar_icone.py
"""
import os

from PIL import Image

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DUVIDA = os.path.join(RAIZ, "Assets", "Player", "PlayerProjectile1.png")
SAIDA = os.path.join(RAIZ, "Ferramentas", "icone", "icone.ico")

# As cores do titulo (gerar_titulo.py) e as da Duvida.
CIANO = (95, 205, 228, 255)
AZUL = (65, 155, 207, 255)
FUNDO = (38, 92, 156, 255)
ESCURO = (16, 24, 48, 255)
PAPEL = (250, 250, 240, 255)
TINTA = (40, 110, 220, 255)
BORDA = (28, 48, 104, 255)

BALAO_PEQUENO = [
    ".##########.",
    "#oooooooooo#",
    "#ooo????ooo#",
    "#oo??oo??oo#",
    "#oooooo??oo#",
    "#oooo???ooo#",
    "#oooo??oooo#",
    "#oooooooooo#",
    "#oooo??oooo#",
    "#oooooooooo#",
    ".#ooo#####..",
    ".#o##.......",
    ".##.........",
]

# O lado da grade -> os tamanhos que saem dela.
GRADES = {16: (16,), 20: (20, 40), 24: (24, 48, 96), 32: (32, 64, 128, 256)}


def balao_pequeno():
    cores = {"#": BORDA, "o": PAPEL, "?": TINTA}
    balao = Image.new("RGBA", (len(BALAO_PEQUENO[0]), len(BALAO_PEQUENO)))
    for y, linha in enumerate(BALAO_PEQUENO):
        for x, c in enumerate(linha):
            if c in cores:
                balao.putpixel((x, y), cores[c])
    return balao


def duvida():
    """O primeiro quadro da folha, de 24 x 24, sem a sobra em volta."""
    quadro = Image.open(DUVIDA).convert("RGBA").crop((0, 0, 24, 24))
    return quadro.crop(quadro.getbbox())


def azulejo(lado):
    """O quadrado de cantos cortados: contorno escuro e o degrade em faixas, com a passagem em xadrez."""
    canto = 2 if lado < 24 else 3
    imagem = Image.new("RGBA", (lado, lado))
    for y in range(lado):
        for x in range(lado):
            ao_canto = min(x, lado - 1 - x) + min(y, lado - 1 - y)
            if ao_canto < canto:
                continue
            na_borda = min(x, y, lado - 1 - x, lado - 1 - y) == 0 or ao_canto == canto
            if na_borda:
                cor = ESCURO
            else:
                faixa = 3 * y / lado + (0.12 if (x + y) % 2 else -0.12)
                cor = CIANO if faixa < 1 else AZUL if faixa < 2 else FUNDO
            imagem.putpixel((x, y), cor)
    return imagem


def desenhar(lado):
    balao = balao_pequeno() if lado < 24 else duvida()
    imagem = azulejo(lado)
    imagem.alpha_composite(balao, ((lado - balao.width) // 2, (lado - balao.height + 1) // 2))
    return imagem


def main():
    imagens = []
    for lado, tamanhos in GRADES.items():
        grade = desenhar(lado)
        imagens += [grade.resize((t, t), Image.NEAREST) for t in tamanhos]
    imagens.sort(key=lambda i: i.width, reverse=True)
    os.makedirs(os.path.dirname(SAIDA), exist_ok=True)
    # Em BMP: o compilador de recursos do Visual Studio antigo recusa PNG dentro do .ico.
    imagens[0].save(SAIDA, format="ICO", bitmap_format="bmp", append_images=imagens[1:],
                    sizes=[i.size for i in imagens])
    print(SAIDA, [i.width for i in imagens])


if __name__ == "__main__":
    main()
