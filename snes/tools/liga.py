"""Gera o mapa de memoria (snes.cfg), as entradas de cada chefe (entradas.s) e chefes.h, a partir de
chefes.py.

LoROM + FastROM, 1 MB (32 bancos):
  $00           as telas e o laco da batalha (main.c)
  $01, $02, $10-$1F  um chefe por banco: o codigo e as constantes dele
  $03           as constantes das telas (o DB de main.c)
  $04, $06-$0F  os graficos;  $05  o som
O comeco ($8000-$A7FF) de todo banco de codigo, e do $03, e o codigo compartilhado, ligado so no banco
0 e copiado depois (bancos.py). As variaveis de cada chefe dividem o mesmo pedaco da RAM: so uma prova
roda de cada vez.
"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import chefes

OUT = sys.argv[1]
OVL = 0x1880                       # onde comecam as variaveis do chefe da vez
# no fim do banco de cada chefe, os quadros do professor (6 de 768 bytes; o generico nao se mexe)
QUADRO = 768
QUADROS = {'generico': 1, 'semestre': 0, 'fasefinal': 0}
TODOS = [c[:2] for c in chefes.CHEFES] + chefes.MORADORES
FIM = 0x1E00                       # dali em diante, a pilha do C

por_banco = {c[1]: c[0] for c in TODOS}
# dois chefes pequenos podem dividir um banco: o segundo tem lugar 1, com as entradas e os quadros dele
# logo depois e logo antes dos do primeiro
LUGAR = {}
for i, c in enumerate(TODOS):
    LUGAR[c[0]] = sum(1 for d in TODOS[:i] if d[1] == c[1])
ARTE, livre = {}, {}
for key, b in TODOS:
    livre[b] = ARTE[key] = livre.get(b, 0x10000) - QUADRO * QUADROS.get(key, 6)
mem, seg = [], []
for b in range(32):
    if b == 0:
        mem.append('SHR: start = $8000, size = $2800, type = ro, file = %O, fill = yes, fillval = $FF;')
        mem.append('HI0: start = $A800, size = $5800, type = ro, file = %O, fill = yes, fillval = $FF;')
    elif b == 3 or b in por_banco:
        n = 'DAT' if b == 3 else f'HI{b:X}'
        mem.append(f'LO{b:X}: start = $8000, size = $2800, type = ro, file = %O, fill = yes, fillval = $FF;')
        mem.append(f'{n}: start = $A800, size = $5800, type = ro, file = %O, fill = yes, fillval = $FF;')
    else:
        mem.append(f'ROM{b:X}: start = ${0x800000 + b * 0x10000 + 0x8000:06X}, size = $8000, type = ro, '
                   'file = %O, fill = yes, fillval = $FF;')
        if b == 5:
            seg.append('SPCDATA: load = ROM5, type = ro, define = yes;')
        else:
            seg.append(f'BANK{b:X}: load = ROM{b:X}, type = ro, optional = yes;')
        if b == 15:
            seg.append('MUSDATA: load = ROMF, type = ro, define = yes;')
for key, b in TODOS:
    k, l = key.upper(), LUGAR[key]
    mem.append(f'OVL{b:X}_{l}: start = ${OVL:04X}, size = ${FIM - OVL:04X}, type = rw;')
    # a ordem dentro do banco: as entradas, o codigo, as constantes e, no fim, os quadros (o lugar 1 antes)
    seg += [(b, 0, l, f'{k}ENTRA: load = HI{b:X}, type = ro, start = ${0xA800 + 24 * l:04X};'),
            (b, 1, l, f'{k}CODE: load = HI{b:X}, type = ro;'),
            (b, 2, l, f'{k}RO: load = HI{b:X}, type = ro, optional = yes;'),
            (b, 3, -l, f'{k}ARTE: load = HI{b:X}, type = ro, optional = yes, start = ${ARTE[key]:04X};'),
            (b, 4, l, f'{k}BSS: load = OVL{b:X}_{l}, type = bss, optional = yes;')]
seg = [t if isinstance(t, str) else t[3] for t in sorted(seg, key=lambda t: (0,) if isinstance(t, str) else t[:3])]
with open(os.path.join(OUT, 'snes.cfg'), 'w') as f:
    f.write(f"""# gerado por tools/liga.py
MEMORY {{
    ZP: start = $0000, size = $0100, type = rw, define = yes;
    RAM: start = $0200, size = ${OVL - 0x200:04X}, type = rw, define = yes;
    CSTACK: start = $1E00, size = $0200, type = rw, define = yes;
    {chr(10).join('    ' + m for m in mem).strip()}
}}
SEGMENTS {{
    ZEROPAGE: load = ZP, type = zp;
    DATA: load = DAT, run = RAM, type = rw, define = yes;
    BSS: load = RAM, type = bss, define = yes;
    STARTUP: load = SHR, type = ro;
    CODE: load = SHR, type = ro;
    CONSTC: load = SHR, type = ro;
    MAINCODE: load = HI0, type = ro;
    HEADER: load = HI0, type = ro, start = $FFC0;
    VECTORS: load = HI0, type = ro, start = $FFE0;
    RODATA: load = DAT, type = ro;
    ONCE: load = DAT, type = ro, optional = yes;
    {chr(10).join('    ' + m for m in seg).strip()}
}}
FEATURES {{
    CONDES: type = constructor, label = __CONSTRUCTOR_TABLE__, count = __CONSTRUCTOR_COUNT__, segment = ONCE;
    CONDES: type = destructor, label = __DESTRUCTOR_TABLE__, count = __DESTRUCTOR_COUNT__, segment = RODATA;
}}
""")

# as entradas: o comeco de cada banco de chefe e uma tabela de seis saltos de 4 bytes
ENTRADAS = ['begin', 'phase', 'update', 'draw', 'event', 'end']
with open(os.path.join(OUT, 'entradas.s'), 'w') as f:
    f.write('; gerado por tools/liga.py\n.p816\n.export _chefe_banco\n')
    for key, _ in TODOS:
        f.write(f'.segment "{key.upper()}ENTRA"\n')
        for e in ENTRADAS:
            f.write(f'        .import _{key}_{e}\n        jsr _{key}_{e}\n        rtl\n')
        if QUADROS.get(key, 6):
            f.write(f'.segment "{key.upper()}ARTE"\n        .incbin "gen/prof_{key}.bin", 0, {QUADRO * QUADROS.get(key, 6)}\n')
    f.write('.segment "RODATA"\n_chefe_banco: .byte ' + ', '.join(f'${0x80 + c[1]:02X}' for c in TODOS) + '\n')
    f.write('.export _chefe_entra, _chefe_arte\n_chefe_entra: .byte ' + ', '.join(str(24 * LUGAR[c[0]]) for c in TODOS)
            + '\n_chefe_arte: .word ' + ', '.join(f'${ARTE[c[0]]:04X}' for c in TODOS) + '\n')
with open(os.path.join(OUT, 'chefes.h'), 'w') as f:
    f.write('/* gerado por tools/liga.py */\n#ifndef CHEFES_H\n#define CHEFES_H\n')
    for i, (key, _) in enumerate(TODOS):
        f.write(f'#define CH_{key.upper()} {i}\n')
    for i, e in enumerate(ENTRADAS):
        f.write(f'#define EN_{e.upper()} {i * 4}\n')
    f.write(f'#define OVL_INICIO 0x{OVL:04X}\n#define OVL_TAM 0x{FIM - OVL:04X}\n'
            'extern const unsigned char chefe_banco[], chefe_entra[];\nextern const unsigned int chefe_arte[];\n#endif\n')
with open(os.path.join(OUT, 'bancos.txt'), 'w') as f:
    f.write(' '.join(str(b) for b in sorted([3] + list(por_banco))))
