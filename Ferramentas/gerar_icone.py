#!/usr/bin/env python3
"""O ICONE DO JOGO NO WINDOWS E NO MAC: um mini "DPIBH" em pixel art, "DPI" em cima e "BH" embaixo, cada letra
de uma cor, num azulejo escuro.

Escreve Ferramentas/icone/icone.ico, que o icone.rc poe dentro do DPIBulletHellRe.exe. O Explorer,
a barra de tarefas e a janela usam esse icone: o SDL pega o primeiro do executavel. Escreve tambem o
icone.icns, que o executavel-mac.sh poe no aplicativo do Mac.

Cada tamanho sai de uma grade (GRADES) com letras do tamanho dela, e so e ampliado em numero
inteiro, para o pixel ficar inteiro.

Rodar de novo depois de mudar o desenho:

    python3 Ferramentas/gerar_icone.py
"""
import os

from PIL import Image

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SAIDA = os.path.join(RAIZ, "Ferramentas", "icone", "icone.ico")
SAIDA_MAC = os.path.join(RAIZ, "Ferramentas", "icone", "icone.icns")

AZULEJO = (30, 34, 72, 255)
CONTORNO = (12, 14, 34, 255)

# De cada letra: o brilho de cima, o corpo e a sombra de baixo.
CORES = {
    "D": ((255, 150, 160), (255, 77, 100), (200, 40, 80)),
    "P": ((255, 226, 130), (255, 180, 40), (225, 120, 20)),
    "I": ((175, 250, 150), (85, 215, 95), (35, 160, 85)),
    "B": ((170, 240, 255), (70, 200, 240), (35, 135, 215)),
    "H": ((240, 185, 255), (205, 115, 250), (145, 70, 215)),
}

# Do lado da grade: os tamanhos que saem dela, a altura das letras, a grossura do traco em pe
# e do deitado, as larguras de D, P e I e as de B e H. O vao entre as letras e de 1, e entre as linhas tambem.
GRADES = {
    16: ((16,), 6, 1, 1, (4, 4, 3), (6, 6)),
    20: ((20, 40), 7, 2, 1, (5, 5, 4), (8, 7)),
    24: ((24, 48, 96), 9, 2, 2, (7, 6, 4), (9, 9)),
    32: ((32, 64, 128, 256), 12, 3, 2, (9, 9, 6), (13, 12)),
}


def pontos(letra, largura, altura, traco, deitado):
    """Os pixels da letra, de (0, 0) a (largura - 1, altura - 1)."""
    meio = (altura - deitado + 1) // 2
    barra = range(meio, meio + deitado)
    cheios = set()
    for y in range(altura):
        em_cima, embaixo = y < deitado, y >= altura - deitado
        for x in range(largura):
            esquerda, direita = x < traco, x >= largura - traco
            if letra == "D":
                cheio = esquerda or direita or em_cima or embaixo
            elif letra == "P":
                cheio = esquerda or em_cima or y in barra or (direita and y < meio)
            elif letra == "I":
                cheio = (largura - traco) // 2 <= x < (largura + traco) // 2 or em_cima or embaixo
            elif letra == "B":
                cheio = esquerda or direita or em_cima or embaixo or y in barra
            else:
                cheio = esquerda or direita or y in barra
            if cheio:
                cheios.add((x, y))
    # Os cantos da direita que fazem a curva: o do D, na letra grossa, e maior.
    fim = largura - 1
    curva = {"D": [(fim, 0), (fim, altura - 1)], "P": [(fim, 0), (fim, meio + deitado - 1)],
             "B": [(fim, 0), (fim, altura - 1), (fim, meio + deitado // 2)]}
    if traco > 2:
        curva["D"] += [(fim - 1, 0), (fim, 1), (fim - 1, altura - 1), (fim, altura - 2)]
    return cheios - set(curva.get(letra, []))


def azulejo(lado):
    """O quadrado escuro de cantos cortados."""
    canto = 1 if lado < 24 else 2
    imagem = Image.new("RGBA", (lado, lado))
    for y in range(lado):
        for x in range(lado):
            if min(x, lado - 1 - x) + min(y, lado - 1 - y) >= canto:
                imagem.putpixel((x, y), AZULEJO)
    return imagem


def escrever(imagem, texto, larguras, altura, traco, deitado, topo):
    x0 = (imagem.width - sum(larguras) - len(larguras) + 1) // 2
    for letra, largura in zip(texto, larguras):
        brilho, corpo, sombra = CORES[letra]
        cheios = pontos(letra, largura, altura, traco, deitado)
        for x, y in cheios:     # a sombra projetada, um pixel para baixo
            if (x, y + 1) not in cheios:
                imagem.putpixel((x0 + x, topo + y + 1), CONTORNO)
        for x, y in cheios:
            cor = brilho if y < altura / 4 else sombra if y >= altura * 3 / 4 else corpo
            imagem.putpixel((x0 + x, topo + y), cor + (255,))
        x0 += largura + 1


def desenhar(lado):
    _, altura, traco, deitado, de_cima, de_baixo = GRADES[lado]
    imagem = azulejo(lado)
    topo = (lado - 2 * altura - 1) // 2
    escrever(imagem, "DPI", de_cima, altura, traco, deitado, topo)
    escrever(imagem, "BH", de_baixo, altura, traco, deitado, topo + altura + 1)
    return imagem


def main():
    imagens = []
    for lado, (tamanhos, *_) in GRADES.items():
        grade = desenhar(lado)
        imagens += [grade.resize((t, t), Image.NEAREST) for t in tamanhos]
    imagens.sort(key=lambda i: i.width, reverse=True)
    os.makedirs(os.path.dirname(SAIDA), exist_ok=True)
    # Em BMP: o compilador de recursos do Visual Studio antigo recusa PNG dentro do .ico.
    imagens[0].save(SAIDA, format="ICO", bitmap_format="bmp", append_images=imagens[1:],
                    sizes=[i.size for i in imagens])
    print(SAIDA, [i.width for i in imagens])
    # O Pillow tira os tamanhos menores do de 1024; os que passamos prontos ficam com o pixel inteiro.
    mac = [desenhar(32).resize((t, t), Image.NEAREST) for t in (1024, 512, 256, 128, 64, 32)]
    mac[0].save(SAIDA_MAC, format="ICNS", append_images=mac[1:])
    print(SAIDA_MAC)


if __name__ == "__main__":
    main()
