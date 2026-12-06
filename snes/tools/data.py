"""Tabelas (seno, arco-tangente) e os textos do jogo, ja na codificacao da fonte."""
import math
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
from font import encode, CODE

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
    h.write('#endif\n')
print('ok')
