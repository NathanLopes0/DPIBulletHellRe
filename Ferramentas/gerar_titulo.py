#!/usr/bin/env python3
"""AS PECAS DO TITULO: o "DPI Bullet Hell" do menu como quatro quadros de uma folha de sprites.

A arte continua uma imagem so (Assets/DPIBHTitleMainMenu.png); este script acha, pelo alfa, onde
estao o D, o P, o I e o "Bullet Hell", e escreve Assets/DPIBHTitleMainMenu.json no formato que
Game::QuadrosDaFolha le - uma lista, para a ordem ser a da leitura: a linha de cima da esquerda
para a direita, depois a de baixo inteira. Cada quadro vira um ator (Scenes/TituloDeCena), e as
letras podem andar sozinhas (Interface/Titulo.h): em dezembro, o DPI desce para o gorro caber.

Rodar de novo depois de mudar a arte:

    python3 Ferramentas/gerar_titulo.py
"""
from PIL import Image
import json, os

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMAGEM = os.path.join(RAIZ, "Assets", "DPIBHTitleMainMenu.png")
SAIDA = os.path.join(RAIZ, "Assets", "DPIBHTitleMainMenu.json")

# Um pixel conta com alfa de metade para cima (Natal::Alfa::Cheio usa o mesmo corte).
CHEIO = 128


def faixas(cheios):
    """Os trechos seguidos de True: [(de, ate)], 'ate' incluso."""
    saida, comeco = [], None
    for i, c in enumerate(list(cheios) + [False]):
        if c and comeco is None:
            comeco = i
        elif not c and comeco is not None:
            saida.append((comeco, i - 1))
            comeco = None
    return saida


def caixa(alfa, x0, y0, x1, y1):
    """O menor retangulo com desenho dentro de (x0..x1, y0..y1)."""
    xs = [x for x in range(x0, x1 + 1) if any(alfa[y][x] for y in range(y0, y1 + 1))]
    ys = [y for y in range(y0, y1 + 1) if any(alfa[y][x] for x in range(x0, x1 + 1))]
    return min(xs), min(ys), max(xs) - min(xs) + 1, max(ys) - min(ys) + 1


def main():
    img = Image.open(IMAGEM).convert("RGBA")
    largura, altura = img.size
    a = img.split()[3].load()
    alfa = [[a[x, y] >= CHEIO for x in range(largura)] for y in range(altura)]

    linhas = faixas(any(alfa[y]) for y in range(altura))
    if len(linhas) != 2:
        raise SystemExit(f"esperava duas linhas de desenho (DPI e Bullet Hell), achei {len(linhas)}")

    quadros = []
    # A de cima: uma peca por letra, separadas por colunas vazias.
    y0, y1 = linhas[0]
    colunas = faixas(any(alfa[y][x] for y in range(y0, y1 + 1)) for x in range(largura))
    for nome, (x0, x1) in zip(["D", "P", "I"], colunas):
        quadros.append((nome, caixa(alfa, x0, y0, x1, y1)))
    if len(colunas) != 3:
        raise SystemExit(f"esperava tres letras na linha de cima, achei {len(colunas)}")
    # A de baixo: inteira.
    y0, y1 = linhas[1]
    quadros.append(("BulletHell", caixa(alfa, 0, y0, largura - 1, y1)))

    folha = {
        "frames": [{"filename": nome, "frame": {"x": x, "y": y, "w": w, "h": h}} for nome, (x, y, w, h) in quadros],
        "meta": {"image": os.path.basename(IMAGEM), "size": {"w": largura, "h": altura},
                 "gerado_por": "Ferramentas/gerar_titulo.py"},
    }
    with open(SAIDA, "w", encoding="utf-8") as f:
        json.dump(folha, f, indent=2)
        f.write("\n")
    for nome, q in quadros:
        print(nome, q)


if __name__ == "__main__":
    main()
