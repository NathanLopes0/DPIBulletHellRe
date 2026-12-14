"""
Os testes do Ferramentas/base-da-mudanca.py: a partir de que commit o CI conta "o que mudou".

    python3 -B -m unittest discover -s Ferramentas/testes -v

Cada teste monta, no repositorio de mentira dos testes do batalhas-afetadas.py, a historia de um
evento (a master, a feat/modo-semestre, um passo, um merge), escolhe o ponto de partida como o
workflow escolheria e, quando importa, passa esse ponto ao batalhas-afetadas.py, para ver o que
rodaria. No fim, confere o proprio workflow: o concurrency e a lista INTEGRACAO.
"""

import sys

sys.dont_write_bytecode = True

import contextlib  # noqa: E402
import importlib.util
import io
import os
import re
import unittest

import test_batalhas_afetadas as tba

_spec = importlib.util.spec_from_file_location('base_da_mudanca',
                                               os.path.join(tba.RAIZ_DE_VERDADE, 'Ferramentas', 'base-da-mudanca.py'))
bm = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(bm)

INTEGRACAO = 'feat/modo-semestre'
REF_INTEGRACAO = f'refs/heads/{INTEGRACAO}'


class Historia(tba.RepositorioDeMentira):
    """O commit de base e a master (e a origin/master); a feat/modo-semestre sai dele."""

    def setUp(self):
        super().setUp()
        self.git('branch', '-M', 'master')
        self.git('update-ref', 'refs/remotes/origin/master', self.base)
        self.git('checkout', '-q', '-b', INTEGRACAO)

    def publicar(self, branch=INTEGRACAO):
        """O push: a origin/<branch> passa a ser o HEAD."""
        topo = self.git('rev-parse', 'HEAD')
        self.git('update-ref', f'refs/remotes/origin/{branch}', topo)
        return topo

    def mudar(self, caminho, mensagem='mudanca'):
        self.acrescentar(caminho)
        return self.commit(mensagem)

    def escolher(self, evento='push', ref=REF_INTEGRACAO, antes='', base_do_pr='', todas=''):
        avisos = []
        base, de = bm.escolher(evento, ref, antes, base_do_pr, 'master', [INTEGRACAO], todas,
                               raiz=self.raiz, avisar=avisos.append)
        return base, de, avisos

    def rodaria(self, base):
        """O que o batalhas-afetadas.py escolheria a partir da base (None: tudo)."""
        with contextlib.redirect_stdout(io.StringIO()):
            return tba.ba.main(['--todas'] if base is None else [base, 'HEAD'], raiz=self.raiz)

    def merge_de_um_passo(self, caminho):
        """Um passo sai da feat/modo-semestre, muda o caminho e volta por merge --no-ff."""
        self.git('checkout', '-q', '-b', 'feat/semestre-passo')
        self.mudar(caminho, 'passo')
        self.git('checkout', '-q', INTEGRACAO)
        self.git('-c', 'user.name=teste', 'merge', '-q', '--no-ff', '-m', 'merge', 'feat/semestre-passo')
        return self.git('rev-parse', 'HEAD')


class ABranchDeIntegracao(Historia):

    def test_compara_com_o_commit_de_antes_do_push(self):
        antes = self.mudar('Source/Curso/Semestre.cpp')
        self.publicar()
        self.mudar('Source/Curso/Aprendizados/Ritmo.cpp')
        base, de, avisos = self.escolher(antes=antes)
        self.assertEqual(base, antes)
        self.assertIn('push anterior', de)
        self.assertEqual(avisos, [])

    def test_um_merge_so_de_semestre_nao_repete_o_compartilhado_ja_testado(self):
        # O push anterior trouxe o Player (compartilhado) e ja rodou tudo.
        antes = self.mudar('Source/Actors/Player/Player.h')
        self.publicar()
        self.merge_de_um_passo('Source/Curso/Aprendizados/Ritmo.cpp')
        base, _, _ = self.escolher(antes=antes)
        self.assertEqual(base, antes)
        self.assertEqual(tba.ba.arquivos_mudados(base, 'HEAD', self.raiz), ['Source/Curso/Aprendizados/Ritmo.cpp'])
        s = self.rodaria(base)
        self.assertSoAFumacaTradicional(s)
        self.assertEqual((s['quantas_semestre'], s['semestre_inteiro']), ('26', 'true'))
        # Desde a master (o jeito de antes), o Player ainda estaria no diff e tudo rodaria.
        self.assertTudo(self.rodaria(self.base))

    def test_um_merge_que_traz_compartilhado_roda_tudo(self):
        antes = self.mudar('Source/Curso/Semestre.cpp')
        self.publicar()
        self.merge_de_um_passo('Source/Actors/Player/Player.h')
        base, _, _ = self.escolher(antes=antes)
        self.assertEqual(base, antes)
        self.assertTudo(self.rodaria(base))

    def test_um_push_com_varios_commits_conta_todos(self):
        antes = self.mudar('README.md')
        self.publicar()
        self.mudar('Source/Curso/Aprendizados/Ritmo.cpp')
        self.mudar('Source/Scenes/Battle/Battle.cpp')
        base, _, _ = self.escolher(antes=antes)
        self.assertTudo(self.rodaria(base))

    def test_um_arquivo_desconhecido_no_push_roda_tudo(self):
        antes = self.mudar('README.md')
        self.publicar()
        self.escrever('Coisa/nova.bin', 'x')
        self.commit('desconhecido')
        base, _, _ = self.escolher(antes=antes)
        self.assertTudo(self.rodaria(base))


class OConservador(Historia):
    """Quando o commit de antes nao serve, a branch inteira desde a master: nunca menos."""

    def assertDesdeAMaster(self, antes):
        base, de, avisos = self.escolher(antes=antes)
        self.assertEqual((base, de), (self.base, 'master'))
        self.assertEqual(len(avisos), 1)

    def test_branch_nova(self):
        self.mudar('Source/Actors/Player/Player.h')
        self.assertDesdeAMaster('0' * 40)

    def test_sem_commit_de_antes(self):
        self.mudar('Source/Actors/Player/Player.h')
        self.assertDesdeAMaster('')

    def test_commit_de_antes_que_nao_existe_no_clone(self):
        self.mudar('Source/Actors/Player/Player.h')
        self.assertDesdeAMaster('1234567' * 5 + '12345')

    def test_commit_de_antes_que_nao_e_ancestral(self):
        # Push forcado: o commit de antes ficou fora da historia nova.
        self.mudar('README.md')
        perdido = self.git('rev-parse', 'HEAD')
        self.git('reset', '-q', '--hard', self.base)
        self.mudar('Source/Actors/Player/Player.h')
        self.assertDesdeAMaster(perdido)

    def test_commit_de_antes_igual_ao_head(self):
        topo = self.mudar('Source/Actors/Player/Player.h')
        self.assertDesdeAMaster(topo)

    def test_o_conservador_ve_o_compartilhado_de_toda_a_branch(self):
        self.mudar('Source/Actors/Player/Player.h')
        self.mudar('Source/Curso/Aprendizados/Ritmo.cpp')
        base, _, _ = self.escolher(antes='0' * 40)
        self.assertTudo(self.rodaria(base))


class OsOutrosEventos(Historia):

    def test_push_na_master_compara_com_o_commit_de_antes(self):
        self.git('checkout', '-q', 'master')
        antes = self.mudar('README.md')
        self.mudar('Source/Actors/Player/Player.h')
        self.assertEqual(self.escolher(ref='refs/heads/master', antes=antes)[:2], (antes, 'o push anterior'))

    def test_push_forcado_na_master_roda_tudo(self):
        self.git('checkout', '-q', 'master')
        self.mudar('README.md')
        self.assertIsNone(self.escolher(ref='refs/heads/master', antes='0' * 40)[0])

    def test_um_passo_compara_com_a_branch_de_integracao(self):
        self.mudar('Source/Actors/Player/Player.h')
        saida = self.publicar()
        self.git('checkout', '-q', '-b', 'feat/semestre-passo')
        self.mudar('Source/Curso/Aprendizados/Ritmo.cpp')
        base, de, _ = self.escolher(ref='refs/heads/feat/semestre-passo', antes='0' * 40)
        self.assertEqual((base, de), (saida, INTEGRACAO))
        self.assertSoAFumacaTradicional(self.rodaria(base))

    def test_outra_branch_da_master_compara_com_a_master(self):
        self.git('checkout', '-q', '-b', 'fix/algo', 'master')
        self.mudar('README.md')
        self.assertEqual(self.escolher(ref='refs/heads/fix/algo')[:2], (self.base, 'master'))

    def test_o_pr_da_integracao_para_a_master_testa_o_conjunto(self):
        self.mudar('Source/Actors/Player/Player.h')
        self.merge_de_um_passo('Source/Curso/Aprendizados/Ritmo.cpp')
        base, de, _ = self.escolher('pull_request', 'refs/pull/1/merge', base_do_pr=self.base)
        self.assertEqual((base, de), (self.base, 'a branch de destino'))
        self.assertTudo(self.rodaria(base))

    def test_pr_com_destino_desconhecido_roda_tudo(self):
        self.assertIsNone(self.escolher('pull_request', 'refs/pull/1/merge', base_do_pr='')[0])

    def test_o_agendamento_roda_tudo(self):
        self.assertIsNone(self.escolher('schedule', 'refs/heads/master')[0])

    def test_rodar_a_mao_com_todas_roda_tudo(self):
        self.assertIsNone(self.escolher('workflow_dispatch', REF_INTEGRACAO, todas='true')[0])

    def test_rodar_a_mao_sem_todas_e_como_um_push_noutra_branch(self):
        self.git('checkout', '-q', '-b', 'fix/algo', 'master')
        self.mudar('README.md')
        self.assertEqual(self.escolher('workflow_dispatch', 'refs/heads/fix/algo', todas='false')[0], self.base)
        # Na propria master, o ultimo commit.
        self.git('checkout', '-q', 'master')
        topo = self.mudar('README.md')
        self.publicar('master')
        self.assertNotEqual(topo, self.base)
        self.assertEqual(self.escolher('workflow_dispatch', 'refs/heads/master', todas='false')[0], self.base)

    def test_a_linha_que_o_workflow_le(self):
        env = {'EVENTO': 'schedule', 'REF': 'refs/heads/master', 'PRINCIPAL': 'master'}
        with contextlib.redirect_stdout(io.StringIO()):
            self.assertEqual(bm.main(env, raiz=self.raiz), '- schedule')
            antes = self.mudar('README.md')
            self.mudar('Source/Curso/Semestre.cpp')
            env = {'EVENTO': 'push', 'REF': REF_INTEGRACAO, 'ANTES': antes, 'PRINCIPAL': 'master',
                   'INTEGRACAO': INTEGRACAO}
            base, de = bm.main(env, raiz=self.raiz).split(' ', 1)
        self.assertEqual(base, antes)
        self.assertIn('integracao', de)


class OWorkflow(unittest.TestCase):
    """O concurrency e o INTEGRACAO do .github/workflows/testes.yml andam juntos."""

    @classmethod
    def setUpClass(cls):
        with open(os.path.join(tba.RAIZ_DE_VERDADE, '.github', 'workflows', 'testes.yml'), encoding='utf-8') as f:
            cls.texto = f.read()
        cls.grupo = re.search(r'^concurrency:\n  group: (.*)\n  cancel-in-progress: true$', cls.texto, re.M).group(1)
        cls.integracao = re.search(r'^\s*INTEGRACAO: (.*)$', cls.texto, re.M).group(1).split()

    def test_cada_branch_de_integracao_tem_um_grupo_por_execucao(self):
        lista = re.search(r"fromJSON\('(\[.*?\])'\), github\.ref\)\) && github\.run_id", self.grupo)
        self.assertIsNotNone(lista, self.grupo)
        self.assertEqual(sorted(re.findall(r'"refs/heads/([^"]+)"', lista.group(1))), sorted(self.integracao))
        self.assertIn(INTEGRACAO, self.integracao)

    def test_a_master_continua_com_um_grupo_por_execucao(self):
        self.assertIn("github.ref == format('refs/heads/{0}', github.event.repository.default_branch)", self.grupo)

    def test_as_outras_branches_e_os_prs_continuam_cancelando(self):
        self.assertTrue(self.grupo.endswith('&& github.run_id || github.ref }}'), self.grupo)

    def test_o_workflow_usa_o_script(self):
        self.assertIn('python3 -B Ferramentas/base-da-mudanca.py', self.texto)
        self.assertIn('fetch-depth: 0', self.texto)


if __name__ == '__main__':
    unittest.main()
