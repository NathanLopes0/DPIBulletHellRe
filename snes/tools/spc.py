"""Monta o programa do SPC700 (o processador de som) e converte os .wav do jogo para BRR.

Saida: build/gen/spc.bin (o driver, os efeitos e os instrumentos), que vai para $0200; build/gen/musica.bin
([endereco de destino (2)] [bytes...]), que vai para logo depois dele; e build/gen/sfx.h, com os ids para o C.

Protocolo com o 65816: escreve id em $2141, canal em $2142 e um contador novo em $2140; o SPC
devolve o contador em $2140 quando pegou o pedido. Os ids a partir de $F0 sao as musicas, e $FF para a que toca.
"""
import os
import sys
import wave

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import musica  # noqa: E402

SND = sys.argv[1]       # Assets/Sounds
OUT = sys.argv[2]

ORG = 0x0200
DIR_PAGE = 0x06          # diretorio de amostras em $0600
SAMPLES_AT = 0x0700
RATE = 16000

SFX = [  # (nome no C, arquivo, volume)
    ('SFX_TIRO', 'tiro1.wav', 0x28),
    ('SFX_DISPARO_A', 'disparo1.wav', 0x7f),
    ('SFX_DISPARO_B', 'disparo2.wav', 0x7f),
    ('SFX_DANO', 'branco.wav', 0x7f),
    ('SFX_PONTO_EXTRA', 'powerup.wav', 0x7f),
    ('SFX_TOQUE', 'toque.wav', 0x60),
    ('SFX_SINAL', 'sinal.wav', 0x68),
    ('SFX_EXPLICOU', 'explicou.wav', 0x68),
    ('SFX_APROVADO', 'destrancou.wav', 0x7f),
    ('SFX_REPROVADO', 'cadeado.wav', 0x7f),
    ('SFX_PECA', 'peca.wav', 0x50),
]


# ---------------------------------------------------------------- a musica
# As partituras vem de Ferramentas/musicas/ (ver tools/musica.py), em quatro vozes: 4 bateria, 5 solo, 6 baixo e
# 7 arpejo. Os instrumentos afinados sao um ciclo de 32 amostras: P = f * 4,096.
PITCH = [min(0x3FFF, round(4.096 * 440 * 2 ** ((musica.NOTA_1 + 1 + n - 69) / 12))) for n in range(musica.NOTAS)]
INSTRUMENTOS = ['solo', 'macio', 'baixo', 'arpejo', 'bumbo', 'caixa', 'chimbal', 'aberto']
MUSICA_PARA = 0xFF

# O eco: 96 ms, uma semicolcheia da musica das provas. Ocupa 12 KB, no fim da memoria.
ECO_ATRASO = 6
ECO_AT = 0xFF00 - ECO_ATRASO * 0x800


def ciclo(f):
    """Um ciclo de 32 amostras de uma onda, f(fase em radianos)."""
    x = np.array([f(2 * np.pi * (i + 0.5) / 32) for i in range(32)])
    x = x - x.mean()
    return (x / np.abs(x).max() * 13000).astype(int)


def instrumentos():
    """(nome, BRR) de cada um. As ondas sao as dos instrumentos do PC paradas no tempo, e a bateria e a de la."""
    from musicas import instrumentos as som

    def solo(p):
        return np.sin(p + 1.5 * np.sin(p + 0.55 * np.sin(p)))

    def macio(p):
        return np.sin(p + 0.6 * np.sin(p))

    def baixo(p):
        return 0.8 * np.sin(p + 1.6 * np.sin(p + 0.7 * np.sin(p))) + 0.62 * np.sin(p)

    def arpejo(p):
        return 1.0 if p < np.pi / 2 else -1.0

    for nome, onda in (('solo', solo), ('macio', macio), ('baixo', baixo), ('arpejo', arpejo)):
        yield nome, brr_encode(ciclo(onda), filters=(0,), loop=True)
    pecas = (('bumbo', som.bumbo(0.3), 1.0), ('caixa', som.caixa(0.6), 1.0), ('chimbal', som.chimbal(), 1.0),
             ('aberto', som.chimbal(True), 0.2))
    for nome, onda, dura in pecas:
        onda = onda[:int(dura * som.TAXA)] / np.abs(onda).max() * 28000
        yield nome, brr_encode(reamostra(onda, som.TAXA))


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


def driver(nsfx, enderecos):
    srcn = {n: nsfx + i for i, n in enumerate(INSTRUMENTOS)}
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
    # o DSP so passa a usar o atraso do eco pedido depois de ate 240 ms: so entao o eco pode escrever
    a.b(0xCD, 26); a.abs(0x3F, 'espera')         # mov x,#26 ; call espera
    a.b(0x8F, 0x6C, F2, 0x8F, 0x00, F3)
    a.b(0xCD, 11); a.abs(0x3F, 'espera')         # uma volta com ele mudo limpa a memoria dele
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
    a.b(0x68, MUSICA_PARA)
    a.rel(0xF0, 'mstop')
    a.b(0x64, 0x11)              # cmp a,$11: ja e a que toca?
    a.rel(0xF0, 'tick_j')
    a.b(0xC4, 0x11)              # $11 = a musica que toca, ou 0
    a.b(0x28, 0x0F, 0x5D)        # and a,#$0f ; mov x,a
    a.abs(0xF5, 'mus_l'); a.b(0xC4, 0x30, 0xC4, 0x34)
    a.abs(0xF5, 'mus_h'); a.b(0xC4, 0x31, 0xC4, 0x35)
    a.b(0x8F, 0x01, 0x10, 0x8F, 0x01, 0x32)
    a.b(0x8F, 0x54, F2); a.abs(0xF5, 'mus_solo'); a.b(0xC4, F3)
    a.b(0x8F, 0x5C, F2, 0x8F, 0xF0, F3)        # cala a anterior
    for reg, v in ((0x2C, 0x16), (0x3C, 0x16), (0x0D, 0x30)):
        a.b(0x8F, reg, F2, 0x8F, v, F3)        # o volume e a volta do eco
    a.L('tick_j')
    a.abs(0x5F, 'tick')
    a.L('mstop')
    a.b(0x8F, 0x00, 0x11)                      # mov $11,#0
    a.b(0x8F, 0x5C, F2, 0x8F, 0xF0, F3)        # KOFF vozes 4-7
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
    a.b(0x8F, musica.TICKS, 0x10)
    a.abs(0x3F, 'mrow')
    a.L('main_j')
    a.abs(0x5F, 'main')
    # ---- uma semicolcheia. $30 a linha da lista, $32 quantas faltam no compasso; por voz (x = 0, 2, 4, 6):
    # $50+x onde ela le, $60+x a duracao, $61+x quanto falta da nota
    a.L('mrow')
    a.b(0x8F, 0x00, 0x44, 0x8F, 0x00, 0x45)     # koff = kon = 0
    a.b(0x8F, 0x5C, F2, 0x8F, 0x00, F3)         # KOFF = 0
    a.b(0x8B, 0x32)                             # dec $32
    a.rel(0xD0, 'vozes')
    a.L('lista')
    a.b(0x8D, 0x01, 0xF7, 0x30)                 # mov y,#1 ; mov a,[$30]+y
    a.rel(0xD0, 'compasso')
    a.b(0xDC, 0xF7, 0x30)                       # dec y ; mov a,[$30]+y
    a.rel(0xD0, 'andamento')
    a.b(0xFA, 0x34, 0x30, 0xFA, 0x35, 0x31)     # volta ao comeco
    a.rel(0x2F, 'lista')
    a.L('andamento')
    a.b(0x8F, 0x00, 0xF1, 0xC4, 0xFA, 0x8F, 0x01, 0xF1)
    a.b(0x3A, 0x30, 0x3A, 0x30)                 # incw $30 (x2)
    a.rel(0x2F, 'lista')
    a.L('compasso')
    a.b(0x8D, 0x00)
    a.L('copia')
    a.b(0xF7, 0x30, 0xD6, 0x50, 0x00)           # mov a,[$30]+y ; mov !$0050+y,a
    a.b(0xFC, 0xAD, 0x08)                       # inc y ; cmp y,#8
    a.rel(0xD0, 'copia')
    a.b(0xE8, 0x08, 0x8D, 0x00, 0x7A, 0x30, 0xDA, 0x30)   # $30 += 8
    a.b(0x8F, 16, 0x32)
    a.b(0xE8, 0x01, 0xC4, 0x61, 0xC4, 0x63, 0xC4, 0x65, 0xC4, 0x67)
    a.L('vozes')
    a.b(0xCD, 0x00)                             # mov x,#0
    a.L('voz')
    a.b(0x9B, 0x61)                             # dec $61+x
    a.rel(0xD0, 'mr_next')
    a.L('le')
    a.b(0xE7, 0x50, 0xBB, 0x50)                 # mov a,[$50+x] ; inc $50+x
    a.rel(0xD0, 'le2')
    a.b(0xBB, 0x51)
    a.L('le2')
    a.b(0x68, 0x80)                             # cmp a,#$80
    a.rel(0x90, 'nota')
    a.b(0x28, 0x1F, 0xD4, 0x60)                 # a duracao
    a.rel(0x2F, 'le')
    a.L('nota')
    a.b(0xFD, 0xF4, 0x60, 0xD4, 0x61, 0xDD)     # mov y,a ; $61+x = $60+x ; mov a,y
    a.rel(0xF0, 'pausa')
    a.b(0x68, musica.NOTA_SEGURA)
    a.rel(0xF0, 'mr_next')
    a.b(0xC8, 0x00)                             # cmp x,#0
    a.rel(0xD0, 'afinada')
    for reg, tab in ((0x44, 'peca_s'), (0x43, 'peca_p'), (0x40, 'peca_v'), (0x41, 'peca_v')):
        a.b(0x8F, reg, F2); a.abs(0xF6, tab, -1); a.b(0xC4, F3)
    a.rel(0x2F, 'liga')
    a.L('afinada')
    a.b(0x7D, 0x1C, 0x1C, 0x1C, 0x08, 0x42, 0xC4, F2)     # $f2 = x * 8 | $42
    a.abs(0xF6, 'ptl', -1); a.b(0xC4, F3)
    a.b(0xAB, F2)                               # inc $f2
    a.abs(0xF6, 'pth', -1); a.b(0xC4, F3)
    a.L('liga')
    a.abs(0xF5, 'mkbits'); a.b(0x04, 0x45, 0xC4, 0x45)   # kon |= bit
    a.rel(0x2F, 'mr_next')
    a.L('pausa')
    a.abs(0xF5, 'mkbits'); a.b(0x04, 0x44, 0xC4, 0x44)   # koff |= bit
    a.L('mr_next')
    a.b(0x3D, 0x3D, 0xC8, 0x08)                 # inc x (x2) ; cmp x,#8
    a.rel(0xD0, 'voz')
    a.b(0x8F, 0x5C, F2, 0xFA, 0x44, F3)         # KOFF
    a.b(0x8F, 0x4C, F2, 0xFA, 0x45, F3)         # KON
    a.b(0x6F)
    a.L('espera')                               # x centesimos de segundo
    a.b(0xE4, 0xFD)                             # mov a,$fd
    a.rel(0xF0, 'espera')
    a.b(0x1D)                                   # dec x
    a.rel(0xD0, 'espera')
    a.b(0x6F)
    a.L('wdsp')
    a.b(0xC4, F2, 0xCB, F3, 0x6F)                  # mov $f2,a ; mov $f3,y ; ret
    a.L('tab_bit')
    a.b(1, 2, 4, 8, 16, 32, 64, 128)
    a.L('tab_init')
    a.b(0x6C, 0x20,   # FLG: sem mudo, e o eco ainda sem escrever
        0x5C, 0x00,   # KOFF
        0x4C, 0x00,   # KON
        0x0C, 0x5A, 0x1C, 0x5A,   # volume principal
        0x2C, 0x00, 0x3C, 0x00,   # volume do eco
        0x4D, 0xA0, 0x3D, 0x00, 0x2D, 0x00,   # EON (solo e arpejo) NON PMON
        0x0D, 0x00, 0x7D, ECO_ATRASO, 0x6D, ECO_AT >> 8,   # EFB EDL ESA
        0x0F, 0x58, 0x1F, 0x20, 0x2F, 0x08, 0x3F, 0x00,    # o filtro do eco: cada volta sai mais abafada
        0x4F, 0x00, 0x5F, 0x00, 0x6F, 0x00, 0x7F, 0x00,
        0x5D, DIR_PAGE,
        # vozes da musica: 4 bateria, 5 solo, 6 baixo, 7 arpejo
        0x42, 0x00, 0x45, 0x8F, 0x46, 0xE0,
        0x50, 0x28, 0x51, 0x28, 0x55, 0xDF, 0x56, 0xAA,
        0x64, srcn['baixo'], 0x60, 0x2A, 0x61, 0x2A, 0x65, 0xCF, 0x66, 0xAE,
        0x74, srcn['arpejo'], 0x70, 0x0C, 0x71, 0x14, 0x75, 0xDF, 0x76, 0x70,
        0xFF)
    a.L('tab_vol')
    a.b(*([0] * nsfx))
    a.L('mkbits')
    a.b(0x10, 0, 0x20, 0, 0x40, 0, 0x80)
    a.L('ptl')
    a.b(*[p & 255 for p in PITCH])
    a.L('pth')
    a.b(*[p >> 8 for p in PITCH])
    a.L('peca_s')
    a.b(*[srcn[p[1]] for p in musica.PECAS])
    a.L('peca_p')
    a.b(*[p[2] for p in musica.PECAS])
    a.L('peca_v')
    a.b(*[p[3] for p in musica.PECAS])
    a.L('mus_l')
    a.b(*[e & 255 for e in enderecos])
    a.L('mus_h')
    a.b(*[e >> 8 for e in enderecos])
    a.L('mus_solo')
    a.b(*[srcn['macio' if m[2] else 'solo'] for m in musica.MUSICAS])
    return a


# ---------------------------------------------------------------- BRR
def load_wav(path):
    w = wave.open(path)
    n, ch, sw, fr = w.getnframes(), w.getnchannels(), w.getsampwidth(), w.getframerate()
    raw = w.readframes(n)
    if sw == 1:
        x = (np.frombuffer(raw, np.uint8).astype(float) - 128) * 256
    else:
        x = np.frombuffer(raw, np.int16).astype(float)
    if ch == 2:
        x = x.reshape(-1, 2).mean(1)
    return reamostra(x, fr)


def reamostra(x, fr):
    # filtro passa-baixa simples antes de reamostrar
    k = np.ones(3) / 3
    x = np.convolve(x, k, mode='same')
    t = np.arange(0, len(x) - 1, fr / RATE)
    y = np.interp(t, np.arange(len(x)), x)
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
    brrs = [(n, f, brr_encode(load_wav(os.path.join(SND, f)))) for n, f, _ in SFX]
    brrs += [(n, '(instrumento)', brr) for n, brr in instrumentos()]
    directory, blobs, addr = bytearray(), bytearray(), SAMPLES_AT
    for name, f, brr in brrs:
        directory += bytes([addr & 255, addr >> 8, addr & 255, addr >> 8])
        blobs += brr
        print(f'{name:16s} {f:16s} {len(brr):6d} bytes @ ${addr:04X}')
        addr += len(brr)
    mus, enderecos = musica.monta(addr)
    assert addr + len(mus) <= ECO_AT, hex(addr + len(mus))
    drv = driver(len(SFX), enderecos)
    code = bytearray(drv.build())
    vol_off = drv.labels['tab_vol'] - ORG
    for i, (_, _, v) in enumerate(SFX):
        code[vol_off + i] = v
    assert ORG + len(code) <= DIR_PAGE * 256, hex(ORG + len(code))
    image = bytearray(SAMPLES_AT - ORG)
    image[:len(code)] = code
    d0 = DIR_PAGE * 256 - ORG
    image[d0:d0 + len(directory)] = directory
    image += blobs
    with open(os.path.join(OUT, 'spc.bin'), 'wb') as fo:
        fo.write(bytes(image))
    with open(os.path.join(OUT, 'musica.bin'), 'wb') as fo:
        fo.write(bytes([addr & 255, addr >> 8]) + mus)
    with open(os.path.join(OUT, 'sfx.h'), 'w') as fo:
        fo.write('/* gerado por tools/spc.py */\n#ifndef SFX_H\n#define SFX_H\n')
        for i, (name, _, _) in enumerate(SFX):
            fo.write(f'#define {name} {i}\n')
        for i, m in enumerate(musica.MUSICAS):
            fo.write(f'#define {m[0]} {0xF0 + i}\n')
        fo.write(f'#define MUSICA_PARA {MUSICA_PARA}\n#endif\n')
    print('spc: driver', len(code), 'bytes, imagem', len(image), 'bytes, musicas', len(mus), 'bytes')


main()
