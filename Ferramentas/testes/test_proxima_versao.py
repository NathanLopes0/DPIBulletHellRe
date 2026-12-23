"""
Os testes do Ferramentas/proxima-versao.py: que numero a versao de teste ganha.

    python3 -B -m unittest discover -s Ferramentas/testes -v
"""

import importlib.util
import os
import unittest

_spec = importlib.util.spec_from_file_location(
    'proxima_versao', os.path.join(os.path.dirname(__file__), '..', 'proxima-versao.py'))
pv = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(pv)


class ProximaVersao(unittest.TestCase):
    def depois_de(self, texto, *titulos, grande=1):
        return pv.escrever(pv.proxima(pv.ler(texto)[0], titulos, grande))

    def test_a_publicada_ainda_com_o_commit_vira_1_0(self):
        self.assertEqual(self.depois_de('d5787b5\n23/12/2026 13:29\njogo: 27008540\n', 'feat(x): y'), '1.0')
        # Um commit so de algarismos nao e um numero de versao.
        self.assertIsNone(pv.ler('1234567\n')[0])

    def test_novidade_sobe_o_segundo_e_zera_o_terceiro(self):
        self.assertEqual(self.depois_de('1.1.3\n', 'fix(a): b', 'feat(c): d', 'merge(c): d'), '1.2')
        self.assertEqual(self.depois_de('1.9\n', 'feat: d'), '1.10')

    def test_correcao_sobe_o_terceiro(self):
        self.assertEqual(self.depois_de('1.1\n', 'fix(a): b', 'merge(a): b'), '1.1.1')
        self.assertEqual(self.depois_de('1.1.1\n', 'docs: a feat de ontem'), '1.1.2')

    def test_mudanca_grande_sobe_o_primeiro(self):
        self.assertEqual(self.depois_de('1.4.2\n', 'fix(a): b', grande=2), '2.0')
        self.assertEqual(self.depois_de('2.0\n', 'fix(a): b', grande=2), '2.0.1')

    def test_o_mesmo_commit_fica_com_o_numero(self):
        self.assertEqual(self.depois_de('1.1.1\n'), '1.1.1')

    def test_le_o_commit_do_versao_txt(self):
        self.assertEqual(pv.ler('1.2\r\n23/12/2026 14:00\r\ncommit: d5787b5\r\njogo: 1\r\n'), ((1, 2, 0), 'd5787b5'))


if __name__ == '__main__':
    unittest.main()
