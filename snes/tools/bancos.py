"""Depois do link: copia o codigo compartilhado (a metade de baixo do banco 0) para os outros
bancos de codigo e para o das constantes, e confere que nada foi ligado no lugar da copia.

    python3 tools/bancos.py rom.sfc 1 2 3 16 ...
"""
import sys
p = sys.argv[1]
b = bytearray(open(p, 'rb').read())
shared = b[0:0x2800]
for k in map(int, sys.argv[2:]):
    lo = k * 0x8000
    assert all(x == 0xFF for x in b[lo:lo + 0x2800]), f'banco {k}: a metade de baixo nao esta vazia'
    b[lo:lo + 0x2800] = shared
    print(f'banco {k:2d}: {len(b[lo + 0x2800:lo + 0x8000].rstrip(bytes([255])))} de 22528 bytes')
open(p, 'wb').write(b)
print(f'compartilhado: {len(shared.rstrip(bytes([255])))} de 10240 bytes')
