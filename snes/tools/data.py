"""Tabelas (seno, arco-tangente) e os textos do jogo, ja na codificacao da fonte."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from font import encode, CODE
import curso

OUT = sys.argv[1]

# ---- tabelas
with open(os.path.join(OUT, 'tables.s'), 'w') as f:
    f.write('; gerado por tools/data.py\n.export costab, atantab, _costab, _curvatab\n.segment "RODATA"\n')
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
    'S_APROVADO': 'APROVADO!',
    'S_APROVADA': 'DUPLA APROVADA!',
    'S_REPROVADO': 'REPROVADO',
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
    'S_EM_BREVE': 'Em breve na versão SNES',
    'S_GRADE_DICA': 'B joga · Y volta',
    'S_MAIS': 'OPTATIVAS ▶',
    'S_VOLTA_OBRIG': '◀ OBRIGATÓRIAS',
    'S_PROF_': 'Prof.',
    'S_MELHOR_SOLO': 'Solo',
    'S_MELHOR_DUPLA': 'Dupla',
    'S_SEM_NOTA': '--',
    # o Lucas
    'S_L1': 'CSS', 'S_L1B': 'as regras mudam a forma',
    'S_L2': 'JAVASCRIPT', 'S_L2B': 'as regras mudam o comportamento',
    'S_L3': 'ELIXIR', 'S_L3B': 'é perigoso ir sozinho!',
    'S_L4': 'PHOENIX', 'S_L4B': 'a fênix renasce',
    'S_CHAVE': 'Você pegou a chave pequena!',
    'S_ELIXIR': 'Você bebeu o Elixir!',
    'S_BEBEU': 'O professor bebeu o Elixir!',
    'S_FENIX_CAIU': 'A fênix virou cinzas!',
    'S_CINZAS': 'As cinzas se apagaram!',
    'S_RENASCE': 'A fênix renasceu!',
    'S_BROADCAST': 'PubSub.broadcast',
    # o Andre
    'S_A1': 'CONDICIONAIS', 'S_A1B': 'if / else',
    'S_A2': 'LAÇOS', 'S_A2B': 'for / while',
    'S_A3': 'FUNÇÕES', 'S_A3B': 'chamada e retorno',
    'S_A4': 'MARATONA', 'S_A4B': 'a prova no BOCA',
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
    h.write(f'#define NMATERIAS {n}\n')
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
    f.write('const unsigned char mat_chefe[] = {' + ', '.join(str(curso.CHEFES.get(m[5], 255)) for m in curso.MATERIAS) + '};\n')
    h.write('#endif\n')
print('ok')
