#!/usr/bin/env python3
"""
A VERSAO DO ITCH.IO: o mesmo jogo, com os nomes dos professores trocados (nomes.py) e as cores da roupa e do
cabelo deles tambem (visual.py, que precisa do Pillow: apt install python3-pil).

    python3 Ferramentas/itch/trocar-nomes.py --no-lugar [pasta]   troca na copia de trabalho
    python3 Ferramentas/itch/trocar-nomes.py --conferir <pasta>   procura nome real num pacote montado

A branch itch.io guarda o codigo igual ao da master, com os nomes reais: assim, trazer a master e um
merge sem conflito, e um texto novo ja sai trocado. Quem troca e o workflow (versao-itch.yml), na copia
dele, antes de compilar. Por isso o --no-lugar so roda numa copia sem nada por salvar.

Troca nos textos, no codigo e nos nomes dos arquivos e das pastas; o atualizador passa a procurar as
paginas do itch.io; e os dois textos de Licencas/ que falam dos professores deixam de citar os reais.
"""

import re
import subprocess
import sys
import unicodedata
from pathlib import Path

sys.dont_write_bytecode = True
import nomes  # noqa: E402 - ao lado deste arquivo
import visual  # noqa: E402

AQUI = Path(__file__).resolve().parent
ONDE = ['Source', 'Assets', 'Licencas', 'tests', 'Ferramentas/pacote-de-teste', 'Ferramentas/pacote-linux',
        'Ferramentas/testes/atualizar-ao-abrir.sh', 'Ferramentas/testes/atualizador.ps1', 'CMakeLists.txt']
# Nomes de outras pessoas, que ficam: os avisos das bibliotecas.
DE_FORA = {'Licencas/TERCEIROS.txt', 'Source/Motor/Json.h', 'tests/doctest.h'}
TEXTO = {'.cpp', '.h', '.txt', '.json', '.sh', '.ps1', '.bat', '.md'}
# O que tem um nome dentro sem ser ele.
INOCENTES = re.compile('vit[oó]ria|andrew|andrei|alexandrescu', re.I)

LETRA = 'A-Za-zÀ-ÖØ-öø-ÿ'
MINUSCULA = 'a-zß-öø-ÿ'
MAIUSCULA = 'A-ZÀ-ÖØ-Þ'


def sem_acento(s):
    return ''.join(c for c in unicodedata.normalize('NFD', s) if not unicodedata.combining(c))


def regras(professores):
    """[(expressao, nome novo)]: Ricardo, ricardo e RICARDO, com e sem acento, soltos ou num identificador."""
    formas = {}
    for real, novo in professores.items():
        for r in {real, sem_acento(real)}:
            formas[r] = novo
            if ' ' in r:                                   # Maria Lucia, MariaLucia e a Lucia sozinha
                formas[r.replace(' ', '')] = novo.replace(' ', '')
                formas[r.split()[-1]] = novo.split()[-1]
    saida = []
    for r, n in sorted(formas.items(), key=lambda p: -len(p[0])):
        e = re.escape
        saida.append((re.compile(f'{e(r)}(?![{MINUSCULA}])'), n))
        saida.append((re.compile(f'(?<![{LETRA}]){e(r.lower())}(?![{MINUSCULA}])'), n.lower()))
        saida.append((re.compile(f'(?<![{MAIUSCULA}]){e(r.upper())}(?![{MAIUSCULA}])'), n.upper()))
    return saida


def trocar(texto, lista):
    for expressao, novo in lista:
        texto = expressao.sub(novo, texto)
    return texto


def ler(p):
    return p.read_bytes().decode('utf-8')


def substituir(pasta, arquivo, de, para, regex=False):
    """Uma troca que tem de acontecer: se o texto mudou na master, para aqui."""
    p = pasta / arquivo
    texto = ler(p)
    fim = '\r\n' if '\r\n' in texto else '\n'
    texto = texto.replace('\r\n', '\n')
    novo, vezes = re.subn(de if regex else re.escape(de), lambda _: para, texto, flags=re.S)
    if vezes == 0:
        sys.exit(f'{arquivo}: nao achei o que trocar ({de!r})')
    p.write_bytes(novo.replace('\n', fim).encode('utf-8'))


def no_lugar(pasta):
    git = ['git', '-C', str(pasta)]
    if subprocess.run(git + ['status', '--porcelain', '-uno'], check=True, capture_output=True).stdout:
        sys.exit('ha mudancas por salvar: rode numa copia limpa (git worktree add)')
    lista = regras(nomes.PROFESSORES)
    saida = subprocess.run(git + ['ls-files', '-z', '--'] + ONDE, check=True, capture_output=True).stdout
    arquivos = [a for a in saida.decode('utf-8').split('\0') if a and a not in DE_FORA]

    substituir(pasta, 'Licencas/CREDITOS.txt', r'Os professores\n.*?\n\n',
               'Os professores\n  Os chefes são caricaturas, e os nomes deles são inventados. As situações, as falas\n'
               '  e os ataques são ficção e humor.\n\n', regex=True)
    substituir(pasta, 'Licencas/CONTEUDO.txt', r'OS PROFESSORES\n.*?\n\n',
               'OS PROFESSORES\nOs chefes são caricaturas, e os nomes deles são inventados. As situações, as falas\n'
               'e os ataques são ficção e humor, e não representam a opinião nem a conduta de\nninguém.\n\n',
               regex=True)
    base = f'{nomes.REPOSITORIO}/releases/download/'
    antes = 'NathanLopes0/DPIBulletHellRe/releases/download/'
    substituir(pasta, 'Source/Motor/SistemaDoAtualizadorWindows.cpp', antes + 'teste-semestre', base + nomes.PAGINA_DO_WINDOWS)
    substituir(pasta, 'Ferramentas/pacote-de-teste/Atualizador/atualizar.ps1', antes + 'teste-semestre', base + nomes.PAGINA_DO_WINDOWS)
    substituir(pasta, 'Ferramentas/pacote-linux/Atualizador/atualizar.sh', antes + 'linux-master', base + nomes.PAGINA_DO_LINUX)

    visual.trocar_visual(pasta)

    destinos, mudados = {}, 0
    for a in arquivos:
        if Path(a).suffix in TEXTO:
            p = pasta / a
            texto = ler(p)
            novo = trocar(texto, lista)
            if novo != texto:
                p.write_bytes(novo.encode('utf-8'))
                mudados += 1
        b = trocar(a, lista)
        if b in destinos:
            sys.exit(f'{a} e {destinos[b]} virariam o mesmo arquivo: {b}')
        destinos[b] = a
    renomeados = 0
    for b, a in destinos.items():
        if a != b:
            (pasta / b).parent.mkdir(parents=True, exist_ok=True)
            (pasta / a).rename(pasta / b)
            renomeados += 1
            velha = (pasta / a).parent
            while velha != pasta and not any(velha.iterdir()):   # a pasta do professor ficou vazia
                velha.rmdir()
                velha = velha.parent
    print(f'{mudados} arquivos com o texto trocado, {renomeados} renomeados')


def conferir(pasta):
    """Nenhum nome real no pacote: nem nos arquivos (o executavel inclusive), nem nos nomes deles."""
    procurados = set()
    for real in nomes.PROFESSORES:
        for r in (real, real.replace(' ', ''), real.split()[-1]):
            procurados |= {r, sem_acento(r)}
    nome = re.compile('|'.join(re.escape(r) for r in sorted(procurados, key=len, reverse=True)), re.I)
    achados, vistos = [], 0
    for p in sorted(pasta.rglob('*')):
        relativo = str(p.relative_to(pasta))
        textos = [relativo]
        # As bibliotecas (SDL e companhia) nao sao nossas, nem os avisos delas.
        if p.is_file() and p.suffix != '.dll' and p.parent.name != 'lib' and p.name != 'TERCEIROS.txt':
            bruto = p.read_bytes()
            textos += [bruto.decode('utf-8', 'replace'), bruto.decode('utf-16-le', 'replace'),
                       bruto[1:].decode('utf-16-le', 'replace')]
            vistos += 1
        for t in textos:
            for m in nome.finditer(INOCENTES.sub(lambda i: '#' * len(i.group()), t)):
                achados.append(f'{relativo}: {t[max(0, m.start() - 30):m.end() + 30]!r}')
    for a in achados[:40]:
        print(a)
    if vistos < 300:
        sys.exit(f'so {vistos} arquivos em {pasta}: nao e o pacote do jogo')
    if achados:
        sys.exit(f'{len(achados)} nomes reais no pacote')
    print(f'nenhum nome real em {vistos} arquivos')


def main():
    if len(sys.argv) > 1 and sys.argv[1] == '--no-lugar':
        no_lugar(Path(sys.argv[2] if len(sys.argv) > 2 else AQUI.parent.parent).resolve())
    elif len(sys.argv) == 3 and sys.argv[1] == '--conferir':
        conferir(Path(sys.argv[2]))
    else:
        sys.exit(__doc__)


if __name__ == '__main__':
    main()
