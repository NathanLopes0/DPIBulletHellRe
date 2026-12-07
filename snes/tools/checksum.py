"""Corrige a soma de verificacao do cabecalho (LoROM, $7FDC)."""
import sys
p = sys.argv[1]
b = bytearray(open(p, 'rb').read())
b[0x7FDC:0x7FE0] = b'\xff\xff\x00\x00'
s = sum(b) & 0xFFFF
b[0x7FDC:0x7FDE] = (s ^ 0xFFFF).to_bytes(2, 'little')
b[0x7FDE:0x7FE0] = s.to_bytes(2, 'little')
open(p, 'wb').write(b)
print(f'{p}: {len(b)} bytes, soma {s:04X}')
