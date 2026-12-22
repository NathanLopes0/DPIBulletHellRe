"""
Nenhum poder do aluno tapa uma constante da regra dele.

    python3 -B -m unittest discover -s Ferramentas/testes -v

Os .cpp de Source/Scenes/Battle/PoderesDoAluno/ trazem as constantes da regra com "using namespace
Aprendizados::X". Uma constante de mesmo nome declarada no .cpp vale no lugar dela, sem aviso do
compilador: a regressao (INF 425) guardava um lugar do professor a cada 12 s (o passo do tracejado,
em px) em vez de a cada 0,1 s, e o poder nunca agia.
"""

import glob
import os
import re
import unittest

RAIZ = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
REGRAS = os.path.join(RAIZ, 'Source', 'Curso', 'Aprendizados', 'Poderes', '*.h')
PODERES = os.path.join(RAIZ, 'Source', 'Scenes', 'Battle', 'PoderesDoAluno', '*.cpp')

CONSTANTE = re.compile(r'^\s*(?:static\s+)?constexpr\s+[\w:<>, ]+?\s+(k\w+)\s*[={\[(]', re.M)


def ler(caminho):
    with open(caminho, encoding='utf-8') as f:
        return f.read()


def constantes_das_regras(texto):
    """{namespace: constantes} de um .h de regras: cada poder e um namespace dentro de Aprendizados."""
    saida = {}
    partes = re.split(r'^    namespace (\w+) \{', texto, flags=re.M)
    for nome, corpo in zip(partes[1::2], partes[2::2]):
        # O fim do namespace e a chave na coluna dele.
        saida.setdefault(nome, set()).update(CONSTANTE.findall(re.split(r'^    \}', corpo, flags=re.M)[0]))
    return saida


def tapadas(cpp, regras):
    """As constantes do .cpp com o nome de uma das regras que ele traz com "using namespace"."""
    daqui = set(CONSTANTE.findall(cpp))
    return sorted({k for usado in re.findall(r'using namespace Aprendizados::(\w+);', cpp)
                   for k in daqui & regras.get(usado, set())})


class ConstanteTapada(unittest.TestCase):
    def test_acha_a_constante_tapada(self):
        regras = constantes_das_regras('namespace Aprendizados {\n'
                                       '    namespace Regressao {\n'
                                       '        constexpr float kPasso = 0.1f;\n'
                                       '    }\n'
                                       '    namespace Outlier {\n'
                                       '        constexpr float kAlcance = 90.0f;\n'
                                       '    }\n'
                                       '}\n')
        self.assertEqual(regras, {'Regressao': {'kPasso'}, 'Outlier': {'kAlcance'}})
        usa = '    using namespace Aprendizados::Regressao;\n'
        self.assertEqual(tapadas(usa + '    constexpr float kPasso = 12.0f;\n', regras), ['kPasso'])
        self.assertEqual(tapadas(usa + '    constexpr float kPassoDoTraco = 12.0f;\n', regras), [])
        # A de outro poder, que o .cpp nao traz, nao conta.
        self.assertEqual(tapadas(usa + '    constexpr float kAlcance = 3.0f;\n', regras), [])

    def test_nenhum_poder_tapa_a_constante_da_regra(self):
        regras = {}
        for h in glob.glob(REGRAS):
            for nome, ks in constantes_das_regras(ler(h)).items():
                regras.setdefault(nome, set()).update(ks)
        arquivos = sorted(glob.glob(PODERES))
        # Se as pastas mudarem de lugar, o teste tem de avisar em vez de passar vazio.
        self.assertGreater(len(regras), 50)
        self.assertGreater(len(arquivos), 50)
        for c in arquivos:
            with self.subTest(arquivo=os.path.basename(c)):
                self.assertEqual(tapadas(ler(c), regras), [])


if __name__ == '__main__':
    unittest.main()
