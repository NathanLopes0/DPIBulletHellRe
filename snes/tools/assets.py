"""Gera assets.s (cada grafico num banco, e as tabelas de endereco, banco e tamanho) e assets.h (os
AS_*). Os bancos sao enchidos na ordem da lista: cada arquivo vai para o primeiro em que cabe."""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import chefes

OUT = sys.argv[1]
BANCOS = [4] + list(range(6, 16)) + [3]    # o 5 e do som; de 0 a 3 e de 16 a 31, o codigo, e o 3 tem uma sobra
LISTA = [  # (nome, arquivo)
    ('corredor', 'corredor.bin'), ('corredor_map', 'corredor_map.bin'),
    ('logo', 'logo.bin'), ('logo_map', 'logo_map.bin'), ('font', 'font.bin'),
    ('obj_grade', 'obj_grade.bin'), ('cg_title', 'cgram_title.bin'), ('cg_grade', 'cgram_grade.bin'),
    ('div', 'div.bin'), ('vetor', 'vetor.bin'), ('vetor_map', 'vetor_map.bin'),
    ('grade_lin', 'grade_linhas.bin'), ('grade_lin_map', 'grade_linhas_map.bin'), ('kit', 'kit.bin'), ('alunos', 'alunos0.bin'), ('capelos', 'alunos1.bin'),
]
NCOMUNS = len(LISTA)
for c in chefes.CHEFES:                    # quatro por chefe, na ordem do boss_id
    LISTA += [(f'obj_{c[0]}', f'obj_{c[0]}.bin'), (f'cg_{c[0]}', f'cgram_{c[0]}.bin'),
              (f'ed_{c[0]}', f'editor_{c[0]}.bin'), (f'ed_{c[0]}_map', f'editor_{c[0]}_map.bin')]
livre = {b: 32768 for b in BANCOS}
livre[3] = 10240                           # a sobra: o resto e das constantes das telas
livre[15] -= os.path.getsize(os.path.join(OUT, 'musica.bin'))   # as musicas moram no fim do ultimo
with open(os.path.join(OUT, 'assets.s'), 'w') as f, open(os.path.join(OUT, 'assets.h'), 'w') as h:
    f.write('; gerado por tools/assets.py\n.export asset_addr, asset_bank, asset_size\n')
    h.write('/* gerado por tools/assets.py */\n#ifndef ASSETS_H\n#define ASSETS_H\n')
    onde = {}
    for i, (name, fn) in enumerate(LISTA):
        size = os.path.getsize(os.path.join(OUT, fn))
        b = next((b for b in BANCOS if livre[b] >= size), None)
        assert b is not None, f'nao cabe: {name}'
        livre[b] -= size
        onde[name] = b
        f.write(f'.segment "{"RODATA" if b == 3 else f"BANK{b:X}"}"\nA_{name}: .incbin "gen/{fn}"\n')
        if i < NCOMUNS:
            h.write(f'#define AS_{name.upper()} {i}\n')
    h.write(f'/* os do chefe b: AS_CHEFES + 4 * b, na ordem sprites, cores, fundo, mapa do fundo */\n'
            f'#define AS_CHEFES {NCOMUNS}\n#endif\n')
    f.write('.segment "SPCDATA"\n        .incbin "gen/spc.bin"\n.segment "MUSDATA"\n        .incbin "gen/musica.bin"\n')
    f.write('.segment "RODATA"\nasset_addr:\n')
    for name, _ in LISTA:
        f.write(f'  .word .loword(A_{name})\n')
    f.write('asset_bank:\n')
    for name, _ in LISTA:
        f.write(f'  .byte ${0x80 + onde[name]:02X}\n')
    f.write('asset_size:\n')
    for name, fn in LISTA:
        f.write(f'  .word {os.path.getsize(os.path.join(OUT, fn))}\n')
print('graficos:', ', '.join(f'banco {b}: {(10240 if b == 3 else 32768) - n}' for b, n in livre.items()))
