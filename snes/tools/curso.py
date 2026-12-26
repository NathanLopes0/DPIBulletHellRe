"""A grade do curso (Assets/materias.json), como a versao SNES a mostra.

Usado por gfx.py (as ligacoes entre as colunas, desenhadas no BG2) e por data.py (a tabela das
materias para o C). A posicao de cada losango: 'k' e a coluna de texto (o rotulo de 3 letras fica
nas colunas k..k+2) e 'r' a linha do topo do losango, em tiles de 8 px. O losango (32x16) fica com
o canto em (8k - 4, 8r); o rotulo, na linha r + 2.
"""
import json
import os
import re

# (codigo, rotulo, nome completo, professor, coluna da grade, chefe, abre com)
# A ordem e a do save (SRAM) e nao muda; materia nova entra no fim.
MATERIAS = [
    ('INF110', '110', 'Programação 1', 'André', 0, 'andre', 'sempre aberta'),
    ('INF213', '213', 'Estruturas de Dados', 'Salles', 1, 'salles', 'abre com INF 110'),
    ('INF250', '250', 'Organização de Computadores', 'Ricardo', 2, 'ricardo', 'abre com INF 213'),
    ('INF220', '220', 'Banco de Dados', 'Thiago', 2, 'thiago', 'abre com INF 213'),
    ('INF340', '340', 'Linguagens de Programação', 'Luizinho', 2, 'luizinho', 'abre com INF 213'),
    ('INF331', '331', 'Linguagens Formais e Autômatos', 'Vladimir', 2, 'vladimir', 'abre com INF 213'),
    ('INF332', '332', 'Projeto e Análise de Algoritmos', 'Arroyo', 2, 'arroyo', 'abre com INF 213'),
    ('INF420', '420', 'Inteligência Artificial', 'Júlio', 3, 'julio', '2 aprovações na coluna 2'),
    ('INF221', '221', 'Engenharia de Software', 'Maria Lúcia', 3, 'marialucia', '2 aprovações na coluna 2'),
    ('INF321', '321', 'Programação Web', 'Lucas', 3, 'lucas', '2 aprovações na coluna 2'),
    ('INF310', '310', 'Prog. Concorrente e Distribuída', 'Vitor', 3, 'vitor', '2 aprovações na coluna 2'),
    ('INF451', '451', 'Sistemas Operacionais', 'Goulart', 3, 'goulart', '2 aprovações na coluna 2'),
    ('TCC', 'TCC', 'Trabalho de Conclusão de Curso', 'Hugo', 4, 'hugo', '2 aprovações na coluna 3'),
    ('INF425', '425', 'Ciência de Dados', 'Daniel', 5, 'daniel', 'optativa: pede menções'),
    ('INF429', '429', 'Visão Computacional', 'Michel', 6, 'michel', 'optativa: pede menções'),
    ('INF491', '491', 'Bioinformática', 'Sabrina', 7, 'sabrina', 'optativa: pede menções'),
    ('INF216', '216', 'Projeto e Impl. de Jogos', 'Lucas Ferreira', 9, 'ferreira', 'a optativa secreta'),
    ('INF281', '281', 'Pesquisa Operacional 2', 'Mauro', 8, 'mauro', 'optativa: pede menções'),
    # o tutorial: fica no menu do titulo, fora da grade e fora das contas
    ('INF191', '191', 'Introdução à Computação', 'Silva', 255, 'generico', 'no menu'),
]

# as colunas da primeira pagina (obrigatorias) e da segunda (optativas)
COL_K = {0: 2, 1: 8, 2: 14, 3: 20, 4: 26, 5: 5, 6: 11, 7: 17, 8: 23, 9: 14}
ROWS_5 = [5, 9, 13, 17, 21]
NA_GRADE = 18                  # as que contam; depois delas, so o tutorial


def layout():
    """[(indice, pagina, k, r)] na ordem de MATERIAS; o tutorial fica na pagina 255."""
    por_coluna = {}
    for i, m in enumerate(MATERIAS):
        por_coluna.setdefault(m[4], []).append(i)
    out = [None] * len(MATERIAS)
    for col, idxs in por_coluna.items():
        page = 255 if col == 255 else 0 if col <= 4 else 1
        # na segunda pagina, a secreta fica separada, embaixo das outras
        rows = ROWS_5[:len(idxs)] if len(idxs) > 1 else [18] if col == 9 else [9] if page == 1 else [13]
        for j, i in enumerate(idxs):
            out[i] = (i, page, COL_K.get(col, 0), rows[j])
    return out


def centro(k, r):
    """O centro do losango, em pixels."""
    return 8 * k + 12, 8 * r + 8


# ---- as mencoes, na ordem dos bits (Source/Aluno/Mencoes.h): letra, chave de materias.json, nome
MENCOES = [('B', 'bronze', 'aprovação'), ('P', 'prata', 'nota 80'), ('O', 'ouro', 'nota 90'),
           ('100', 'notaCheia', 'nota cheia'), ('D', 'dificil', 'no Difícil'), ('2', 'dupla', 'em dupla'),
           ('T', 'orientador', 'orientou um TCC'), ('Q', 'pacifista', 'quietinhe da turma'),
           ('I', 'intocavel', 'intocável'), ('A', 'mira', 'prestando atenção'), ('F', 'dePerto', 'sentar na frente')]


def regras(assets):
    """As regras de desbloqueio de Assets/materias.json: [(tipo, a, b, [(mencao, quantas)] * 4)].
    tipo 0: sempre; 1: aprovado na materia a; 2: b aprovacoes na coluna a."""
    texto = open(os.path.join(assets, 'materias.json'), encoding='utf-8').read()
    dados = {m['codigo']: m for m in json.loads(re.sub(r'^\s*//.*$', '', texto, flags=re.M))['materias']}
    ordem = [m[0] for m in MATERIAS]
    chaves = [m[1] for m in MENCOES]
    out = []
    for cod in ordem:
        d = dados[cod]['desbloqueio']
        if d['tipo'] == 'aprovadoEm':
            assert len(d['materias']) == 1
            r = (1, ordem.index(d['materias'][0]), 1)
        elif d['tipo'] == 'aprovadasNaColuna':
            # "colunaDe": a coluna em que aquela materia esta
            r = (2, MATERIAS[ordem.index(d['colunaDe'])][4], d['quantas'])
        else:
            assert d['tipo'] == 'sempre', d
            r = (0, 0, 0)
        req = [(chaves.index(q['mencao']), q['quantas']) for q in d.get('requisitos', [])]
        assert len(req) <= 4
        out.append(r + ((req + [(255, 0)] * 4)[:4],))
    return out
