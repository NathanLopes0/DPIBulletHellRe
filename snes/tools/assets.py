"""Gera assets.s: cada grafico num banco, e as tabelas (endereco, banco, tamanho) na ordem dos
AS_* de snes.h."""
import os
import sys

OUT = sys.argv[1]
LISTA = [  # (nome, arquivo, segmento) - na ordem dos AS_*
    ('corredor', 'corredor.bin', 'BANK4'),
    ('corredor_map', 'corredor_map.bin', 'BANK6'),
    ('logo', 'logo.bin', 'BANK6'),
    ('logo_map', 'logo_map.bin', 'BANK6'),
    ('font', 'font.bin', 'BANK6'),
    ('obj_lucas', 'obj_lucas.bin', 'BANK6'),
    ('obj_andre', 'obj_andre.bin', 'BANK7'),
    ('obj_grade', 'obj_grade.bin', 'BANK7'),
    ('cg_title', 'cgram_title.bin', 'BANK6'),
    ('cg_lucas', 'cgram_lucas.bin', 'BANK6'),
    ('cg_andre', 'cgram_andre.bin', 'BANK6'),
    ('cg_grade', 'cgram_grade.bin', 'BANK6'),
    ('ed_lucas', 'editor_lucas.bin', 'BANK7'),
    ('ed_lucas_map', 'editor_lucas_map.bin', 'BANK7'),
    ('ed_andre', 'editor_andre.bin', 'BANK7'),
    ('ed_andre_map', 'editor_andre_map.bin', 'BANK7'),
    ('div', 'div.bin', 'BANK8'),
    ('vetor', 'vetor.bin', 'BANK8'),
    ('vetor_map', 'vetor_map.bin', 'BANK8'),
    ('grade_lin', 'grade_linhas.bin', 'BANK8'),
    ('grade_lin_map', 'grade_linhas_map.bin', 'BANK8'),
]
tot = {}
with open(os.path.join(OUT, 'assets.s'), 'w') as f:
    f.write('; gerado por tools/assets.py\n.export asset_addr, asset_bank, asset_size\n')
    for name, fn, seg in LISTA:
        size = os.path.getsize(os.path.join(OUT, fn))
        tot[seg] = tot.get(seg, 0) + size
        f.write(f'.segment "{seg}"\nA_{name}: .incbin "gen/{fn}"\n')
    f.write('.segment "SPCDATA"\n        .incbin "gen/spc.bin"\n')
    f.write('.segment "RODATA"\nasset_addr:\n')
    for name, _, _ in LISTA:
        f.write(f'  .word .loword(A_{name})\n')
    f.write('asset_bank:\n')
    for name, _, _ in LISTA:
        f.write(f'  .byte ^A_{name}\n')
    f.write('asset_size:\n')
    for name, fn, _ in LISTA:
        f.write(f'  .word {os.path.getsize(os.path.join(OUT, fn))}\n')
for seg, n in sorted(tot.items()):
    print(f'{seg}: {n} bytes')
    assert n <= 32768, seg
