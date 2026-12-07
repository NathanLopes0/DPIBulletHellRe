"""Depois do link: copia o codigo compartilhado (a metade de baixo do banco 0) para os outros
bancos de codigo, e confere que nada foi ligado no lugar da copia."""
import sys
p = sys.argv[1]
nbancos = int(sys.argv[2]) if len(sys.argv) > 2 else 3
b = bytearray(open(p, 'rb').read())
shared = b[0:0x2800]
for k in range(1, nbancos):
    lo = k * 0x8000
    assert all(x == 0xFF for x in b[lo:lo + 0x2800]), f'banco {k}: a metade de baixo nao esta vazia'
    b[lo:lo + 0x2800] = shared
open(p, 'wb').write(b)
used = 0x2800 - len(shared.rstrip(b'\xff'))
print(f'compartilhado: {len(shared.rstrip(bytes([255])))} de 10240 bytes')
