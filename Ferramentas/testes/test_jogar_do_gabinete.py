"""O jogar.sh do gabinete: reabre o jogo que cai, sem insistir sem freio. O jogo aqui e um script que
sai com os codigos pedidos, e o sleep so anota quanto esperaria."""

import os
import shutil
import subprocess
import tempfile
import unittest

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
JOGAR = os.path.join(RAIZ, 'Ferramentas', 'pacote-gabinete', 'jogar.sh')

JOGO = '''#!/bin/sh
echo "$@" >> argumentos
echo "$SDL_VIDEODRIVER" >> telas
codigo=$(head -1 codigos)
sed -i 1d codigos
exit "${codigo:-0}"
'''


class JogarDoGabinete(unittest.TestCase):
    def setUp(self):
        self.pasta = tempfile.mkdtemp()
        self.addCleanup(shutil.rmtree, self.pasta)
        shutil.copy(JOGAR, self.pasta)
        self._programa('DPIBulletHellRe', JOGO)
        os.mkdir(os.path.join(self.pasta, 'falsos'))
        self._programa('falsos/sleep', '#!/bin/sh\necho "$1" >> esperas\n')

    def _programa(self, nome, texto):
        caminho = os.path.join(self.pasta, nome)
        with open(caminho, 'w') as f:
            f.write(texto)
        os.chmod(caminho, 0o755)

    def _linhas(self, nome):
        caminho = os.path.join(self.pasta, nome)
        if not os.path.exists(caminho):
            return []
        with open(caminho) as f:
            return f.read().splitlines()

    def _rodar(self, codigos, *argumentos):
        with open(os.path.join(self.pasta, 'codigos'), 'w') as f:
            f.writelines(f'{c}\n' for c in codigos)
        ambiente = {k: v for k, v in os.environ.items() if k != 'SDL_VIDEODRIVER'}
        ambiente.update(PATH=os.path.join(self.pasta, 'falsos') + ':' + os.environ['PATH'])
        return subprocess.run(['sh', os.path.join(self.pasta, 'jogar.sh'), *argumentos], env=ambiente,
                              timeout=30).returncode

    def test_a_saida_pedida_nao_reabre(self):
        self.assertEqual(self._rodar([0, 1]), 0)
        self.assertEqual(len(self._linhas('argumentos')), 1)
        self.assertEqual(self._linhas('Saves/quedas.log'), [])

    def test_a_queda_reabre_e_fica_anotada(self):
        self.assertEqual(self._rodar([139, 0], '--ociosidade', '30'), 0)
        self.assertEqual(self._linhas('argumentos'), ['--ociosidade 30'] * 2)
        self.assertEqual(self._linhas('esperas'), ['2'])
        self.assertIn('codigo 139', self._linhas('Saves/quedas.log')[0])

    def test_caindo_sem_parar_espera_um_minuto_mas_nao_desiste(self):
        self.assertEqual(self._rodar([139] * 7 + [0]), 0)
        self.assertEqual(self._linhas('esperas'), ['2'] * 4 + ['60'] * 3)

    def test_sem_conseguir_abrir_desiste(self):
        self.assertEqual(self._rodar([3] * 10), 3)
        self.assertEqual(len(self._linhas('argumentos')), 5)

    def test_so_abre_numa_tela_de_verdade(self):
        self._rodar([0])
        self.assertEqual(self._linhas('telas'), ['x11,wayland'])

    def test_uma_vez_nao_reabre(self):
        self.assertEqual(self._rodar([139, 0], '--uma-vez', '--ociosidade', '30'), 139)
        self.assertEqual(self._linhas('argumentos'), ['--ociosidade 30'])

    def test_os_logs_nao_crescem_sem_limite(self):
        os.mkdir(os.path.join(self.pasta, 'Saves'))
        for nome in ('jogo.log', 'quedas.log'):
            with open(os.path.join(self.pasta, 'Saves', nome), 'w') as f:
                f.write('x' * 5000001)
        self._rodar([139, 0])
        for nome in ('jogo.log', 'quedas.log'):
            self.assertLess(os.path.getsize(os.path.join(self.pasta, 'Saves', nome)), 1000)
            self.assertTrue(os.path.exists(os.path.join(self.pasta, 'Saves', nome + '.1')))


if __name__ == '__main__':
    unittest.main()
