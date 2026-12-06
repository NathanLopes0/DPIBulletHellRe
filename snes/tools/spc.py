"""Monta o programa do SPC700 (o processador de som) e converte os .wav do jogo para BRR.

Saida: build/gen/spc.bin = [endereco destino (2)] [tamanho (2)] [bytes...] carregados em $0200,
e build/gen/sfx.h com os ids para o C.

Protocolo com o 65816: escreve id em $2141, canal em $2142 e um contador novo em $2140; o SPC
devolve o contador em $2140 quando pegou o pedido.
"""
import os
import sys
import wave

import numpy as np

SND = sys.argv[1]       # Assets/Sounds
OUT = sys.argv[2]

ORG = 0x0200
DIR_PAGE = 0x06          # diretorio de amostras em $0600
SAMPLES_AT = 0x0700
RATE = 16000

SFX = [  # (nome no C, arquivo, volume)
    ('SFX_TIRO', 'plst00.wav', 0x28),
    ('SFX_DISPARO_A', 'tan00.wav', 0x30),
    ('SFX_DISPARO_B', 'tan01.wav', 0x30),
    ('SFX_DANO', 'branco.wav', 0x7f),
    ('SFX_PONTO_EXTRA', 'powerup.wav', 0x68),
    ('SFX_TOQUE', 'toque.wav', 0x60),
    ('SFX_SINAL', 'sinal.wav', 0x68),
    ('SFX_EXPLICOU', 'explicou.wav', 0x68),
    ('SFX_APROVADO', 'destrancou.wav', 0x7f),
    ('SFX_REPROVADO', 'cadeado.wav', 0x7f),
    ('SFX_PECA', 'peca.wav', 0x50),
]


# ---------------------------------------------------------------- a musica (original, la menor)
ROWTICKS = 13            # linhas de 130 ms: colcheias a ~115 bpm
NOTES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
# indice 1 = C2 ... ; instrumentos de 32 amostras por ciclo: P = f * 4,096
PITCH = [0] + [min(0x3FFF, round(4.096 * 440 * 2 ** ((n - 45) / 12))) for n in range(24, 24 + 60)]

def nidx(name):
    if name in ('-', ''):
        return 0
    if name == '.':
        return 0xFE
    note, octv = name[:-1], int(name[-1])
    return 1 + (octv - 2) * 12 + NOTES.index(note)

MELODIA = """
A4 C5 E5 -  D5 C5 B4 C5 | A4 -  F4 A4 C5 -  A4 -  | G4 C5 E5 -  G5 -  E5 C5 | D5 -  B4 -  G4 -  .  .
A4 C5 E5 -  A5 -  G5 E5 | F5 -  E5 D5 C5 -  A4 -  | B4 D5 G5 -  F5 E5 D5 B4 | E5 -  G#4 - B4 -  E5 .
"""
BAIXO = """
A2 -  A3 A2 -  A2 A3 -  | F2 -  F3 F2 -  F2 F3 -  | C3 -  C4 C3 -  C3 C4 -  | G2 -  G3 G2 -  G2 G3 -
A2 -  A3 A2 -  A2 A3 -  | F2 -  F3 F2 -  F2 F3 -  | G2 -  G3 G2 -  G2 G3 -  | E2 -  E3 E2 -  E2 G#2 B2
"""
HARMONIA = """
A3 C4 E4 C4 A3 C4 E4 C4 | F3 A3 C4 A3 F3 A3 C4 A3 | C4 E4 G4 E4 C4 E4 G4 E4 | G3 B3 D4 B3 G3 B3 D4 B3
A3 C4 E4 C4 A3 C4 E4 C4 | F3 A3 C4 A3 F3 A3 C4 A3 | G3 B3 D4 B3 G3 B3 D4 B3 | E3 G#3 B3 G#3 E3 G#3 B3 E4
"""

def track(txt):
    return [nidx(t) for t in txt.replace('|', ' ').split()]

_m, _b, _h = track(MELODIA), track(BAIXO), track(HARMONIA)
assert len(_m) == len(_b) == len(_h) == 64, (len(_m), len(_b), len(_h))
SONG = []
for i in range(64):
    SONG += [_m[i], _b[i], _h[i]]
SONG.append(0xFF)


# ---------------------------------------------------------------- mini assembler SPC700
class Asm:
    def __init__(self, org):
        self.org = org
        self.code = []      # itens: int ou ('rel', label) ou ('abs', label, off)
        self.labels = {}

    def here(self):
        n = 0
        for c in self.code:
            n += 2 if isinstance(c, tuple) and c[0] == 'abs' else 1
        return self.org + n

    def blob(self, data):
        self.code.extend(data)

    def L(self, name):
        self.labels[name] = self.here()

    def b(self, *xs):
        self.code.extend(xs)

    def rel(self, op, label):
        self.code.append(op)
        self.code.append(('rel', label))

    def abs(self, op, label, off=0):
        self.code.append(op)
        self.code.append(('abs', label, off))

    def build(self):
        out = bytearray()
        for c in self.code:
            if isinstance(c, int):
                out.append(c & 0xff)
            elif c[0] in ('LO', 'HI'):
                v = self.labels[c[1]]
                out.append(v & 0xff if c[0] == 'LO' else v >> 8)
            elif c[0] == 'rel':
                pc_after = self.org + len(out) + 1
                d = self.labels[c[1]] - pc_after
                assert -128 <= d <= 127, c
                out.append(d & 0xff)
            else:
                v = self.labels[c[1]] + c[2]
                out += bytes([v & 0xff, v >> 8])
        return bytes(out)


def driver(nsfx):
    NSFX_SLOT = nsfx
    a = Asm(ORG)
    F2, F3, F4, F5, F6 = 0xF2, 0xF3, 0xF4, 0xF5, 0xF6
    a.L('start')
    a.b(0x20)                    # clrp
    a.b(0xCD, 0xEF, 0xBD)        # mov x,#$ef ; mov sp,x
    a.b(0xCD, 0x00)              # mov x,#0
    a.L('init')
    a.abs(0xF5, 'tab_init')      # mov a,!tab_init+x
    a.b(0x68, 0xFF)              # cmp a,#$ff
    a.rel(0xF0, 'init_done')     # beq
    a.b(0xC4, F2)                # mov $f2,a
    a.b(0x3D)                    # inc x
    a.abs(0xF5, 'tab_init')
    a.b(0xC4, F3)                # mov $f3,a
    a.b(0x3D)
    a.rel(0x2F, 'init')          # bra
    a.L('init_done')
    a.b(0x8F, 80, 0xFA)          # T0DIV = 80 -> 100 Hz
    a.b(0x8F, 0x01, 0xF1)        # liga o timer 0
    a.b(0x8F, 0x00, 0x11)        # musica desligada
    a.b(0xE4, F4, 0xC4, 0x00)    # mov a,$f4 ; mov $00,a
    a.L('main')
    a.b(0xE4, F4)                # mov a,$f4
    a.b(0x64, 0x00)              # cmp a,$00
    a.rel(0xD0, 'cmd')           # bne cmd
    a.abs(0x5F, 'tick')          # jmp tick
    a.L('cmd')
    a.b(0xC4, 0x00)              # mov $00,a
    a.b(0xE4, F5, 0xC4, 0x01)    # id
    a.b(0xE4, F6, 0x28, 0x07, 0x9F, 0xC4, 0x02)   # canal & 7, xcn -> $02
    a.b(0xE4, 0x00, 0xC4, F4)    # devolve o contador (o pedido foi pego)
    a.b(0xE4, 0x01, 0x68, 0xF0)  # mov a,$01 ; cmp a,#$f0
    a.rel(0x90, 'sfx')           # bcc sfx
    a.rel(0xD0, 'mstop')         # bne mstop ($f1)
    # $f0: musica do comeco
    a.b(0x8F, ('LO', 'song'), 0x30, 0x8F, ('HI', 'song'), 0x31)
    a.b(0x8F, 0x01, 0x10, 0x8F, 0x01, 0x11)
    a.abs(0x5F, 'tick')
    a.L('mstop')
    a.b(0x8F, 0x00, 0x11)                      # mov $11,#0
    a.b(0x8F, 0x5C, F2, 0x8F, 0xE0, F3)        # KOFF vozes 5-7
    a.abs(0x5F, 'tick')
    a.L('sfx')
    a.b(0xF8, 0x01)              # mov x,$01
    # VOL L / VOL R
    a.abs(0xF5, 'tab_vol'); a.b(0xFD)              # mov a,!vol+x ; mov y,a
    a.b(0xE4, 0x02); a.abs(0x3F, 'wdsp')           # reg base+0
    a.b(0xE4, 0x02, 0x08, 0x01); a.abs(0x3F, 'wdsp')
    # PITCH L/H: $0800 = a taxa da amostra
    a.b(0x8D, 0x00, 0xE4, 0x02, 0x08, 0x02); a.abs(0x3F, 'wdsp')
    a.b(0x8D, 0x08, 0xE4, 0x02, 0x08, 0x03); a.abs(0x3F, 'wdsp')
    # SRCN = id
    a.b(0x7D, 0xFD, 0xE4, 0x02, 0x08, 0x04); a.abs(0x3F, 'wdsp')
    # ADSR: ataque imediato, sustenta no maximo
    a.b(0x8D, 0x8F, 0xE4, 0x02, 0x08, 0x05); a.abs(0x3F, 'wdsp')
    a.b(0x8D, 0xE0, 0xE4, 0x02, 0x08, 0x06); a.abs(0x3F, 'wdsp')
    # KON = 1 << canal
    a.b(0xE4, 0x02, 0x9F, 0x5D)                    # mov a,$02 ; xcn ; mov x,a
    a.abs(0xF5, 'tab_bit'); a.b(0xFD)              # mov a,!bit+x ; mov y,a
    a.b(0xE8, 0x4C); a.abs(0x3F, 'wdsp')           # mov a,#$4c ; call wdsp
    # ---- o relogio da musica
    a.L('tick')
    a.b(0xE4, 0xFD)              # mov a,$fd (T0OUT; ler zera)
    a.rel(0xF0, 'main_j')        # beq
    a.b(0xE4, 0x11)              # mov a,$11 (musica ligada?)
    a.rel(0xF0, 'main_j')
    a.b(0x8B, 0x10)              # dec $10
    a.rel(0xD0, 'main_j')
    a.b(0x8F, ROWTICKS, 0x10)    # mov $10,#ROWTICKS
    a.abs(0x3F, 'mrow')
    a.L('main_j')
    a.abs(0x5F, 'main')
    # ---- uma linha da musica: 3 bytes (voz 5, 6, 7): 0 segura, $fe solta, $ff volta ao comeco
    a.L('mrow')
    a.b(0x8F, 0x00, 0x44, 0x8F, 0x00, 0x45)     # koff = kon = 0
    a.b(0x8F, 0x5C, F2, 0x8F, 0x00, F3)         # KOFF = 0
    a.b(0x8D, 0x00)                             # mov y,#0
    a.b(0xF7, 0x30, 0x68, 0xFF)                 # mov a,[$30]+y ; cmp a,#$ff
    a.rel(0xD0, 'mr_go')
    a.b(0x8F, ('LO', 'song'), 0x30, 0x8F, ('HI', 'song'), 0x31)
    a.L('mr_go')
    a.b(0xCD, 0x00)                             # mov x,#0
    a.L('mr_ch')
    a.b(0xF7, 0x30)                             # mov a,[$30]+y
    a.rel(0xF0, 'mr_next')
    a.b(0x68, 0xFE)
    a.rel(0xD0, 'mr_on')
    a.abs(0xF5, 'mkbits'); a.b(0x04, 0x44, 0xC4, 0x44)   # koff |= bit
    a.rel(0x2F, 'mr_next')
    a.L('mr_on')
    a.b(0xD8, 0x40, 0x5D)                       # mov $40,x ; mov x,a
    a.abs(0xF5, 'ptl'); a.b(0xC4, 0x42)
    a.abs(0xF5, 'pth'); a.b(0xC4, 0x43)
    a.b(0xF8, 0x40)                             # mov x,$40
    a.abs(0xF5, 'mvb'); a.b(0x08, 0x02, 0xC4, F2, 0xFA, 0x42, F3)
    a.abs(0xF5, 'mvb'); a.b(0x08, 0x03, 0xC4, F2, 0xFA, 0x43, F3)
    a.abs(0xF5, 'mkbits'); a.b(0x04, 0x45, 0xC4, 0x45)   # kon |= bit
    a.L('mr_next')
    a.b(0xFC, 0x3D, 0xC8, 0x03)                 # inc y ; inc x ; cmp x,#3
    a.rel(0xD0, 'mr_ch')
    a.b(0xE4, 0x30, 0x60, 0x88, 0x03, 0xC4, 0x30)   # ptr += 3
    a.b(0xE4, 0x31, 0x88, 0x00, 0xC4, 0x31)
    a.b(0x8F, 0x5C, F2, 0xFA, 0x44, F3)         # KOFF
    a.b(0x8F, 0x4C, F2, 0xFA, 0x45, F3)         # KON
    a.b(0x6F)
    a.L('wdsp')
    a.b(0xC4, F2, 0xCB, F3, 0x6F)                  # mov $f2,a ; mov $f3,y ; ret
    a.L('tab_bit')
    a.b(1, 2, 4, 8, 16, 32, 64, 128)
    a.L('tab_init')
    a.b(0x6C, 0x20,   # FLG: sem mudo, sem escrita de eco
        0x5C, 0x00,   # KOFF
        0x4C, 0x00,   # KON
        0x0C, 0x5A, 0x1C, 0x5A,   # volume principal
        0x2C, 0x00, 0x3C, 0x00,   # volume do eco
        0x4D, 0x00, 0x3D, 0x00, 0x2D, 0x00,   # EON NON PMON
        0x0D, 0x00, 0x7D, 0x00, 0x6D, 0xFE,   # EFB EDL ESA
        0x5D, DIR_PAGE,
        # vozes da musica: 5 melodia, 6 baixo, 7 harmonia
        0x54, NSFX_SLOT + 0, 0x50, 0x22, 0x51, 0x22, 0x55, 0xDF, 0x56, 0xAA,
        0x64, NSFX_SLOT + 1, 0x60, 0x24, 0x61, 0x24, 0x65, 0xCF, 0x66, 0xE8,
        0x74, NSFX_SLOT + 0, 0x70, 0x0E, 0x71, 0x10, 0x75, 0xDF, 0x76, 0x8C,
        0xFF)
    a.L('tab_vol')
    a.b(*([0] * nsfx))
    a.L('mvb')
    a.b(0x50, 0x60, 0x70)
    a.L('mkbits')
    a.b(0x20, 0x40, 0x80)
    a.L('ptl')
    a.b(*[p & 255 for p in PITCH])
    a.L('pth')
    a.b(*[p >> 8 for p in PITCH])
    a.L('song')
    a.blob(SONG)
    return a


# ---------------------------------------------------------------- BRR
def load_wav(path, max_s=None):
    w = wave.open(path)
    n, ch, sw, fr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
    raw = w.readframes(n)
    if sw == 1:
        x = (np.frombuffer(raw, np.uint8).astype(float) - 128) * 256
    else:
        x = np.frombuffer(raw, np.int16).astype(float)
    if ch == 2:
        x = x.reshape(-1, 2).mean(1)
    # filtro passa-baixa simples antes de reamostrar
    k = np.ones(3) / 3
    x = np.convolve(x, k, mode='same')
    t = np.arange(0, len(x) - 1, fr / RATE)
    y = np.interp(t, np.arange(len(x)), x)
    if max_s:
        y = y[:int(max_s * RATE)]
    peak = np.abs(y).max() or 1
    y = y * min(1.0, 30000 / peak)
    # some no fim, sem estalo
    fade = min(len(y), 200)
    y[-fade:] *= np.linspace(1, 0, fade)
    pad = (-len(y)) % 16
    return np.concatenate([y, np.zeros(pad + 16)]).astype(int)


def clamp16(v):
    return max(-32768, min(32767, v))


def brr_encode(samples, filters=(0, 1, 2, 3), loop=False):
    out = bytearray()
    p1 = p2 = 0
    nblocks = len(samples) // 16
    for bi in range(nblocks):
        blk = samples[bi * 16:(bi + 1) * 16]
        best = None
        for filt in filters:
            for shift in range(13):
                q1, q2 = p1, p2
                nibs, err = [], 0
                for s in blk:
                    if filt == 0:
                        pred = 0
                    elif filt == 1:
                        pred = q1 + ((-q1) >> 4)
                    elif filt == 2:
                        pred = (q1 << 1) + ((-((q1 << 1) + q1)) >> 5) - q2 + (q2 >> 4)
                    else:
                        pred = (q1 << 1) + ((-(q1 + (q1 << 2) + (q1 << 3))) >> 6) - q2 + (((q2 << 1) + q2) >> 4)
                    target = s // 2       # o DSP trabalha com 15 bits
                    diff = target - pred
                    n = int(round(diff / (1 << shift))) if shift else diff
                    n = max(-8, min(7, n))
                    dec = (n << shift) >> 1
                    v = clamp16(pred + dec)
                    v = max(-16384, min(16383, v))
                    err += (v - target) ** 2
                    nibs.append(n & 15)
                    q2, q1 = q1, v
                    if best is not None and err >= best[0]:
                        break
                if len(nibs) == 16 and (best is None or err < best[0]):
                    best = (err, filt, shift, nibs, q1, q2)
        _, filt, shift, nibs, p1, p2 = best
        end = (3 if loop else 1) if bi == nblocks - 1 else 0
        out.append((shift << 4) | (filt << 2) | end)
        for i in range(0, 16, 2):
            out.append((nibs[i] << 4) | nibs[i + 1])
    return bytes(out)


def main():
    drv = driver(len(SFX))
    code = bytearray(drv.build())
    vol_off = drv.labels['tab_vol'] - ORG
    for i, (_, _, v) in enumerate(SFX):
        code[vol_off + i] = v
    assert ORG + len(code) <= DIR_PAGE * 256, hex(ORG + len(code))
    image = bytearray(SAMPLES_AT - ORG)
    image[:len(code)] = code
    directory = bytearray()
    addr = SAMPLES_AT
    blobs = bytearray()
    for name, f, _ in SFX:
        brr = brr_encode(load_wav(os.path.join(SND, f), 0.42 if f.startswith('tan') else None))
        directory += bytes([addr & 255, addr >> 8, addr & 255, addr >> 8])
        blobs += brr
        print(f'{name:16s} {f:16s} {len(brr):6d} bytes @ ${addr:04X}')
        addr += len(brr)
    # os instrumentos da musica: quadrada e triangular, 32 amostras por ciclo, em laco
    sq = [9000 if i < 16 else -9000 for i in range(32)]
    tri = [int(-14000 + 28000 * (i / 16)) if i < 16 else int(14000 - 28000 * ((i - 16) / 16)) for i in range(32)]
    for name, wave_ in (('quadrada', sq), ('triangular', tri)):
        brr = brr_encode(wave_, filters=(0,), loop=True)
        directory += bytes([addr & 255, addr >> 8, addr & 255, addr >> 8])
        blobs += brr
        print(f'{name:16s} {"(instrumento)":16s} {len(brr):6d} bytes @ ${addr:04X}')
        addr += len(brr)
    d0 = DIR_PAGE * 256 - ORG
    image[d0:d0 + len(directory)] = directory
    image += blobs
    assert ORG + len(image) < 0xFF00, hex(ORG + len(image))
    with open(os.path.join(OUT, 'spc.bin'), 'wb') as fo:
        fo.write(bytes(image))
    with open(os.path.join(OUT, 'sfx.h'), 'w') as fo:
        fo.write('/* gerado por tools/spc.py */\n#ifndef SFX_H\n#define SFX_H\n')
        for i, (name, _, _) in enumerate(SFX):
            fo.write(f'#define {name} {i}\n')
        fo.write('#endif\n')
    print('spc: driver', len(code), 'bytes, imagem', len(image), 'bytes')


main()
