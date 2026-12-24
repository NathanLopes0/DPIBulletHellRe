"""Passa os textos do C para a codificacao da fonte: dentro das aspas, cada caractere fora do ASCII
(os acentos, o ponto do meio, as setas) vira o codigo dele, em octal.

    python3 tools/texto.py src/salles.c build/gen/salles.c
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(__file__))
from font import CODE

fonte, saida = sys.argv[1:3]
texto = open(fonte, encoding='utf-8').read()


def troca(m):
    s = m.group(0)
    if s.startswith('/*'):
        return s
    out = []
    for ch in s:
        if ord(ch) < 128:
            out.append(ch)
        elif ch in CODE:
            out.append('\\%03o' % CODE[ch])
        else:
            sys.exit(f'{fonte}: caractere sem glifo: {ch!r} em {s}')
    return ''.join(out)


texto = re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"', troca, texto, flags=re.S)
with open(saida, 'w', encoding='utf-8') as f:
    f.write(f'#line 1 "{fonte}"\n' + texto)
