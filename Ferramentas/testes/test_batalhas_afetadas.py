"""
Os testes do Ferramentas/batalhas-afetadas.py: a escolha das duas linhas de base.

    python3 -B -m unittest discover -s Ferramentas/testes -v

(O -B nao deixa o Python escrever __pycache__ dentro do repositorio.)

Cada teste monta um repositorio git de mentira num diretorio temporario - umas materias, umas
batalhas gravadas, uns arquivos de Source/ com os #include e os nomes que importam, e a
linha-de-base-semestre.sh de verdade (a lista das lutas vem dela) -, faz um commit com a mudanca e
roda o script entre os dois commits. Nada do repositorio de verdade e lido nem escrito, alem de
copiar aquele script.
"""

import sys

sys.dont_write_bytecode = True   # o batalhas-afetadas.py, carregado abaixo, nao deixa __pycache__

import contextlib  # noqa: E402
import importlib.util
import io
import os
import shutil
import subprocess
import tempfile
import unittest

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ_DE_VERDADE = os.path.dirname(os.path.dirname(AQUI))

_spec = importlib.util.spec_from_file_location('batalhas_afetadas',
                                               os.path.join(RAIZ_DE_VERDADE, 'Ferramentas', 'batalhas-afetadas.py'))
ba = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(ba)

MATERIAS = '{"materias": [{"codigo": "INF110", "chefe": "andre"}, {"codigo": "INF213", "chefe": "salles"}]}\n'
TRADICIONAIS = [f'b{i}_{m}_{j}' for i in '01' for m in 'ND' for j in '12'] + ['tcc_INF110', 'tcc_INF213']
# A materia de cada etapa das sementes 1 e 7 (a c7_e4 herda a da s7_e4; as outras de combo, as de conexao e a d3_e4
# nao tem gravada, e a materia delas fica desconhecida).
PLANO = {('1', k): ('INF110' if int(k) % 2 else 'INF213') for k in '12345678'}
PLANO.update({('7', k): ('INF213' if int(k) % 2 else 'INF110') for k in '12345678'})
DUPLAS = [('1', '2'), ('7', '3'), ('1', '6'), ('7', '8')]
SEM_GRAVADA = {'c8_e4', 'c17_e4', 'c46_e4', 'c41_e4', 'c9_e4', 'c20_e8', 'c2_e8', 'c23_e3', 'c3_e4', 'c3_e6', 'c9_e6',
               'd3_e4'}


def lutas_da_materia(codigo):
    """As lutas do semestre das sementes 1 e 7 em que a materia cai, sozinho e em dupla."""
    lutas = {f's{se}_e{k}_{j}' for (se, k), m in PLANO.items() if m == codigo
             for j in ('sem', 'com') if not (k == '1' and j == 'com')}
    return lutas | {f'd{se}_e{k}' for se, k in DUPLAS if PLANO[(se, k)] == codigo}


FONTES = {
    # as portas: quem fora do semestre o usa, guardado
    'Source/Motor/Game.h': '#include "../Curso/Semestre.h"\nclass Game { bool EmSemestre() const; };\n',
    'Source/Motor/Game.cpp': '#include "Game.h"\nbool Game::EmSemestre() const { return false; }\n',
    'Source/Scenes/Battle/Battle.cpp': '#include "AprendizadosEmCampo.h"\n#include "../../Motor/Game.h"\n'
                                       'void Luta() { /* so com EmSemestre() */ }\n',
    'Source/Scenes/Battle/TelaDoResultado.cpp': '#include "../../Motor/Game.h"\n'
                                                'void Fim(Game& g) { if (g.EmSemestre()) {} }\n',
    # o semestre
    'Source/Curso/Aprendizados/Ritmo.h': 'namespace Aprendizados { int Recarga(); }\n',
    'Source/Curso/Aprendizados/Ritmo.cpp': '#include "Ritmo.h"\nint Aprendizados::Recarga() { return 1; }\n',
    'Source/Curso/Semestre.h': '#include "Aprendizados/Ritmo.h"\nnamespace Semestre { struct Andamento {}; }\n',
    'Source/Curso/Semestre.cpp': '#include "Semestre.h"\n',
    'Source/Scenes/Battle/AprendizadosEmCampo.h': '#include "../../Curso/Aprendizados/Ritmo.h"\n'
                                                  'class AprendizadosEmCampo {};\n',
    'Source/Scenes/Battle/AprendizadosEmCampo.cpp': '#include "AprendizadosEmCampo.h"\n#include "PoderesDoAluno/Campo.h"\n',
    'Source/Scenes/Battle/PoderesDoAluno/Campo.h': '#include "../../../Actors/Player/Player.h"\n',
    'Source/Scenes/Battle/PoderesDoAluno/Turing.cpp': '#include "Campo.h"\nint Fita() { return 0; }\n',
    'Source/Scenes/TelaDoSemestre.cpp': '#include "../Motor/Game.h"\nvoid Tela() {}\n',
    # o compartilhado
    'Source/Actors/Player/Player.h': 'class Player { void Impulsionar(float s); };\n',
    'Source/Actors/Player/Player.cpp': '#include "Player.h"\n// O Modo Semestre usa o Impulsionar: so o comentario cita.\n'
                                       'void Player::Impulsionar(float) {}\n',
    'Source/Regras/Nota.cpp': 'float Nota() { return 0; }\n',
    'Source/Actors/Teachers/Bosses/Salles.cpp': '#include "../../../Attacks/Fila.h"\n',
    'Source/Attacks/Fila.h': 'struct Fila {};\n',
}

CMAKE = ('cmake_minimum_required(VERSION 3.26)\nset(CMAKE_CXX_STANDARD 17)\nadd_executable(DPIBulletHellRe\n'
         '        Source/Motor/Game.cpp\n        Source/Scenes/Battle/PoderesDoAluno/Turing.cpp\n)\n')


class RepositorioDeMentira(unittest.TestCase):
    """Um repositorio git com um commit de base; cada teste muda arquivos e compara com ele."""

    def setUp(self):
        self.raiz = tempfile.mkdtemp(prefix='batalhas-afetadas-')
        self.addCleanup(shutil.rmtree, self.raiz, ignore_errors=True)
        self.escrever('Assets/materias.json', MATERIAS)
        self.escrever('Assets/semestre.json', '{"grupos": []}\n')
        self.escrever('CMakeLists.txt', CMAKE)
        self.escrever('README.md', '# jogo\n')
        for n in TRADICIONAIS:
            self.escrever(f'Ferramentas/linha-de-base/{n}.txt', 'FIM nota=70\n')
        for (s, k), materia in PLANO.items():
            for jeito in ('sem', 'com'):
                if k == '1' and jeito == 'com':
                    continue
                self.escrever(f'Ferramentas/linha-de-base-semestre/s{s}_e{k}_{jeito}.txt',
                              f'ETAPA {k} materia={materia} nivel=normal agravante=0 aprendizados=\nFIM nota=70\n')
        os.makedirs(os.path.join(self.raiz, 'Ferramentas'), exist_ok=True)
        shutil.copy(os.path.join(RAIZ_DE_VERDADE, 'Ferramentas', 'linha-de-base-semestre.sh'),
                    os.path.join(self.raiz, 'Ferramentas', 'linha-de-base-semestre.sh'))
        for caminho, texto in FONTES.items():
            self.escrever(caminho, texto)
        self.git('init', '-q')
        self.base = self.commit('base')

    def escrever(self, caminho, texto):
        alvo = os.path.join(self.raiz, caminho)
        os.makedirs(os.path.dirname(alvo), exist_ok=True)
        with open(alvo, 'w', encoding='utf-8', newline='\n') as f:
            f.write(texto)

    def acrescentar(self, caminho, texto='// mudou\n'):
        with open(os.path.join(self.raiz, caminho), 'a', encoding='utf-8', newline='\n') as f:
            f.write(texto)

    def git(self, *args):
        return subprocess.run(['git', '-c', 'user.name=teste', '-c', 'user.email=teste@exemplo.invalid',
                               '-c', 'commit.gpgsign=false', *args], cwd=self.raiz, check=True,
                              capture_output=True, text=True).stdout.strip()

    def commit(self, mensagem):
        self.git('add', '-A')
        self.git('commit', '-q', '--allow-empty', '-m', mensagem)
        return self.git('rev-parse', 'HEAD')

    def escolha(self):
        """Commita a mudanca e roda o script entre a base e ela: (saidas, relatorio)."""
        self.commit('mudanca')
        relatorio = io.StringIO()
        with contextlib.redirect_stdout(relatorio):
            saidas = ba.main([self.base, 'HEAD'], raiz=self.raiz)
        return saidas, relatorio.getvalue()

    # O que cada linha de base roda, em poucas palavras.
    def assertSoAFumacaTradicional(self, s):
        self.assertEqual((s['so'], s['quantas']), ('^(b0_N_1)$', '1'))
        self.assertEqual(s['parado'], 'false')

    def assertTudo(self, s):
        self.assertEqual((s['so'], s['quantas'], s['parado']), ('.', str(len(TRADICIONAIS)), 'true'))
        self.assertEqual((s['so_semestre'], s['quantas_semestre'], s['semestre_inteiro']), ('.', '47', 'true'))

    def assertNada(self, s):
        self.assertEqual((s['quantas'], s['quantas_semestre'], s['parado'], s['semestre_inteiro']),
                         ('0', '0', 'false', 'false'))


class OQueSoOSemestreExecuta(RepositorioDeMentira):

    def test_uma_regra_dos_aprendizados_roda_o_semestre_e_nao_as_tradicionais(self):
        self.acrescentar('Source/Curso/Aprendizados/Ritmo.cpp')
        s, rel = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual((s['so_semestre'], s['quantas_semestre'], s['semestre_inteiro']), ('.', '47', 'true'))
        self.assertIn('semestre   Source/Curso/Aprendizados/Ritmo.cpp', rel)

    def test_a_pasta_no_lugar_do_aprendizados_de_antes_roda_so_o_semestre(self):
        # A refatoracao que trocou o Aprendizados.cpp/.h pela pasta: apagar os dois, criar a pasta e
        # trocar a lista de fontes do CMake nao faz rodar as tradicionais.
        lista = '        Source/Scenes/Battle/PoderesDoAluno/Turing.cpp\n'
        self.escrever('Source/Curso/Aprendizados.h', 'namespace Aprendizados {}\n')
        self.escrever('Source/Curso/Aprendizados.cpp', '#include "Aprendizados.h"\n')
        self.escrever('CMakeLists.txt', CMAKE.replace(lista, lista + '        Source/Curso/Aprendizados.cpp\n'))
        self.base = self.commit('o arquivo unico de antes')
        for velho in ('Source/Curso/Aprendizados.h', 'Source/Curso/Aprendizados.cpp'):
            os.remove(os.path.join(self.raiz, velho))
        self.escrever('Source/Curso/Aprendizados/Catalogo.cpp', '#include "Catalogo.h"\n')
        self.escrever('CMakeLists.txt',
                      CMAKE.replace(lista, lista + '        Source/Curso/Aprendizados/Catalogo.cpp\n'))
        s, rel = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual((s['so_semestre'], s['quantas_semestre'], s['semestre_inteiro']), ('.', '47', 'true'))
        self.assertIn('semestre   Source/Curso/Aprendizados.cpp', rel)

    def test_um_poder_do_aluno_roda_o_semestre_e_nao_as_tradicionais(self):
        self.acrescentar('Source/Scenes/Battle/PoderesDoAluno/Turing.cpp')
        s, _ = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual((s['quantas_semestre'], s['semestre_inteiro']), ('47', 'true'))

    def test_o_semestre_json_roda_as_lutas_do_semestre(self):
        self.acrescentar('Assets/semestre.json', '\n')
        s, _ = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual((s['so_semestre'], s['quantas_semestre'], s['semestre_inteiro']), ('.', '47', 'true'))

    def test_as_fases_extras_de_um_professor_rodam_so_as_lutas_dele_no_semestre(self):
        # O fases-semestre.json fica na pasta do professor, mas o jogo de sempre nao o le.
        self.escrever('Assets/Attacks/salles/fases-semestre.json', '{}\n')
        s, rel = self.escolha()
        self.assertSoAFumacaTradicional(s)
        da_materia = lutas_da_materia('INF213')
        self.assertEqual(s['so_semestre'], ba._so(da_materia | SEM_GRAVADA))
        self.assertEqual(s['semestre_inteiro'], 'true')
        self.assertIn('semestre   Assets/Attacks/salles/fases-semestre.json', rel)

    def test_as_fases_da_prova_final_nao_rodam_batalha_tradicional_nenhuma_alem_da_fumaca(self):
        self.escrever('Assets/Attacks/ferreira/fases-final.json', '{}\n')
        s, rel = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual(s['semestre_inteiro'], 'true')
        self.assertIn('semestre   Assets/Attacks/ferreira/fases-final.json', rel)

    def test_uma_tela_do_semestre_roda_o_semestre_inteiro_e_a_fumaca(self):
        self.acrescentar('Source/Scenes/TelaDoSemestre.cpp')
        s, rel = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual((s['so_semestre'], s['quantas_semestre'], s['semestre_inteiro']),
                         ('^(s1_e2_com)$', '1', 'true'))
        self.assertIn('so olhando', rel)   # o desenho fica sem cobertura automatica, e o relatorio diz

    def test_a_exclusividade_cai_se_alguem_de_fora_passa_a_usar_o_semestre(self):
        # Um arquivo compartilhado que nao esta nas PORTAS passa a chamar o semestre (num commit ja
        # testado); depois disso, mexer num poder nao pode mais pular as tradicionais.
        self.escrever('Source/Regras/Nota.cpp', '#include "../Curso/Aprendizados/Ritmo.h"\n'
                                                'float Nota() { return Aprendizados::Recarga(); }\n')
        self.base = self.commit('Nota passa a usar o semestre')
        self.acrescentar('Source/Scenes/Battle/PoderesDoAluno/Turing.cpp')
        s, rel = self.escolha()
        self.assertTudo(s)
        self.assertIn('Source/Regras/Nota.cpp o usa e nao esta nas PORTAS', rel)

    def test_um_comentario_que_cita_o_semestre_nao_derruba_a_exclusividade(self):
        # O Player.cpp de mentira cita "Modo Semestre" num comentario; o portao nao conta comentario.
        self.assertNotIn('Source/Actors/Player/Player.cpp', ba.Repositorio(self.raiz).usam_o_semestre())


class OCompartilhado(RepositorioDeMentira):

    def test_battle_cpp_roda_tudo(self):
        self.acrescentar('Source/Scenes/Battle/Battle.cpp')
        s, _ = self.escolha()
        self.assertTudo(s)

    def test_game_cpp_nao_pula_as_tradicionais(self):
        self.acrescentar('Source/Motor/Game.cpp')
        s, _ = self.escolha()
        self.assertTudo(s)

    def test_um_arquivo_misto_nao_e_do_semestre(self):
        # A TelaDoResultado tem caminhos do semestre, mas e da luta de sempre tambem.
        self.acrescentar('Source/Scenes/Battle/TelaDoResultado.cpp')
        s, _ = self.escolha()
        self.assertTudo(s)

    def test_o_player_mudado_num_passo_do_semestre_continua_compartilhado(self):
        self.acrescentar('Source/Actors/Player/Player.cpp')
        self.acrescentar('Source/Scenes/Battle/PoderesDoAluno/Turing.cpp')
        s, _ = self.escolha()
        self.assertTudo(s)

    def test_um_professor_roda_as_dele_nas_duas_linhas_de_base(self):
        self.escrever('Assets/Attacks/salles/fila.json', '{}\n')
        s, _ = self.escolha()
        self.assertEqual(s['so'], '^(b1_D_1|b1_D_2|b1_N_1|b1_N_2|tcc_INF213)$')
        self.assertEqual(s['parado'], 'true')    # o Salles esta no portao do piloto parado
        da_materia = lutas_da_materia('INF213')
        self.assertEqual(PLANO[('7', '4')], 'INF110')   # a c7_e4 e do Andre, e nao entra
        self.assertEqual(s['so_semestre'], ba._so(da_materia | SEM_GRAVADA))
        self.assertEqual(s['semestre_inteiro'], 'false')


class OQueNaoEntraNoJogo(RepositorioDeMentira):

    def test_so_documentacao_nao_roda_linha_de_base(self):
        self.escrever('Licencas/CREDITOS.txt', 'creditos\n')
        self.acrescentar('README.md')
        self.escrever('Documentacao/requisitos.md', '# nada\n')
        s, _ = self.escolha()
        self.assertNada(s)

    def test_so_testes_nao_rodam_linha_de_base(self):
        self.escrever('tests/test_aprendizados.cpp', '// teste\n')
        self.escrever('Ferramentas/testes/test_x.py', '# teste\n')
        s, _ = self.escolha()
        self.assertNada(s)

    def test_uma_gravada_do_semestre_roda_so_ela(self):
        self.acrescentar('Ferramentas/linha-de-base-semestre/s1_e2_com.txt', 'q\n')
        s, _ = self.escolha()
        self.assertEqual((s['quantas'], s['so_semestre'], s['quantas_semestre']), ('0', '^(s1_e2_com)$', '1'))

    def test_a_conferencia_dos_desenhos_roda_a_fumaca_do_semestre(self):
        # O passo dela no workflow roda com qualquer luta do semestre: uma basta para ela rodar.
        self.escrever('Ferramentas/desenhos-no-lugar.sh', 'echo mudou\n')
        s, _ = self.escolha()
        self.assertEqual((s['quantas'], s['so_semestre'], s['quantas_semestre']), ('0', '^(s1_e2_com)$', '1'))


class OConservador(RepositorioDeMentira):

    def test_um_arquivo_desconhecido_roda_tudo(self):
        self.escrever('Ferramentas/coisa-nova.sh', 'echo oi\n')
        s, rel = self.escolha()
        self.assertTudo(s)
        self.assertIn('TUDO       Ferramentas/coisa-nova.sh', rel)

    def test_o_cmake_que_acrescenta_um_poder_roda_o_semestre(self):
        self.escrever('CMakeLists.txt', CMAKE.replace(
            '        Source/Scenes/Battle/PoderesDoAluno/Turing.cpp\n',
            '        Source/Scenes/Battle/PoderesDoAluno/Turing.cpp\n'
            '        Source/Scenes/Battle/PoderesDoAluno/Kleene.cpp\n'))
        s, rel = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual(s['quantas_semestre'], '47')
        self.assertIn('Kleene.cpp (entrou ou saiu do CMakeLists.txt)', rel)

    def test_o_cmake_que_tira_um_arquivo_compartilhado_roda_tudo(self):
        # O Game.cpp nao muda, mas sai do jogo: conta como mudado.
        self.escrever('CMakeLists.txt', CMAKE.replace('        Source/Motor/Game.cpp\n', ''))
        s, _ = self.escolha()
        self.assertTudo(s)

    def test_o_cmake_fora_da_lista_de_fontes_roda_tudo(self):
        self.escrever('CMakeLists.txt', CMAKE.replace('CMAKE_CXX_STANDARD 17', 'CMAKE_CXX_STANDARD 20'))
        s, rel = self.escolha()
        self.assertTudo(s)
        self.assertIn('fora da lista de fontes', rel)

    def test_o_icone_do_windows_roda_so_a_fumaca(self):
        self.escrever('CMakeLists.txt', CMAKE.replace(
            'add_executable(DPIBulletHellRe\n',
            'add_executable(DPIBulletHellRe\n        Ferramentas/icone/icone.rc\n'))
        s, rel = self.escolha()
        self.assertSoAFumacaTradicional(s)
        self.assertEqual(s['quantas_semestre'], '1')
        self.assertIn('fumaca     Ferramentas/icone/icone.rc (entrou ou saiu do CMakeLists.txt)', rel)

    def test_todas_pedidas_roda_tudo(self):
        with contextlib.redirect_stdout(io.StringIO()):
            s = ba.main(['--todas'], raiz=self.raiz)
        self.assertTudo(s)


class AsContasPuras(unittest.TestCase):

    def test_fontes_do_cmake(self):
        diff = ('--- a/CMakeLists.txt\n+++ b/CMakeLists.txt\n@@ -3,0 +4 @@\n'
                '+        Source/Curso/Novo.cpp\r\n-        tests/test_velho.cpp\n')
        self.assertEqual(ba.fontes_do_cmake(diff), ['Source/Curso/Novo.cpp', 'tests/test_velho.cpp'])
        self.assertIsNone(ba.fontes_do_cmake(diff + '+set(ALGO 1)\n'))
        self.assertEqual(ba.fontes_do_cmake(''), [])

    def test_os_arquivos_do_semestre(self):
        for sim in ('Source/Curso/Aprendizados.h', 'Source/Curso/Aprendizados/Catalogo.h',
                    'Source/Curso/Aprendizados/Poderes/INF213.cpp', 'Source/Curso/Aprendizados/Previas/Previa.cpp',
                    'Source/Scenes/Battle/PoderesDoAluno/Campo.cpp', 'Assets/semestre.json',
                    'Source/Interface/QuadroDoSemestre.cpp', 'Assets/Attacks/vitor/fases-semestre.json'):
            self.assertTrue(ba.do_semestre(sim), sim)
        for nao in ('Source/Motor/Game.cpp', 'Source/Scenes/Battle/Battle.cpp', 'Source/Curso/Materias.cpp',
                    'Source/Scenes/EscolhaDaDificuldade.cpp', 'Assets/materias.json',
                    'Assets/Attacks/vitor/fases.json'):
            self.assertFalse(ba.do_semestre(nao), nao)


class ORepositorioDeVerdade(unittest.TestCase):
    """O portao das PORTAS no codigo de agora: se falhar, um arquivo de fora passou a usar o semestre
    (ou deixou de usar) e a lista PORTAS precisa ser conferida."""

    def test_as_portas_batem_com_o_codigo(self):
        usos = ba.Repositorio(RAIZ_DE_VERDADE).usam_o_semestre()
        self.assertEqual(sorted(usos - set(ba.PORTAS)), [], 'usam o semestre e nao estao nas PORTAS')
        self.assertEqual(sorted(set(ba.PORTAS) - usos), [], 'estao nas PORTAS e nao usam mais o semestre')


if __name__ == '__main__':
    unittest.main()
