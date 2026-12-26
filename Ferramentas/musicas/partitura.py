"""
A escrita das musicas do jogo (Ferramentas/gerar_musicas.py): as notas, os acordes e o que sai deles.

As notas se escrevem como "E5:3 r:1 G5:4 |": o nome, a oitava e a duracao em semicolcheias. Os acordes, como
"Em | C D |". Uma linha, daqui para a frente, e uma lista de (passo, duracao, altura, forca, liga).
"""

import re

PASSOS = 16   # as semicolcheias de um compasso

NOMES = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}


def midi(nome):
    """'F#5' -> 78."""
    m = re.fullmatch(r'([A-G])([#b]*)(-?\d)', nome)
    if not m:
        raise ValueError(f'nota que nao se le: {nome!r}')
    altura = NOMES[m[1]] + m[2].count('#') - m[2].count('b')
    return altura + 12 * (int(m[3]) + 1)


def notas(texto, tom=0, passos=PASSOS):
    """
    A linha que o texto diz, 'tom' semitons acima. 'r' e a pausa; antes da nota, '>' a acentua, '(' a toca
    baixo e '~' a liga na anterior, deslizando. O '|' fecha o compasso, e um que nao soma os 'passos' dele (doze,
    na valsa) e erro: e o engano mais facil de cometer escrevendo musica em texto.
    """
    saida, passo = [], 0
    for numero, compasso in enumerate(_compassos(texto), 1):
        comeco = passo
        for item in compasso.split():
            m = re.fullmatch(r'([>(~]*)(r|[A-G][#b]*-?\d):(\d+)', item)
            if not m:
                raise ValueError(f'compasso {numero}: nao se le {item!r}')
            marcas, nome, dur = m[1], m[2], int(m[3])
            if nome != 'r':
                forca = 1.0 if '>' in marcas else (0.6 if '(' in marcas else 0.85)
                saida.append((passo, dur, midi(nome) + tom, forca, '~' in marcas))
            passo += dur
        if passo - comeco != passos:
            raise ValueError(f'compasso {numero} soma {passo - comeco}: {compasso.strip()!r}')
    return saida


def _compassos(texto):
    return ' '.join(texto.split()).strip('| ').split('|')


# ---- Os acordes ----

# Em semitons acima da fundamental.
TIPOS = {
    '': (0, 4, 7), 'm': (0, 3, 7), '7': (0, 4, 7, 10), 'm7': (0, 3, 7, 10), 'maj7': (0, 4, 7, 11),
    '9': (0, 4, 10, 14), 'm9': (0, 3, 10, 14), 'maj9': (0, 4, 11, 14), 'add9': (0, 4, 7, 14),
    'madd9': (0, 3, 7, 14), '6': (0, 4, 7, 9), 'm6': (0, 3, 7, 9), '69': (0, 4, 9, 14), 'sus4': (0, 5, 7),
    'sus2': (0, 2, 7), '7sus4': (0, 5, 7, 10), '9sus4': (0, 5, 10, 14), 'dim': (0, 3, 6),
    'dim7': (0, 3, 6, 9), 'm7b5': (0, 3, 6, 10), '5': (0, 7), 'aug': (0, 4, 8), '7b9': (0, 4, 10, 13),
}


class Acorde:
    """'Am7', 'D/F#': as notas dele, sem oitava, e o baixo."""

    def __init__(self, nome, tom=0):
        m = re.fullmatch(r'([A-G][#b]?)([^/]*)(?:/([A-G][#b]?))?', nome)
        if not m or m[2] not in TIPOS:
            raise ValueError(f'acorde que nao se le: {nome!r}')
        self.nome = nome
        self.raiz = (midi(m[1] + '4') + tom) % 12
        self.classes = [(self.raiz + i) % 12 for i in TIPOS[m[2]]]
        self.baixo = (midi(m[3] + '4') + tom) % 12 if m[3] else self.raiz

    def grave(self, chao):
        """A nota do baixo, a primeira do 'chao' para cima."""
        return chao + (self.baixo - chao) % 12

    def quinta(self):
        """A quinta (a diminuta, no diminuto), em semitons acima do baixo; a oitava, se o acorde nao a tem."""
        return next((p for p in (7, 6, 8) if (self.baixo + p) % 12 in self.classes), 12)

    def do_chao(self, chao, quantas):
        """As primeiras 'quantas' notas do acorde do 'chao' para cima."""
        return [n for n in range(chao, chao + 72) if n % 12 in self.classes][:quantas]


def cifra(texto, tom=0, passos=PASSOS):
    """
    [(passo, duracao, Acorde)]: os nomes de um compasso o dividem por igual, e um repetido segura o mesmo acorde:
    "C C C F/A" sao tres tempos de do e um de fa. '-' e um tempo sem acorde nenhum, em que tudo o que sai deles se
    cala. 'passos': os de cada compasso, doze na valsa.
    """
    saida, passo = [], 0
    for compasso in _compassos(texto):
        nomes = compasso.split()
        cada, antes = passos // len(nomes), None
        for nome in nomes:
            if nome == '-':
                pass
            elif nome == antes:
                comeco, dur, acorde = saida.pop()
                saida.append((comeco, dur + cada, acorde))
            else:
                saida.append((passo, cada, Acorde(nome, tom)))
            passo, antes = passo + cada, nome
    return saida


def trechos(acordes, de, ate):
    """So os acordes dos compassos de 'de' a 'ate' (este de fora), no lugar deles."""
    return [(passo, dur, a) for passo, dur, a in acordes if de * PASSOS <= passo < ate * PASSOS]


def a_partir(acordes, compasso):
    """Os acordes de um compasso em diante, contados do zero de novo."""
    return [(passo - compasso * PASSOS, dur, a) for passo, dur, a in acordes if passo >= compasso * PASSOS]


# ---- O que sai dos acordes ----

def _toques(acordes, desenho):
    """
    (passo, duracao, acorde, letra) de cada toque do 'desenho', que se repete do comeco ao fim. '.' e
    silencio e '-' segura o toque anterior, que tambem acaba quando o acorde muda.
    """
    desenho = desenho.replace(' ', '')
    for inicio, dur, acorde in acordes:
        passo = inicio
        while passo < inicio + dur:
            letra = desenho[passo % len(desenho)]
            fim = passo + 1
            while fim < inicio + dur and desenho[fim % len(desenho)] == '-':
                fim += 1
            if letra not in '.-':
                yield passo, fim - passo, acorde, letra
            elif letra == '-' and passo == inicio:
                # O acorde mudou no meio de um toque longo: o novo entra segurando.
                yield passo, fim - passo, acorde, 'x'
            passo = fim


def baixo(acordes, desenho, chao):
    """
    A linha do baixo: no 'desenho', 'x' e a nota do baixo, 'X' ela acentuada, 'o' a oitava, '5' a quinta e 'n'
    a passagem, meio tom abaixo do baixo do acorde seguinte.
    """
    depois = {id(a): b for (_, _, a), (_, _, b) in zip(acordes, acordes[1:])}
    linha = []
    for passo, dur, a, letra in _toques(acordes, desenho):
        nota = a.grave(chao)
        if letra == 'n':
            nota = depois.get(id(a), a).grave(chao) - 1
        elif letra in 'o5':
            nota += 12 if letra == 'o' else a.quinta()
        linha.append((passo, dur, nota, 1.0 if letra == 'X' else 0.85, False))
    return linha


def raizes(acordes, desenho, chao, firmes=True):
    """
    A fundamental dos acordes, no ritmo do 'desenho', para a guitarra, que poe a quinta justa por conta
    propria. Com 'firmes', so a dos que a tem; sem, so a dos outros, os diminutos.
    """
    return [(passo, dur, chao + (a.raiz - chao) % 12, 1.0 if letra == 'X' else 0.85, False)
            for passo, dur, a, letra in _toques(acordes, desenho)
            if ((a.raiz + 7) % 12 in a.classes or len(a.classes) == 2) == firmes]


def arpejo(acordes, desenho, chao, cada=1):
    """O arpejo: cada digito do 'desenho' e uma nota do acorde, contada do 'chao' para cima, e dura 'cada'."""
    linha = []
    desenho = desenho.replace(' ', '')
    for inicio, dur, acorde in acordes:
        escada = acorde.do_chao(chao, 10)
        for passo in range(inicio, inicio + dur, cada):
            casa = desenho[(passo // cada) % len(desenho)]
            if casa != '.':
                linha.append((passo, cada, escada[int(casa)], 0.95 if passo % 4 == 0 else 0.75, False))
    return linha


def base(acordes, chao, quantas, desenho='x---------------'):
    """Os acordes em bloco, no ritmo do 'desenho': 'X' acentua."""
    return [(passo, dur, nota, 1.0 if letra == 'X' else 0.85, False)
            for passo, dur, acorde, letra in _toques(acordes, desenho)
            for nota in acorde.do_chao(chao, quantas)]


def segunda_voz(linha, acordes, perto=3, longe=9):
    """A segunda voz de um solo: a nota do acorde logo abaixo de cada nota dele, a uma terca ou mais."""
    saida = []
    for passo, dur, altura, forca, liga in linha:
        classes = next((a.classes for inicio, d, a in acordes if inicio <= passo < inicio + d), ())
        abaixo = [altura - i for i in range(perto, longe + 1) if (altura - i) % 12 in classes]
        if abaixo:
            saida.append((passo, dur, abaixo[0], forca, liga))
    return saida


def alargar(linha, vezes):
    """A mesma linha, 'vezes' mais lenta."""
    return [(passo * vezes, dur * vezes, altura, forca, liga) for passo, dur, altura, forca, liga in linha]


def trecho(linha, de, ate):
    """Os compassos de 'de' a 'ate' (este de fora) de uma linha, contados do zero de novo."""
    a, b = de * PASSOS, ate * PASSOS
    return [(passo - a, min(dur, b - passo), altura, forca, liga)
            for passo, dur, altura, forca, liga in linha if a <= passo < b]
