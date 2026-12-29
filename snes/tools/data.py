"""Tabelas (seno, arco-tangente) e os textos do jogo, ja na codificacao da fonte."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from font import encode, CODE
import curso
import chefes

OUT = sys.argv[1]
chefes_id = {c[0]: i for i, c in enumerate(chefes.CHEFES)}

# ---- tabelas
with open(os.path.join(OUT, 'tables.s'), 'w') as f:
    f.write('; gerado por tools/data.py\n.export costab, atantab, _costab, _curvatab\n.segment "CONSTC"\n')
    cos = [max(-127, min(127, round(127 * math.cos(2 * math.pi * i / 256)))) for i in range(256)]
    f.write('_costab:\ncostab:\n')
    for i in range(0, 256, 16):
        f.write('  .byte ' + ', '.join(str(v & 255) for v in cos[i:i + 16]) + '\n')
    at = [round(math.atan(r / 32) * 128 / math.pi) for r in range(33)]
    f.write('atantab:\n  .byte ' + ', '.join(map(str, at)) + ', 32, 32\n')
    # o quanto do ganho sobra acima de 60 (Nota::Ganho): ((110 - n) / 50) ^ 1.5, em 1/256
    cur = [round(256 * ((110 - (60 + i)) / 50) ** 1.5) for i in range(51)]
    f.write('_curvatab:\n  .byte ' + ', '.join(str(min(255, v)) for v in cur) + '\n')

# ---- textos
S = {
    'S_SUBTITULO': 'VERSÃO SUPER NINTENDO',
    'S_SOLO': 'MODO SOLO',
    'S_DUPLA': 'MODO DUPLA',
    'S_TUTORIAL': 'TUTORIAL',
    'S_SEMESTRE': 'MODO SEMESTRE',
    'S_SEM_FECHADO': 'Passe no TCC para abrir',
    'S_SEM_PROXIMA': 'próxima',
    'S_SEM_CONCLUIDO': 'SEMESTRE CONCLUÍDO!',
    'S_SEM_ACABOU': 'O SEMESTRE ACABOU',
    'S_CEM': 'NOTA 100!',
    'S_CEM_PERDIDO': 'o 100 saiu do alcance',
    'S_PERSONAGEM': 'PERSONAGEM',
    'S_COMO': 'COMO JOGAR',
    'S_MATERIA': 'INF 321 · PROGRAMAÇÃO WEB',
    'S_PROF': 'PROF. LUCAS',
    'S_RECORDE': 'MELHOR NOTA',
    'S_SOLO_C': 'SOLO',
    'S_DUPLA_C': 'DUPLA',
    'S_CONFIRMA': 'B CONFIRMA',
    'S_START2': 'JOGADOR 2: APERTE START',
    'S_CJ_1': 'NO LUGAR DE VIDAS HÁ A NOTA.',
    'S_CJ_2': 'DÚVIDA QUE ACERTA O PROFESSOR',
    'S_CJ_3': 'SOBE A NOTA; SER ATINGIDO',
    'S_CJ_4': 'A DERRUBA. PASSA COM 60.',
    'S_CJ_5': 'EM DUPLA A NOTA É UMA SÓ.',
    'S_CJ_B': 'B      LANÇAR DÚVIDAS',
    'S_CJ_D': '✚      MOVER',
    'S_CJ_L': 'L OU R FOCO (DEVAGAR)',
    'S_CJ_A': 'A      PONTO EXTRA',
    'S_CJ_Y': 'Y      SINAL (DUPLA)',
    'S_CJ_S': 'START  PAUSA',
    'S_CJ_V': 'B OU START VOLTA',
    'S_NOTA': 'NOTA',
    'S_F1': 'CSS',
    'S_F2': 'JAVASCRIPT',
    'S_F3': 'ELIXIR',
    'S_F4': 'PHOENIX',
    'S_F1B': 'AS REGRAS MUDAM A FORMA',
    'S_F2B': 'AS REGRAS MUDAM O COMPORTAMENTO',
    'S_F3B': 'É PERIGOSO IR SOZINHO!',
    'S_F4B': 'A FÊNIX RENASCE',
    'S_PROVA': 'PROVA',
    'S_LIMPA': 'FASE LIMPA!',
    'S_EXAME': 'EXAME FINAL!',
    'S_CHEIA': 'NOTA CHEIA!',
    'S_PAUSA': 'PAUSA',
    'S_PAUSA1': 'START CONTINUA',
    'S_PAUSA2': 'SELECT SAI DA PROVA',
    'S_APROVADO': 'APROVADE!',
    'S_APROVADA': 'DUPLA APROVADA!',
    'S_REPROVADO': 'REPROVADE',
    'S_REPROVADA': 'DUPLA REPROVADA',
    'S_NOTA_FINAL': 'NOTA FINAL',
    'S_RESPONDIDAS': 'DÚVIDAS RESPONDIDAS',
    'S_SOFRIDOS': 'ACERTOS SOFRIDOS',
    'S_COBERTURAS': 'COBERTURAS',
    'S_PONTOS': 'PONTOS EXTRAS GASTOS',
    'S_NOVO': 'NOVO RECORDE!',
    'S_VOLTA': 'START VOLTA AO MENU',
    'S_SINCRONIA': 'SINCRONIA!',
    'S_GRADE': 'GRADE DO CURSO',
    'S_OPTATIVAS': 'OPTATIVAS',
    'S_APROVADAS': 'Aprovadas:',
    'S_DE': 'de',
    'S_GRADE_DICA': 'L/R nível · X boletim',
    'S_NORMAL': 'NORMAL',
    'S_DIFICIL': 'DIFÍCIL',
    'S_ABRE': 'Trancada:',
    'S_SECRETA': 'MATÉRIA SECRETA DESBLOQUEADA!',
    'S_ABRIU': 'ABRIU:',
    'S_ATALHO': 'CÓDIGO SECRETO!',
    'S_BOLETIM': 'BOLETIM',
    'S_CR': 'CR',
    'S_MENCOES': 'Menções',
    'S_BOL_DICA': 'cima e baixo · Y volta',
    'S_MENCAO_NOVA': 'MENÇÃO NOVA:',
    'S_EXTRA_TCC': 'X       PODER (TCC)',
    'S_ORIENTADOR': 'QUEM VAI ORIENTAR?',
    'S_ORI_DICA': 'B escolhe · na prova, X usa',
    'S_JOGADOR1': 'JOGADOR 1',
    'S_JOGADOR2': 'JOGADOR 2',
    'S_P_DICA1': 'direcional escolhe',
    'S_P_DICA2': 'L/R troca o jogador · B volta',
    'S_TUT_FIM': 'BOA PROVA!',
    'S_VOLTA_OBRIG': '◀ OBRIGATÓRIAS',
    'S_PROF_': 'Prof.',
    'S_MELHOR_SOLO': 'Solo',
    'S_MELHOR_DUPLA': 'Dupla',
    'S_SEM_NOTA': '--',
}
S['S_CJ_D'] = 'DIRECIONAL  MOVER'
S['S_CJ_B'] = 'B           LANÇAR DÚVIDAS'
S['S_CJ_L'] = 'L OU R      FOCO (DEVAGAR)'
S['S_CJ_A'] = 'A           PONTO EXTRA'
S['S_CJ_Y'] = 'Y           SINAL (DUPLA)'
S['S_CJ_S'] = 'START       PAUSA'

with open(os.path.join(OUT, 'strings.c'), 'w') as f, open(os.path.join(OUT, 'strings.h'), 'w') as h:
    f.write('/* gerado por tools/data.py */\n')
    h.write('/* gerado por tools/data.py */\n#ifndef STRINGS_H\n#define STRINGS_H\n')
    for k, v in S.items():
        b = encode(v)
        assert len(b) <= 32, (k, v)
        f.write(f'const char {k}[] = {{{", ".join(str(x) for x in b)}, 0}}; /* {v} */\n')
        h.write(f'extern const char {k}[];\n#define {k}_LEN {len(b)}\n')
    for name, ch in (('CH_TRI_R', '▶'), ('CH_TRI_L', '◀'), ('CH_STAR', '★'), ('CH_HEART', '♥'), ('CH_DOT', '·')):
        h.write(f'#define {name} {CODE[ch]}\n')
    lay = curso.layout()
    n = len(curso.MATERIAS)
    h.write(f'#define NMATERIAS {n}\n#define NA_GRADE {curso.NA_GRADE}\n#define MAT_TUTORIAL {curso.NA_GRADE}\n'
            f'#define COL_ULTIMA {max(m[4] for m in curso.MATERIAS if m[4] != 255)}\n'
            '#define MAT_SECRETA 16\n#define MAT_213 1\n#define MAT_TCC 12\n')
    assert curso.MATERIAS[16][0] == 'INF216' and curso.MATERIAS[1][0] == 'INF213' and curso.MATERIAS[12][0] == 'TCC'
    h.write('extern const char* const mat_rotulo[]; extern const char* const mat_nome[];\n')
    h.write('extern const char* const mat_prof[]; extern const char* const mat_abre[];\n')
    h.write('extern const char* const mat_codigo[];\n')
    h.write('extern const unsigned char mat_coluna[], mat_pagina[], mat_k[], mat_r[], mat_chefe[];\n')
    for i, m in enumerate(curso.MATERIAS):
        for j, (tag, txt) in enumerate((('R', m[1]), ('N', m[2]), ('P', m[3]), ('A', m[6]), ('C', m[0][:3] + ' ' + m[0][3:] if m[0] != 'TCC' else 'TCC'))):
            b = encode(txt)
            assert len(b) <= 31, txt
            f.write(f'static const char M{tag}{i}[] = {{{", ".join(str(x) for x in b)}, 0}}; /* {txt} */\n')
    for tag, name in (('R', 'mat_rotulo'), ('N', 'mat_nome'), ('P', 'mat_prof'), ('A', 'mat_abre'), ('C', 'mat_codigo')):
        f.write(f'const char* const {name}[] = {{' + ', '.join(f'M{tag}{i}' for i in range(n)) + '};\n')
    f.write('const unsigned char mat_coluna[] = {' + ', '.join(str(m[4]) for m in curso.MATERIAS) + '};\n')
    f.write('const unsigned char mat_pagina[] = {' + ', '.join(str(l[1]) for l in lay) + '};\n')
    f.write('const unsigned char mat_k[] = {' + ', '.join(str(l[2]) for l in lay) + '};\n')
    f.write('const unsigned char mat_r[] = {' + ', '.join(str(l[3]) for l in lay) + '};\n')
    f.write('const unsigned char mat_chefe[] = {' + ', '.join(str(chefes_id.get(m[5], 255)) for m in curso.MATERIAS) + '};\n')
    # o plano do Modo Semestre (semestre.json): as materias de cada grupo, da mais facil para a mais dificil,
    # e as oito etapas
    import json
    import re
    sem = json.loads(re.sub(r'^\s*//.*$', '', open(os.path.join(sys.argv[2], 'semestre.json'), encoding='utf-8').read(), flags=re.M))
    grupos = list(sem['grupos'])
    codigos = [m[0] for m in curso.MATERIAS]
    f.write('const unsigned char sem_grupo[][6] = {' + ', '.join(
        '{' + ', '.join(str(codigos.index(c)) for c in sem['grupos'][g]) + '}' for g in grupos) + '};\n')
    f.write('const unsigned char sem_quantas[] = {' + ', '.join(str(len(sem['grupos'][g])) for g in grupos) + '};\n')
    f.write('const unsigned char et_grupo[] = {' + ', '.join(str(grupos.index(e['grupo'])) for e in sem['etapas']) + '};\n')
    f.write('const unsigned char et_dificil[] = {' + ', '.join(str(int(e.get('nivel') == 'dificil')) for e in sem['etapas']) + '};\n')
    f.write('const unsigned char et_agravante[] = {' + ', '.join(str(e.get('agravante', 0)) for e in sem['etapas']) + '};\n')
    f.write('const unsigned char et_aperto[] = {' + ', '.join(str(e.get('aperto', 0)) for e in sem['etapas']) + '};\n')
    f.write('const unsigned char et_musica[] = {' + ', '.join(str(int('musica' in e)) for e in sem['etapas']) + '};\n')
    h.write(f'#define NGRUPOS {len(grupos)}\n#define NETAPAS {len(sem["etapas"])}\n'
            'extern const unsigned char sem_grupo[][6], sem_quantas[], et_grupo[], et_dificil[], et_agravante[], et_aperto[], et_musica[];\n')
    # as regras de desbloqueio e as mencoes
    reg = curso.regras(sys.argv[2])
    h.write('extern const unsigned char reg_tipo[], reg_a[], reg_b[], reg_mencao[][4], reg_quantas[][4];\n'
            'extern const char* const menc_letra[]; extern const char* const menc_nome[];\n#define NMENCOES 11\n')
    for i, m in enumerate(curso.MENCOES):
        h.write(f'#define ME_{m[1].upper()} {1 << i}\n')
        for tag, t in (('X', m[0]), ('Y', m[2])):
            f.write(f'static const char E{tag}{i}[] = {{{", ".join(str(x) for x in encode(t))}, 0}}; /* {t} */\n')
    f.write('const char* const menc_letra[] = {' + ', '.join(f'EX{i}' for i in range(11)) + '};\n')
    f.write('const char* const menc_nome[] = {' + ', '.join(f'EY{i}' for i in range(11)) + '};\n')
    for nome, k in (('reg_tipo', 0), ('reg_a', 1), ('reg_b', 2)):
        f.write(f'const unsigned char {nome}[] = {{' + ', '.join(str(r[k]) for r in reg) + '};\n')
    for nome, k in (('reg_mencao', 0), ('reg_quantas', 1)):
        f.write(f'const unsigned char {nome}[][4] = {{' + ', '.join('{' + ', '.join(str(q[k]) for q in r[3]) + '}' for r in reg) + '};\n')
    # a personagem: os cabelos e as cores de personagens.json, em tres tons (claro, sombra, contorno)
    txt = open(os.path.join(sys.argv[2], 'personagens.json'), encoding='utf-8').read()
    pers = json.loads(re.sub(r'^\s*//.*$', '', txt, flags=re.M))
    cats = {c['id']: c for c in pers['categorias']}
    def tom(rgb, v):
        c = [int(rgb[i:i + 2], 16) * v // 255 for i in (0, 2, 4)]
        r, g, b = [min(31, (x + 4) >> 3) for x in c]
        return r | (g << 5) | (b << 10)
    h.write('extern const char* const pc_nome[]; extern const unsigned int pc_cor[][3];\n')
    nomes, cores = [], []
    for cat in ('pele', 'cabelo', 'camisa', 'calca', 'sapato'):
        # a gravacao guarda o numero da cor: a ordem de antes fica, e as cores novas vao no fim. No cabelo,
        # o numero 12 ja era a cor que hoje se chama azul claro, e vem antes do azul.
        cs = cats[cat]['cores']
        fim = {'calca': ['laranja'], 'sapato': ['laranja']}.get(cat, []) + ['colorido']
        cs = sorted(cs, key=lambda c: fim.index(c['id']) + 1 if c['id'] in fim else 0)
        if cat == 'cabelo':
            i = [c['id'] for c in cs].index('azul')
            cs[i], cs[i + 1] = cs[i + 1], cs[i]
        h.write(f'#define PC_{cat.upper()} {len(nomes)}\n#define N_{cat.upper()} {len(cs)}\n')
        h.write(f'#define PADRAO_{cat.upper()} {[c["id"] for c in cs].index(cats[cat]["padrao"]["cor"])}\n')
        for c in cs:
            f.write(f'static const char PN{len(nomes)}[] = {{{", ".join(str(x) for x in encode(c["nome"]))}, 0}}; /* {c["nome"]} */\n')
            nomes.append(f'PN{len(nomes)}')
            f3 = c.get('faixas')                # o colorido: uma faixa por tom
            tons = [(f3[2], 255), (f3[0], 230), (f3[5], 170)] if f3 else [(c['rgb'], v) for v in (255, 185, 105)]
            cores.append('{' + ', '.join(str(tom(r, v)) for r, v in tons) + '}')
    f.write('const char* const pc_nome[] = {' + ', '.join(nomes) + '};\n')
    f.write('const unsigned int pc_cor[][3] = {' + ', '.join(cores) + '};\n')
    cab = cats['cabelo']['pecas']
    h.write(f'#define N_CORTES {len(cab)}\n#define PADRAO_CORTE {[c["id"] for c in cab].index("curto")}\n'
            f'#define CORTE_LONGO {[c["id"] for c in cab].index("longo")}\nextern const char* const corte_nome[];\n')
    for i, c in enumerate(cab):
        f.write(f'static const char CN{i}[] = {{{", ".join(str(x) for x in encode(c["nome"]))}, 0}}; /* {c["nome"]} */\n')
    f.write('const char* const corte_nome[] = {' + ', '.join(f'CN{i}' for i in range(len(cab))) + '};\n')

    # os nomes das fases: oito por chefe, na ordem de boss_id
    h.write('extern const char* const fase_nome[]; extern const char* const fase_sub[];\n')
    nomes, subs = [], []
    for i, c in enumerate(chefes.CHEFES):
        for j in range(8):
            if j < len(c[4]):
                for tag, txt in (('F', c[4][j][0]), ('G', c[4][j][1])):
                    b = encode(txt)
                    assert len(b) <= (16 if tag == 'F' else 31), txt
                    f.write(f'static const char {tag}{i}_{j}[] = {{{", ".join(str(x) for x in b)}, 0}}; /* {txt} */\n')
                nomes.append(f'F{i}_{j}')
                subs.append(f'G{i}_{j}')
            else:
                nomes.append('0')
                subs.append('0')
    h.write(f'#define FASE_FINAL {len(nomes)}\n')           # depois das de todos: a prova final do semestre
    for j, (a, b) in enumerate(chefes.FASE_FINAL):
        for tag, txt in (('F', a), ('G', b)):
            assert len(txt) <= (16 if tag == 'F' else 31), txt
            f.write(f'static const char {tag}F{j}[] = {{{", ".join(str(x) for x in encode(txt))}, 0}}; /* {txt} */\n')
        nomes.append(f'FF{j}')
        subs.append(f'GF{j}')
    f.write('const char* const fase_nome[] = {' + ', '.join(nomes) + '};\n')
    f.write('const char* const fase_sub[] = {' + ', '.join(subs) + '};\n')
    h.write('#endif\n')
print('ok')
