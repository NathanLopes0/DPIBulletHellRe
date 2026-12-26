#!/usr/bin/env python3
"""
O NUMERO DA PROXIMA VERSAO DE TESTE: 1.0, 1.1, 1.1.1, 2.0...

    python3 Ferramentas/proxima-versao.py <versao.txt publicado>

Parte da versao publicada e dos commits que entraram depois dela (.github/workflows/versao-de-teste.yml):
  - o primeiro numero e o GRANDE, abaixo: suba-o a mao para marcar uma mudanca grande (vira 3.0);
  - o segundo sobe quando entrou novidade (um commit "feat");
  - o terceiro sobe no resto (correcoes e ajustes).
O mesmo commit fica com o numero que ja tem. Sem versao publicada, ou publicada ainda sem numero (so
o commit, como era antes), comeca em GRANDE.0.
"""

import re
import subprocess
import sys

# 1: o jogo so com o Normal e o Dificil. 2: o Modo Semestre.
GRANDE = 2


def ler(texto):
    """(numero, commit) do versao.txt; None no que ele nao tem."""
    numero = re.match(r'(\d+)\.(\d+)(?:\.(\d+))?\s*$', texto.split('\n')[0])
    commit = re.search(r'^commit: ([0-9a-f]+)\s*$', texto, re.M)
    return (tuple(int(n or 0) for n in numero.groups()) if numero else None,
            commit.group(1) if commit else None)


def proxima(publicada, titulos, grande=GRANDE):
    """O numero depois de `publicada`; `titulos` sao os dos commits novos (nenhum: o mesmo numero)."""
    if publicada is None or grande > publicada[0]:
        return (grande, 0, 0)
    if not titulos:
        return publicada
    a, b, c = publicada
    if any(re.match(r'feat\b', t) for t in titulos):
        return (a, b + 1, 0)
    return (a, b, c + 1)


def escrever(numero):
    a, b, c = numero
    return f'{a}.{b}.{c}' if c else f'{a}.{b}'


def main():
    try:
        with open(sys.argv[1], encoding='utf-8') as f:
            publicada, commit = ler(f.read())
    except FileNotFoundError:
        publicada, commit = None, None
    titulos = []
    if publicada is not None:
        if commit is None:
            sys.exit('o versao.txt publicado tem numero, mas nao diz o commit')
        # Se o commit nao existir aqui, o git falha: melhor parar que repetir um numero.
        titulos = subprocess.run(['git', 'log', '--format=%s', f'{commit}..HEAD'],
                                 check=True, capture_output=True, text=True).stdout.splitlines()
    print(escrever(proxima(publicada, titulos)))


if __name__ == '__main__':
    main()
