#!/usr/bin/env python3
"""
Gera as musicas do jogo (Assets/Sounds/*.ogg), compostas para ele, em estilo de console de 16 bits. Cada
uma repete sem emenda, e as sete primeiras tem o mesmo tema, cada uma do seu jeito.

- selecao.ogg: a selecao de fases, calma (Source/Motor/MusicaDasTelas.h).
- batalha.ogg: as batalhas (Materias::kMusicaPadrao).
- prova_dificil.ogg: as provas mais dificeis do Modo Semestre ("musica" em Assets/semestre.json).
- prova_final.ogg: a ultima prova do semestre, tambem no semestre.json.
- secreta.ogg: a fase secreta, a INF 216 ("musica" em Assets/materias.json).
- tcc.ogg: o TCC, tambem no materias.json.
- fase_final.ogg: o remix da secreta, na prova final do semestre, a INF 216 depois da oitava ("final" no semestre.json).
- convite_gamer.ogg: a tela que convida para ela, e a escolha do ultimo aprendizado (Source/Motor/MusicaDasTelas.h).
- abertura_gamer.ogg: o quadro dela chegando na tela (Source/Interface/ProvaGamerAbre.h). So esta nao repete.

A secreta, a do TCC e as duas provas finais acompanham a luta, com uma parte para cada fase dela: a duracao das partes sai do
Assets/Attacks/<chefe>/fases.json (e do fases-semestre.json e do fases-final.json), e quem muda a de uma fase gera a musica de novo.

A partitura de cada uma e o Ferramentas/musicas/<nome>.py; os instrumentos, a escrita das notas e a mesa de som
ficam ao lado. Nenhum som e gravado: tudo sai de conta. Precisa do numpy e do ffmpeg.

Uso:  python3 Ferramentas/gerar_musicas.py [--em pasta] [selecao batalha prova_dificil prova_final secreta tcc fase_final
                                              convite_gamer abertura_gamer]
"""

import argparse
import importlib
import os
import subprocess
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(RAIZ, 'Ferramentas'))

MUSICAS = ('selecao', 'batalha', 'prova_dificil', 'prova_final', 'secreta', 'tcc', 'fase_final', 'convite_gamer', 'abertura_gamer')
QUALIDADE = '5'   # do Vorbis: uns 160 kb/s


def gravar(destino, som, taxa, partes):
    """
    O .ogg, pelo ffmpeg. Sem data nem nome do programa: a mesma partitura da o mesmo arquivo. 'partes': os segundos
    em que comecam as fases da luta e o ultimo acorde, que vao escritos nele (tests/test_arquivos_de_dados.cpp os
    confere com as fases).
    """
    comando = ['ffmpeg', '-v', 'error', '-y', '-f', 'f32le', '-ar', str(taxa), '-ac', '2', '-i', '-',
               '-c:a', 'libvorbis', '-q:a', QUALIDADE, '-map_metadata', '-1', '-fflags', '+bitexact',
               '-flags:a', '+bitexact', '-serial_offset', '1']
    if partes:
        comando += ['-metadata', 'PARTES=' + ' '.join(f'{s:.3f}' for s in partes)]
    subprocess.run(comando + [destino], input=som.astype('<f4').tobytes(), check=True)


def main():
    leitor = argparse.ArgumentParser(description='Gera as musicas do jogo.')
    leitor.add_argument('musicas', nargs='*', help='quais (sem nenhuma, todas): ' + ', '.join(MUSICAS))
    leitor.add_argument('--em', default=os.path.join(RAIZ, 'Assets', 'Sounds'), help='a pasta de destino')
    pedido = leitor.parse_args()
    for nome in pedido.musicas:
        if nome not in MUSICAS:
            leitor.error(f'nao ha a musica {nome!r}; ha: ' + ', '.join(MUSICAS))
    for nome in pedido.musicas or MUSICAS:
        partitura = importlib.import_module(f'musicas.{nome}')
        m = partitura.compor()
        som = partitura.acabamento(m)
        destino = os.path.join(pedido.em, partitura.ARQUIVO)
        gravar(destino, som, 44100, [m.segundos(compasso * 16) for compasso in m.partes])
        print(f'{destino}: {m.duracao:.1f} s, {os.path.getsize(destino) / 1e6:.1f} MB')


if __name__ == '__main__':
    main()
