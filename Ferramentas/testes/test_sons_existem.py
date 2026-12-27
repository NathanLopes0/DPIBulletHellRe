"""
Todo som que o jogo pede pelo nome existe em Assets/Sounds.

    python3 -B -m unittest discover -s Ferramentas/testes -v

Um nome errado nao quebra nada: o AudioSystem escreve no log e segue sem o som. A "FASE FINAL" da INF 216
pedia "prova_dificil.wav", que so existe em .ogg, e chegava muda.
"""

import glob
import os
import re
import unittest

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SONS = os.path.join(RAIZ, 'Assets', 'Sounds')
ONDE = (os.path.join(RAIZ, 'Source', '**', '*.cpp'), os.path.join(RAIZ, 'Source', '**', '*.h'),
        os.path.join(RAIZ, 'Assets', '**', '*.json'))

# O nome inteiro entre aspas. Os montados em pedacos ("prova" + n + ".wav") ficam de fora.
SOM = re.compile(r'"([\w-]+\.(?:wav|ogg))"')


def sons_pedidos():
    """{som: arquivos que o pedem}."""
    pedidos = {}
    for onde in ONDE:
        for caminho in glob.glob(onde, recursive=True):
            with open(caminho, encoding='utf-8') as f:
                for som in SOM.findall(f.read()):
                    pedidos.setdefault(som, set()).add(os.path.relpath(caminho, RAIZ))
    return pedidos


class SonsExistem(unittest.TestCase):
    def test_todo_som_pedido_esta_na_pasta(self):
        pedidos = sons_pedidos()
        self.assertGreater(len(pedidos), 20)  # se a busca parar de achar, o teste nao vale
        faltam = {som: sorted(quem) for som, quem in pedidos.items() if not os.path.isfile(os.path.join(SONS, som))}
        self.assertEqual({}, faltam)


if __name__ == '__main__':
    unittest.main()
