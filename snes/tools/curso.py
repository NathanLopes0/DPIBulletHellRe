"""A grade do curso (Assets/materias.json), como a versao SNES a mostra.

Usado por gfx.py (as ligacoes entre as colunas, desenhadas no BG2) e por data.py (a tabela das
materias para o C). A posicao de cada losango: 'k' e a coluna de texto (o rotulo de 3 letras fica
nas colunas k..k+2) e 'r' a linha do topo do losango, em tiles de 8 px. O losango (32x16) fica com
o canto em (8k - 4, 8r); o rotulo, na linha r + 2.
"""

# (codigo, rotulo, nome completo, professor, coluna da grade, chefe jogavel ou None, abre com)
MATERIAS = [
    ('INF110', '110', 'Programação 1', 'André', 0, 'andre', 'sempre aberta'),
    ('INF213', '213', 'Estruturas de Dados', 'Salles', 1, None, 'abre com INF 110'),
    ('INF250', '250', 'Organização de Computadores', 'Ricardo', 2, None, 'abre com INF 213'),
    ('INF220', '220', 'Banco de Dados', 'Thiago', 2, None, 'abre com INF 213'),
    ('INF340', '340', 'Linguagens de Programação', 'Luizinho', 2, None, 'abre com INF 213'),
    ('INF331', '331', 'Linguagens Formais e Autômatos', 'Vladimir', 2, None, 'abre com INF 213'),
    ('INF332', '332', 'Projeto e Análise de Algoritmos', 'Arroyo', 2, None, 'abre com INF 213'),
    ('INF420', '420', 'Inteligência Artificial', 'Júlio', 3, None, '2 aprovações na coluna 2'),
    ('INF221', '221', 'Engenharia de Software', 'Maria Lúcia', 3, None, '2 aprovações na coluna 2'),
    ('INF321', '321', 'Programação Web', 'Lucas', 3, 'lucas', '2 aprovações na coluna 2'),
    ('INF310', '310', 'Prog. Concorrente e Distribuída', 'Vitor', 3, None, '2 aprovações na coluna 2'),
    ('INF451', '451', 'Sistemas Operacionais', 'Goulart', 3, None, '2 aprovações na coluna 2'),
    ('TCC', 'TCC', 'Trabalho de Conclusão de Curso', 'Hugo', 4, None, '2 aprovações na coluna 3'),
    ('INF425', '425', 'Ciência de Dados', 'Daniel', 5, None, 'optativa: menções e 25 h'),
    ('INF429', '429', 'Visão Computacional', 'Michel', 6, None, 'optativa: menções e 20 h'),
    ('INF491', '491', 'Bioinformática', 'Sabrina', 7, None, 'optativa: menções e 22 h'),
]

CHEFES = {'lucas': 0, 'andre': 1}

# as colunas da primeira pagina (obrigatorias) e da segunda (optativas)
COL_K = {0: 2, 1: 8, 2: 14, 3: 20, 4: 26, 5: 8, 6: 14, 7: 20}
ROWS_5 = [5, 9, 13, 17, 21]


def layout():
    """[(indice, pagina, k, r)] na ordem de MATERIAS."""
    por_coluna = {}
    for i, m in enumerate(MATERIAS):
        por_coluna.setdefault(m[4], []).append(i)
    out = [None] * len(MATERIAS)
    for col, idxs in por_coluna.items():
        page = 0 if col <= 4 else 1
        rows = ROWS_5[:len(idxs)] if len(idxs) > 1 else [13]
        if len(idxs) not in (1, 5):
            off = (5 - len(idxs)) * 2
            rows = [r + off for r in ROWS_5[:len(idxs)]]
        for j, i in enumerate(idxs):
            out[i] = (i, page, COL_K[col], rows[j])
    return out


def centro(k, r):
    """O centro do losango, em pixels."""
    return 8 * k + 12, 8 * r + 8
