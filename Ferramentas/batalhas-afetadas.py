#!/usr/bin/env python3
"""
QUAIS BATALHAS DA LINHA DE BASE UMA MUDANCA PODE TER MEXIDO.

Rodar as 84 batalhas leva meia hora; uma mudanca na criacao de personagem nao mexe na nota de
nenhuma, e uma mudanca num professor so mexe nas dele. Este script le os arquivos que mudaram entre
dois commits e diz quais batalhas rodar - e por que:

    python3 Ferramentas/batalhas-afetadas.py BASE [TOPO]      # TOPO padrao: HEAD
    python3 Ferramentas/batalhas-afetadas.py --todas          # as 84

Sai um relatorio legivel e, com --github, as saidas do passo do GitHub Actions (em $GITHUB_OUTPUT):

    so       a expressao regular para o SO= do linha-de-base.sh
    quantas  quantas batalhas
    parado   "true" se o portao do piloto parado (parado-reprova.sh) deve rodar

AS REGRAS, de cada arquivo mudado (vale a mais forte):

  todas      o que pode mexer em qualquer batalha: o motor, as regras, o jogador, a batalha, os
             projeteis, o materias.json, o CMake, e todo arquivo que nao cai numa regra abaixo.
             Na duvida, todas: errar para mais so custa tempo.
  professor  Assets/Attacks/<chefe>/, Assets/Teachers/DPIBH<Chefe>..., a classe dele em
             Source/Actors/Teachers/Bosses/, ou um arquivo de Source/ que so a classe dele inclui
             (o JogosDigitais.h, que so o Ferreira usa; seguindo os #include, tambem por meio de
             outros ataques): as quatro batalhas da materia dele (Normal e Dificil, solo e dupla)
             e o TCC com ele de orientador. O Hugo e o TCC: as quatro dele e o TCC com cada
             orientador. Um ataque que dois professores incluem roda os dois.
  gravada    Ferramentas/linha-de-base/<batalha>.txt: a propria batalha.
  fumaca     o que aparece em jogo mas nao mexe na nota - a personagem, as telas fora da batalha,
             a interface, as imagens e os sons: UMA batalha, para ver o jogo abrir e o aluno lutar.
  nenhuma    o que nem entra no jogo: documentacao, testes, os scripts que geram arte, a linha de
             base do semestre (Ferramentas/linha-de-base-semestre*: o semestre nao entra nas 84). E o
             CMakeLists.txt quando a mudanca nele so acrescenta ou tira arquivos da lista: quem
             decide sao os proprios arquivos.

O "chefe" de cada materia em Assets/materias.json e o nome da pasta dela em Assets/Attacks/ e o
comeco do nome do arquivo da classe (ferreira -> FerreiraFisica.cpp).
"""

import json
import os
import re
import subprocess
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GRAVADAS = os.path.join(RAIZ, 'Ferramentas', 'linha-de-base')
FUMACA = 'b0_N_1'      # a batalha de fumaca: a primeira materia, Normal, solo
CHEFES_DO_PARADO = {'andre', 'salles', 'ricardo', 'thiago', 'luizinho', 'vladimir', 'julio',
                    'marialucia', 'lucas', 'vitor'}   # os dez do parado-reprova.sh

# O que nao entra no jogo.
NENHUMA = [r'.*\.md$', r'^Documentacao/', r'^tests/', r'^Ferramentas/.*\.py$', r'^\.gitignore$',
           r'^\.gitattributes$', r'^\.clang-tidy$', r'^LICENSE',
           r'^Ferramentas/fotos-do-readme\.sh$', r'^Ferramentas/linha-de-base-semestre(\.sh$|/)']
# O que aparece em jogo mas nao mexe na nota.
FUMACA_REGRAS = [r'^\.github/', r'^Source/Personagem/', r'^Source/Interface/', r'^Source/Pesquisa/',
                 r'^Source/Scenes/(?!Battle/)', r'^Assets/personagens\.json$', r'^Assets/Player/',
                 r'^Assets/.*\.(png|jpg|bmp|wav|ogg|mp3|ttf|otf)$', r'^Ferramentas/executavel-',
                 r'^Ferramentas/titulo/']


def materias():
    with open(os.path.join(RAIZ, 'Assets', 'materias.json'), encoding='utf-8') as f:
        texto = re.sub(r'^\s*//.*$', '', f.read(), flags=re.M)
    return json.loads(texto)['materias']


def gravadas():
    return {n[:-4] for n in os.listdir(GRAVADAS) if n.endswith('.txt')}


def batalhas_do_chefe(chefe, lista, existem):
    """As batalhas da linha de base que um professor mexe."""
    nomes = set()
    for i, m in enumerate(lista):
        if m.get('chefe') != chefe:
            continue
        nomes |= {f'b{i}_{modo}_{j}' for modo in 'ND' for j in '12'}
        nomes.add(f'tcc_{m["codigo"]}')          # ele de orientador no TCC
        if m['codigo'] == 'TCC':
            nomes |= {n for n in existem if n.startswith('tcc_')}
    return nomes & existem


def _chefe_pelo_nome(nome, chefes):
    # o nome mais comprido que serve: "lucas" nao pode pegar o que e de outro
    nome = nome.lower()
    candidatos = [c for c in chefes if nome.startswith(c)]
    return max(candidatos, key=len) if candidatos else None


def chefe_do_arquivo(caminho, chefes):
    m = re.match(r'^Assets/Attacks/([^/]+)/', caminho)
    if m:
        return m.group(1) if m.group(1) in chefes else None
    m = re.match(r'^Assets/Teachers/(?:.*/)?DPIBH([^/]+)\.\w+$', caminho)
    if m:
        return _chefe_pelo_nome(m.group(1), chefes)
    m = re.match(r'^Source/Actors/Teachers/Bosses/([^/]+)\.(cpp|h)$', caminho)
    if m:
        return _chefe_pelo_nome(m.group(1), chefes)
    return None


_INCLUIDO_POR = None


def incluido_por():
    """Cada arquivo de Source/ e quem o inclui (o caminho do #include resolvido de verdade)."""
    global _INCLUIDO_POR
    if _INCLUIDO_POR is None:
        _INCLUIDO_POR = {}
        for pasta, _, nomes in os.walk(os.path.join(RAIZ, 'Source')):
            for n in nomes:
                if not n.endswith(('.cpp', '.h')):
                    continue
                arq = os.path.join(pasta, n)
                rel = os.path.relpath(arq, RAIZ).replace(os.sep, '/')
                with open(arq, encoding='utf-8', errors='replace') as f:
                    for inc in re.findall(r'^\s*#\s*include\s+"([^"]+)"', f.read(), flags=re.M):
                        alvo = os.path.normpath(os.path.join(os.path.dirname(rel), inc)).replace(os.sep, '/')
                        _INCLUIDO_POR.setdefault(alvo, set()).add(rel)
    return _INCLUIDO_POR


def donos_pelo_include(caminho, chefes):
    """Os professores cujas classes incluem este arquivo, subindo pelos #include; None se alguem de
    fora das classes dos professores e dos ataques o inclui (a batalha, o motor...), ou ninguem."""
    if not re.match(r'^Source/.*\.(cpp|h)$', caminho):
        return None
    cabecalho = re.sub(r'\.cpp$', '.h', caminho)
    grafo = incluido_por()
    donos, vistos, fila = set(), {cabecalho, caminho}, [cabecalho]
    while fila:
        for quem in grafo.get(fila.pop(), ()):
            if quem in vistos:
                continue
            vistos.add(quem)
            chefe = chefe_do_arquivo(quem, chefes)
            if chefe:
                donos.add(chefe)
            elif quem.startswith('Source/Attacks/'):
                fila.append(quem)
            else:
                return None
    return donos or None


def cmake_so_lista_arquivos(base, topo):
    """Se a mudanca no CMakeLists.txt so acrescenta ou tira linhas de arquivo-fonte das listas."""
    diff = subprocess.run(['git', 'diff', '-U0', base, topo, '--', 'CMakeLists.txt'], cwd=RAIZ,
                          check=True, capture_output=True, text=True).stdout
    linhas = [l[1:] for l in diff.splitlines() if l[:1] in '+-' and not l.startswith(('+++', '---'))]
    return all(re.match(r'^\s*(Source|tests)/[\w./-]+\s*$', l) for l in linhas)


def escolher(arquivos, cmake_so_lista=False):
    """(nomes das batalhas ou None para todas, parado, motivos)"""
    lista = materias()
    chefes = {m['chefe'] for m in lista if m.get('chefe')}
    existem = gravadas()
    nomes, parado, motivos = set(), False, []
    for a in arquivos:
        chefe = chefe_do_arquivo(a, chefes)
        donos = {chefe} if chefe else donos_pelo_include(a, chefes)
        if donos:
            for chefe in sorted(donos):
                daqui = batalhas_do_chefe(chefe, lista, existem)
                if daqui:
                    nomes |= daqui
                    parado = parado or chefe in CHEFES_DO_PARADO
                    motivos.append(f'professor  {a} -> {len(daqui)} batalha(s) de {chefe}')
                else:
                    nomes.add(FUMACA)
                    motivos.append(f'fumaca     {a} ({chefe} nao esta na linha de base)')
            continue
        if a == 'CMakeLists.txt' and cmake_so_lista:
            motivos.append(f'nenhuma    {a} (so a lista de arquivos)')
            continue
        m = re.match(r'^Ferramentas/linha-de-base/([^/]+)\.txt$', a)
        if m:
            if m.group(1) in existem:
                nomes.add(m.group(1))
            motivos.append(f'gravada    {a}')
            continue
        if any(re.match(r, a) for r in NENHUMA):
            motivos.append(f'nenhuma    {a}')
            continue
        if any(re.match(r, a) for r in FUMACA_REGRAS):
            nomes.add(FUMACA)
            motivos.append(f'fumaca     {a}')
            continue
        motivos.append(f'TODAS      {a}')
        return None, True, motivos
    return nomes, parado, motivos


def arquivos_mudados(base, topo):
    saida = subprocess.run(['git', 'diff', '--name-only', base, topo], cwd=RAIZ, check=True,
                           capture_output=True, text=True).stdout
    return [l.strip() for l in saida.splitlines() if l.strip()]


def main(args):
    github = '--github' in args
    args = [a for a in args if a != '--github']
    if not args or args[0] == '--todas':
        nomes, parado, motivos = None, True, ['TODAS      (pedido)']
    else:
        base, topo = args[0], (args[1] if len(args) > 1 else 'HEAD')
        arquivos = arquivos_mudados(base, topo)
        nomes, parado, motivos = escolher(arquivos, cmake_so_lista_arquivos(base, topo))

    if nomes is None:
        so, quantas = '.', len(gravadas())
    else:
        so = '^(' + '|'.join(sorted(nomes)) + ')$' if nomes else '^$'
        quantas = len(nomes)

    for m in motivos:
        print(m)
    print(f'=> {quantas} batalha(s)' + ('' if nomes is None else ': ' + ' '.join(sorted(nomes)))
          + ('; com o piloto parado' if parado else ''))

    if github and os.environ.get('GITHUB_OUTPUT'):
        with open(os.environ['GITHUB_OUTPUT'], 'a', encoding='utf-8') as f:
            f.write(f'so={so}\nquantas={quantas}\nparado={"true" if parado else "false"}\n')


if __name__ == '__main__':
    main(sys.argv[1:])
