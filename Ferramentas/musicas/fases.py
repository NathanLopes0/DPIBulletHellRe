"""
As fases de uma luta (Assets/Attacks/<chefe>/fases.json, fases-semestre.json e fases-final.json), para a musica que a acompanha: cada
parte dela dura o que dura uma fase, e o jogo poe as duas no mesmo lugar a cada troca
(Source/Scenes/Battle/MusicaDaBatalha.h).
"""

import json
import os
import re

ATAQUES = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'Assets', 'Attacks')

# Um texto entre aspas, que fica, ou um comentario, que sai.
_TEXTO_OU_COMENTARIO = re.compile(r'("(?:\\.|[^"\\])*")|//[^\n]*')


def _ler(chefe, nome):
    with open(os.path.join(ATAQUES, chefe, nome), encoding='utf-8') as arquivo:
        fases = json.loads(_TEXTO_OU_COMENTARIO.sub(lambda m: m[1] or '', arquivo.read()))
    return [fase['duracao'] for fase in fases.values()]


def duracoes(chefe, extras=0, arquivo='fases.json'):
    """
    Os segundos de cada fase, na ordem do arquivo, que e a da luta. 'extras': quantas fases a mais ela tem, no Modo
    Semestre; elas entram antes da ultima, a prova final (Source/Attacks/FasesExtras.h). 'arquivo': as fases de uma
    luta com as dela, como a prova final do semestre (fases-final.json).
    """
    sempre = _ler(chefe, arquivo)
    a_mais = _ler(chefe, 'fases-semestre.json')[:extras] if extras else []
    return sempre[:-1] + a_mais + sempre[-1:]


def andamentos(compassos, segundos):
    """[(compassos, bpm)]: quantos compassos cada parte tem, no andamento em que ela dura os segundos dela."""
    if len(compassos) != len(segundos):
        raise ValueError(f'{len(compassos)} partes para {len(segundos)} fases')
    return [(n, 240.0 * n / s) for n, s in zip(compassos, segundos)]
