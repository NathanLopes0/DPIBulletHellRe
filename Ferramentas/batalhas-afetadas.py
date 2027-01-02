#!/usr/bin/env python3
"""
O QUE UMA MUDANCA PODE TER MEXIDO, NAS DUAS LINHAS DE BASE.

Rodar as 89 batalhas tradicionais leva meia hora; uma mudanca na criacao de personagem nao mexe na
nota de nenhuma, uma num professor so mexe nas dele, e uma que so o Modo Semestre executa nao mexe
em nenhuma delas. Este script le os arquivos que mudaram entre dois commits e diz o que rodar - e
por que - em cada linha de base:

    python3 Ferramentas/batalhas-afetadas.py BASE [TOPO]      # TOPO padrao: HEAD
    python3 Ferramentas/batalhas-afetadas.py --todas          # tudo
    python3 -B -m unittest discover -s Ferramentas/testes     # os testes deste script

  a tradicional  Ferramentas/linha-de-base.sh, as 89 batalhas, b<i>_<N|D>_<1|2> e tcc_<codigo>
  a do semestre  Ferramentas/linha-de-base-semestre.sh, as 47 lutas, s<semente>_e<etapa>_<sem|com>,
                 c<semente>_e<etapa> e d<semente>_e<etapa>
  o semestre     Ferramentas/semestre-inteiro.sh: as oito provas seguidas, com as telas entre elas e a
  inteiro        escolha do aprendizado, que a linha de base do semestre pula (--etapa)

Sai um relatorio legivel e, com --github, as saidas do passo do GitHub Actions (em $GITHUB_OUTPUT):

    so, quantas            o SO= e quantas batalhas da linha-de-base.sh (quantas 0: nao roda)
    parado                 "true" se o portao do piloto parado (parado-reprova.sh) deve rodar
    so_semestre,           o SO= e quantas lutas da linha-de-base-semestre.sh (quantas 0: nao roda)
    quantas_semestre
    semestre_inteiro       "true" se o semestre-inteiro.sh deve rodar

AS REGRAS, de cada arquivo mudado (as escolhas de todos se somam):

  tudo       o que pode mexer em qualquer luta das duas: o motor, as regras, o jogador, a batalha, os
             projeteis, o materias.json, o CMake fora da lista de fontes, e todo arquivo que nao cai
             numa regra abaixo. Na duvida, tudo: errar para mais so custa tempo.
  semestre   o que so o Modo Semestre executa (SEMESTRE, abaixo, com o porque de cada um): as lutas
             do semestre, o semestre inteiro e UMA batalha tradicional, para ver o jogo abrir.
             Nenhuma das 89 alem dessa. Vale enquanto o portao das PORTAS passa (abaixo). O
             fases-semestre.json de um professor (as fases extras dele) roda so as lutas do semestre em
             que a materia dele cai.
  tela do    as telas e o desenho do semestre (SEMESTRE_TELAS): o semestre inteiro, que passa por
  semestre   elas, e a fumaca das duas linhas de base. Nao mexem na nota de luta nenhuma.
  professor  Assets/Attacks/<chefe>/, Assets/Teachers/DPIBH<Chefe>..., a classe dele em
             Source/Actors/Teachers/Bosses/, ou um arquivo de Source/ que so a classe dele inclui
             (seguindo os #include, tambem por meio de outros ataques): as quatro batalhas da materia
             dele (Normal e Dificil, solo e dupla), o TCC com ele de orientador e, no semestre, as
             lutas em que a materia dele cai (a linha ETAPA da gravada diz qual) e as que nao tem
             gravada. O Hugo e o TCC: as quatro dele e o TCC com cada orientador.
  gravada    uma gravada de Ferramentas/linha-de-base/ ou de Ferramentas/linha-de-base-semestre/:
             a propria luta. O script de uma linha de base: ela toda.
  fumaca     o que aparece em jogo mas nao mexe na nota - a personagem, as telas fora da batalha,
             a interface, as imagens e os sons, e o proprio CI: UMA luta de cada linha de base.
  nenhuma    o que nem entra no jogo: documentacao, testes, os scripts em Python, a configuracao do
             Claude Code.

O CMakeLists.txt: se a mudanca nele so acrescenta ou tira linhas de arquivo-fonte das listas, cada
arquivo acrescentado ou tirado conta como mudado (um arquivo que entra ou sai do jogo muda o jogo,
mesmo sem mudar ele mesmo); qualquer outra linha, tudo.

O PORTAO DAS PORTAS. Um arquivo do semestre so e "so do semestre" se ninguem de fora dele o usa sem
estar guardado pelo semestre. A cada execucao, o script procura em Source/ quem fora da lista
SEMESTRE cita um nome do semestre no codigo (Semestre, Aprendizad..., PoderesDoAluno; comentarios
nao contam) ou inclui um arquivo dele, e compara com PORTAS: os arquivos de fora que o usam, cada um
conferido a mao e com o porque. Apareceu um que nao esta la, o semestre deixa de ser exclusivo
(tudo) ate alguem conferir a guarda dele e o por em PORTAS.

O que fica sem cobertura automatica: o desenho (o CI so ve que nao quebra, nao que ficou certo) e a
entrada do semestre no menu (EscolhaDaDificuldade), que a simulacao pula (--semestre comeca na tela
do semestre). E o que a guarda de uma PORTA deixar escapar numa mudanca dela mesma: por isso cada
push na branch que junta os passos (a feat/modo-semestre) compara com a master e roda tudo.

O "chefe" de cada materia em Assets/materias.json e o nome da pasta dela em Assets/Attacks/ e o
comeco do nome do arquivo da classe (ferreira -> FerreiraFisica.cpp).
"""

import json
import os
import re
import subprocess
import sys

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FUMACA = 'b0_N_1'               # a batalha de fumaca: a primeira materia, Normal, solo
FUMACA_SEMESTRE = 's1_e2_com'   # a luta de fumaca do semestre: a primeira com um aprendizado
CHEFES_DO_PARADO = {'andre', 'salles', 'ricardo', 'thiago', 'luizinho', 'vladimir', 'julio',
                    'marialucia', 'lucas', 'vitor'}   # os dez do parado-reprova.sh

# O que so o Modo Semestre executa, e o porque. Conferido em 13/12/2026 (passo 10, e de novo quando os
# aprendizados viraram uma pasta).
SEMESTRE = [
    (r'^Source/Curso/(Aprendizados|Semestre|SemestreArquivo|SemestreGuardado|SemestreGuardadoArquivo)\.(cpp|h)$',
     'as regras e o andamento do semestre: o Game guarda o andamento num optional vazio fora dele, e o'
     ' semestre.json so e lido ao comecar um (Game::ComecarSemestre). O Aprendizados.cpp/.h e o de'
     ' antes da pasta: fica aqui para o diff que o apaga'),
    (r'^Source/Curso/Aprendizados/',
     'os aprendizados (o catalogo, o caderno, as cartas, os combos e as regras e previas de cada poder):'
     ' so o semestre os chama - o Semestre, o AprendizadosEmCampo, as telas dele e o Game, guardado'),
    (r'^Source/Scenes/Battle/AprendizadosEmCampo\.(cpp|h)$',
     'os poderes na luta: a Battle so os cria com EmSemestre() e o caderno cheio'),
    (r'^Source/Scenes/Battle/PoderesDoAluno/',
     'um poder do aluno: so o AprendizadosEmCampo os cria'),
    (r'^Source/Curso/Agravantes/',
     'as regras dos agravantes (S7): so o AgravanteEmCampo as chama'),
    (r'^Source/Scenes/Battle/Agravantes/',
     'o agravante na luta: a Battle so o cria com EmSemestre(), na etapa com agravante'),
    (r'^Source/Scenes/Battle/MedidaDoSemestre\.(cpp|h)$',
     'a medida dos poderes: a Battle so a cria com EmSemestre() e --relatorio, e ela so conta'),
    (r'^Source/Aluno/HorasDoSemestre\.(cpp|h)$',
     'as horas complementares (S14): a ficha so guarda a carteira, e quem credita, cobra e aplica e o Game,'
     ' guardado'),
    (r'^Source/Scenes/Battle/MelhoriasEmCampo\.(cpp|h)$',
     'as melhorias das horas na luta: a Battle so as cria com EmSemestre(), e com quem tenha uma delas'),
    (r'^Assets/semestre\.json$',
     'as regras do semestre: so o Semestre::Carregadas as le, e so ao comecar um'),
    (r'^Assets/Attacks/[^/]+/fases-semestre\.json$',
     'as fases extras de um professor: so entram na luta se a prova do semestre as pede (IBossFactory)'),
    (r'^Assets/Attacks/[^/]+/fases-final\.json$',
     'as fases da prova final do semestre: so a Prova::aFinal as pede (IBossFactory)'),
    (r'^Source/Attacks/CopiasDaFinal\.(cpp|h)$',
     'o que as copias de quem joga fazem com os aprendizados na Fase Final da prova final do semestre: so o'
     ' Ferreira as chama, com mSuprema (FerreiraCopias.cpp)'),
]
SEMESTRE_TELAS = [
    (r'^Source/Scenes/(TelaDoSemestre|TelaDosPoderes|PainelDosPoderes|PreviaDoPoder|EscolhaDoAprendizado|EscolhaLivre|MesaDeCartas)\.(cpp|h)$',
     'as telas entre as provas: so o Game as abre, e so no semestre'),
    (r'^Source/(Scenes/(TelaDasMelhorias|ListaDeMelhorias)|Interface/QuadroDasMelhorias)\.(cpp|h)$',
     'onde se gastam as horas complementares: do botao embaixo da faixa do modo, da tela do semestre e do fim dele'),
    (r'^Source/(Scenes/(TelaDosCosmeticos|ListaDeCosmeticos|BotaoDasHoras)|Interface/QuadroDosCosmeticos|Components/DrawComponents/DrawRecorteComponent)\.(cpp|h)$',
     'a loja dos cosmeticos, ao lado da tela das melhorias'),
    (r'^Source/Components/DrawComponents/DrawIconeDaMelhoriaComponent\.(cpp|h)$',
     'os icones das melhorias: so a ListaDeMelhorias os desenha'),
    (r'^Source/Interface/(QuadroDoSemestre|QuadroDosPoderes)\.(cpp|h)$', 'o quadro da luta do semestre, e o que a tela dos poderes diz'),
    (r'^Source/(Interface/SemestreAparece|Scenes/RevelacaoDoSemestre)\.(cpp|h)$',
     'o modo aparecendo na tela de dificuldade, no dia em que o aluno o abre (Game::SemestreParaRevelar)'),
    (r'^Source/(Interface/SubstitutivaChega|Scenes/ChegadaDaSubstitutiva)\.(cpp|h)$',
     'a Prova Substitutiva chegando na tela do semestre: so a TelaDoSemestre a cria'),
    (r'^Source/(Interface/ProvaGamerAbre|Scenes/AberturaDaProvaFinal)\.(cpp|h)$',
     'a prova final do semestre se abrindo: so a TelaDoSemestre a cria'),
    (r'^Source/Entrada/Repeticao\.h$', 'o botao segurado que repete: so a lista dos poderes o usa'),
    (r'^Source/Scenes/Battle/GradeDoSemestre\.(cpp|h)$',
     'a grade da luta do semestre: a Battle so a cria com EmSemestre()'),
    (r'^Source/Components/DrawComponents/DrawGradeDoSemestreComponent\.(cpp|h)$',
     'o desenho da grade do semestre'),
    (r'^Source/Components/DrawComponents/DrawCopiaComponent\.(cpp|h)$',
     'o desenho das copias de quem joga na Fase Final da prova final do semestre: so o Ferreira o cria, com mSuprema'),
    (r'^Source/Components/DrawComponents/DrawTrilhaDoSemestreComponent\.(cpp|h)$',
     'a trilha da faixa do modo na tela de dificuldade, que so a cria com Game::SemestreLiberado()'),
    (r'^Source/Components/DrawComponents/(DrawSimboloDaClasseComponent|DrawSimboloDaTrocaComponent|DrawIconeDoPoderComponent|SimboloDaClasse)\.(cpp|h)$',
     'o simbolo da classe na carta do aprendizado, o da troca embaixo dela e os icones dos numeros: so a MesaDeCartas os desenha'),
]
# Quem fora do semestre o usa, e por que isso nao o faz rodar fora dele. Um arquivo novo aqui pede
# a mesma conferencia: toda chamada ao semestre guardada por EmSemestre(), mAprendizados ou parecido.
PORTAS = {
    'Source/Motor/Game.h': 'guarda o andamento num std::optional, vazio fora do semestre',
    'Source/Motor/Game.cpp': 'as funcoes do semestre so agem com o andamento cheio; Semestre::Liberado'
                             ' so decide se o menu mostra a entrada',
    'Source/Motor/MusicaDasTelas.cpp': 'so os SceneType das telas do semestre, para a musica calma tocar nelas; a luta'
                                       ' toca a sua',
    'Source/Motor/Atualizador.cpp': 'so repassa o parametro --semestre ao reabrir o jogo; nao chama o semestre',
    'Source/Motor/SistemaDoAtualizadorWindows.cpp': 'so o -Semestre do script que reabre o jogo',
    'Source/Scenes/Battle/Battle.h': 'so declara mAprendizados, mGradeDoSemestre e mZonas',
    'Source/Scenes/Battle/Battle.cpp': 'cria os aprendizados, o agravante e a grade, e tranca o foco de quem nao'
                                       ' o liberou, so com EmSemestre()',
    'Source/Actors/Teachers/BossFactory/IBossFactory.cpp': 'pede as fases extras da prova so com EmSemestre();'
                                                           ' fora dele, zero',
    'Source/Actors/Player/PilotoDoAluno.cpp': 'olha as zonas da arena (Battle::Zonas), que so o agravante define:'
                                              ' fora do semestre e nulo, e o Desviar recebe a lista vazia. E so'
                                              ' usa os botoes dos aprendizados com EmSemestre()',
    'Source/Scenes/Battle/PausaDaBatalha.h': 'so o bool noSemestre',
    'Source/Scenes/Battle/PausaDaBatalha.cpp': 'so o bool noSemestre, que a Battle tira de EmSemestre()',
    'Source/Scenes/Battle/TelaDoResultado.cpp': 'tudo do semestre sob EmSemestre(), menos a volta para a tela'
                                                ' de dificuldade no dia em que o modo abre'
                                                ' (Game::SemestreParaRevelar): depois da nota gravada',
    'Source/Interface/Resultado.h': 'declara a linha do que a prova do semestre deu, vazia fora dele',
    'Source/Interface/Resultado.cpp': 'a linha do semestre so existe com Resumo::semestre cheio, que a Battle so'
                                      ' preenche com EmSemestre(). Depois da luta',
    'Source/Scenes/EscolhaDaDificuldade.h': 'a entrada do semestre no menu',
    'Source/Scenes/EscolhaDaDificuldade.cpp': 'a entrada do semestre no menu, so quando escolhida, e a revelacao'
                                              ' dela, uma vez por aluno',
    'Source/Scenes/Scene.h': 'so os tres SceneType das telas do semestre',
    'Source/Actors/Teachers/Bosses/Ferreira.h': 'o metodo PoderesDoAluno e so o nome; a prova final do semestre'
                                                ' (mSuprema) so vale com Battle::EhAProvaFinal()',
    'Source/Actors/Teachers/Bosses/FerreiraPoderes.cpp': 'so o nome do metodo Ferreira::PoderesDoAluno',
    'Source/Actors/Teachers/Bosses/FerreiraCopias.cpp': 'le os cadernos do andamento so na Fase Final, que so existe com'
                                                        ' mSuprema, e so com SemestreEmCurso() cheio',
    'Source/Actors/Teachers/Bosses/FerreiraProfessores.cpp': 'le as notas do andamento, idem',
    # O placar (passo 14): o recorde do semestre e dado da ficha; nenhum destes chama o semestre na luta.
    'Source/Aluno/RecordeDoSemestre.h': 'a marca e as mencoes do semestre: dado puro, nao chama o semestre',
    'Source/Aluno/RecordeDoSemestre.cpp': 'as contas da marca (o melhor, as mencoes): puras',
    'Source/Aluno/Progresso.h': 'guarda o melhor semestre num std::optional e as mencoes num set, vazios'
                                ' fora dele',
    'Source/Aluno/Progresso.cpp': 'so RegistrarSemestre, que o Game chama no fim do semestre',
    'Source/Aluno/Ficha.cpp': 'le e grava o recorde do semestre (versao 13), so quando ha',
    'Source/Aluno/Ranking.h': 'declara o ranking de semestres',
    'Source/Aluno/Ranking.cpp': 'o ranking de semestres: so a TelaDeRanking e a Atracao o leem,'
                                ' das fichas',
    'Source/Pesquisa/Tentativas.h': 'as colunas do semestre (formato 8): vazias com etapa 0',
    'Source/Pesquisa/Tentativas.cpp': 'as colunas do semestre, so com etapa; a linha do semestre fica fora'
                                      ' da vez e do resumo',
    'Source/Pesquisa/DadosDoSemestre.h': 'os dados gerais do modo: so o Game os anota, das funcoes do semestre, e'
                                         ' nunca na simulacao',
    'Source/Pesquisa/DadosDoSemestre.cpp': 'idem',
    'Source/Pesquisa/ResumoDoSemestre.cpp': 'a pagina do resumo: so le o arquivo dos dados',
    'Source/Pesquisa/DadosDoSemestreArquivo.h': 'o disco dos dados gerais: so o Diario o chama',
    'Source/Pesquisa/DadosDoSemestreArquivo.cpp': 'idem',
    'Source/Scenes/Battle/RegistroDaTentativa.cpp': 'le o andamento so com EmSemestre()',
    'Source/Scenes/TelaDeRanking.h': 'declara as listas de semestres',
    'Source/Scenes/TelaDeRanking.cpp': 'as listas de semestres saem das fichas; Semestre::Liberado so decide'
                                       ' se as abas aparecem. Fora da luta',
    'Source/Scenes/Atracao.h': 'declara o cartaz dos semestres',
    'Source/Scenes/Atracao.cpp': 'o cartaz dos semestres sai das fichas; nao chama o semestre',
    # Os broches das mencoes: saem da ficha, no boletim e na selecao de fases. Fora da luta.
    'Source/Scenes/FileiraDeBroches.h': 'desenha as mencoes do semestre que a ficha tem; nao chama o semestre',
    'Source/Scenes/FileiraDeBroches.cpp': 'desenha as mencoes do semestre que a ficha tem; nao chama o semestre',
    'Source/Scenes/TelaDoBoletim.cpp': 'os broches saem da ficha; Semestre::Liberado so decide se a fileira'
                                       ' aparece. Fora da luta',
}

# O que nao entra no jogo.
NENHUMA = [r'.*\.md$', r'^Documentacao/', r'^tests/', r'^Ferramentas/.*\.py$', r'^\.gitignore$',
           r'^\.gitattributes$', r'^\.clang-tidy$', r'^LICENSE', r'^\.claude/',
           r'^Ferramentas/fotos-do-readme\.sh$', r'^Ferramentas/pacote-(de-teste|linux|gabinete)/',
           r'^Ferramentas/testes/']
# O que aparece em jogo mas nao mexe na nota.
FUMACA_REGRAS = [r'^\.github/', r'^Source/Personagem/', r'^Source/Interface/', r'^Source/Pesquisa/',
                 r'^Source/Scenes/(?!Battle/)', r'^Assets/personagens\.json$', r'^Assets/Player/',
                 r'^Assets/como-jogar\.json$', r'^Assets/Manual/',   # so a tela Como Jogar os le
                 r'^Assets/.*\.(png|jpg|bmp|wav|ogg|mp3|ttf|otf)$', r'^Ferramentas/executavel-',
                 r'^Ferramentas/(titulo|icone)/']

_COMENTARIO = re.compile(r'//[^\n]*|/\*.*?\*/', re.S)
_NOME_DO_SEMESTRE = re.compile(r'Semestre|Aprendizad|PoderesDoAluno|Agravante')
_INCLUDE = re.compile(r'^\s*#\s*include\s+"([^"]+)"', re.M)


def _casa(regras, caminho):
    for r in regras:
        padrao, porque = r if isinstance(r, tuple) else (r, '')
        if re.match(padrao, caminho):
            return porque or True
    return None


class Escolha:
    """O que rodar. None numa linha de base e "ela toda"."""

    def __init__(self):
        self.tradicional, self.semestre = set(), set()
        self.parado = self.inteiro = False
        self.motivos = []

    def tudo(self):
        self.tradicional = self.semestre = None
        self.parado = self.inteiro = True

    def somar_tradicional(self, nomes):
        if self.tradicional is not None:
            self.tradicional |= set(nomes)

    def somar_semestre(self, nomes):
        if self.semestre is not None:
            self.semestre |= set(nomes)

    def todo_o_semestre(self):
        self.semestre = None


class Repositorio:
    """O que as regras precisam saber do repositorio, lido do disco (raiz) a cada execucao."""

    def __init__(self, raiz=RAIZ):
        self.raiz = raiz
        self._usos = None

    def _ler(self, *partes):
        with open(os.path.join(self.raiz, *partes), encoding='utf-8', errors='replace') as f:
            return f.read()

    def materias(self):
        texto = re.sub(r'^\s*//.*$', '', self._ler('Assets', 'materias.json'), flags=re.M)
        return json.loads(texto)['materias']

    def gravadas(self):
        pasta = os.path.join(self.raiz, 'Ferramentas', 'linha-de-base')
        return {n[:-4] for n in os.listdir(pasta) if n.endswith('.txt')}

    def lutas_do_semestre(self):
        """As lutas da linha-de-base-semestre.sh, da propria lista dela (--lista)."""
        saida = subprocess.run(['bash', os.path.join('Ferramentas', 'linha-de-base-semestre.sh'), '--lista'],
                               cwd=self.raiz, check=True, capture_output=True, text=True,
                               env={**os.environ, 'SO': '.'}).stdout
        return [l.strip() for l in saida.splitlines() if l.strip()]

    def materia_das_lutas_do_semestre(self):
        """(semente, etapa) -> o codigo da materia, da linha ETAPA das gravadas: a materia de uma
        etapa so depende da semente (Semestre::Plano), seja a luta sem, com, um combo ou
        em dupla."""
        pasta = os.path.join(self.raiz, 'Ferramentas', 'linha-de-base-semestre')
        mapa = {}
        if not os.path.isdir(pasta):
            return mapa
        for n in os.listdir(pasta):
            m = re.match(r'^[scd](\d+)_e(\d+)', n)
            if not m or not n.endswith('.txt'):
                continue
            e = re.search(r'^ETAPA \S+ materia=(\S+)', self._ler('Ferramentas', 'linha-de-base-semestre', n), re.M)
            if e:
                mapa[(m.group(1), m.group(2))] = e.group(1)
        return mapa

    def fontes(self):
        for pasta, _, nomes in os.walk(os.path.join(self.raiz, 'Source')):
            for n in sorted(nomes):
                if n.endswith(('.cpp', '.h')):
                    yield os.path.relpath(os.path.join(pasta, n), self.raiz).replace(os.sep, '/')

    def includes(self, rel):
        """Os arquivos que 'rel' inclui, com o caminho resolvido a partir da pasta dele."""
        return [os.path.normpath(os.path.join(os.path.dirname(rel), inc)).replace(os.sep, '/')
                for inc in _INCLUDE.findall(self._ler(rel))]

    def incluido_por(self):
        grafo = {}
        for rel in self.fontes():
            for alvo in self.includes(rel):
                grafo.setdefault(alvo, set()).add(rel)
        return grafo

    def usam_o_semestre(self):
        """Os arquivos de Source/ fora do semestre que o usam: o codigo, sem os comentarios, cita um
        nome dele ou inclui um arquivo dele."""
        if self._usos is None:
            self._usos = set()
            for rel in self.fontes():
                if do_semestre(rel):
                    continue
                codigo = _COMENTARIO.sub('', self._ler(rel))
                if _NOME_DO_SEMESTRE.search(codigo) or any(do_semestre(a) for a in self.includes(rel)):
                    self._usos.add(rel)
        return self._usos


def do_semestre(caminho):
    return bool(_casa(SEMESTRE, caminho) or _casa(SEMESTRE_TELAS, caminho))


def batalhas_do_chefe(chefe, lista, existem):
    """As batalhas da linha de base tradicional que um professor mexe."""
    nomes = set()
    for i, m in enumerate(lista):
        if m.get('chefe') != chefe:
            continue
        nomes |= {f'b{i}_{modo}_{j}' for modo in 'ND' for j in '12'}
        nomes.add(f'tcc_{m["codigo"]}')          # ele de orientador no TCC
        if m['codigo'] == 'TCC':
            nomes |= {n for n in existem if n.startswith('tcc_')}
    return nomes & existem


def lutas_do_chefe_no_semestre(chefe, lista, lutas, materia_de):
    """As lutas do semestre em que a materia do professor cai, e as de materia desconhecida."""
    codigos = {m['codigo'] for m in lista if m.get('chefe') == chefe}
    nomes = set()
    for n in lutas:
        m = re.match(r'^[scd](\d+)_e(\d+)', n)
        materia = materia_de.get((m.group(1), m.group(2))) if m else None
        if materia is None or materia in codigos:
            nomes.add(n)
    return nomes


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


def donos_pelo_include(caminho, chefes, grafo):
    """Os professores cujas classes incluem este arquivo, subindo pelos #include; None se alguem de
    fora das classes dos professores e dos ataques o inclui (a batalha, o motor...), ou ninguem."""
    if not re.match(r'^Source/.*\.(cpp|h)$', caminho):
        return None
    cabecalho = re.sub(r'\.cpp$', '.h', caminho)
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


_LINHA_DE_FONTE = re.compile(r'^\s*((?:Source|tests|Ferramentas/icone)/[\w./-]+)\s*$')


def fontes_do_cmake(diff):
    """Do diff do CMakeLists.txt (-U0): os arquivos acrescentados ou tirados das listas de fontes, ou
    None se alguma linha mudada nao e uma linha de arquivo-fonte."""
    arquivos = []
    for l in diff.splitlines():
        if l.startswith(('+++', '---')) or l[:1] not in '+-' or not l:
            continue
        m = _LINHA_DE_FONTE.match(l[1:])
        if not m:
            return None
        arquivos.append(m.group(1))
    return sorted(set(arquivos))


def escolher(arquivos, repo, cmake=None):
    """O que rodar para estes arquivos mudados. 'cmake' e a lista de fontes_do_cmake (None: o
    CMakeLists.txt mudou fora da lista, ou nao se sabe)."""
    lista = repo.materias()
    chefes = {m['chefe'] for m in lista if m.get('chefe')}
    existem = repo.gravadas()
    lutas = repo.lutas_do_semestre()
    e = Escolha()
    grafo = None

    portas_novas = sorted(repo.usam_o_semestre() - set(PORTAS))
    if portas_novas and any(do_semestre(a) for a in arquivos + (cmake or [])):
        e.motivos.append(f'PORTAS     fora do semestre, {", ".join(portas_novas)} o usa e nao esta nas PORTAS:'
                         ' o semestre nao e exclusivo ate alguem conferir a guarda e o acrescentar')

    def classificar(a, de=''):
        nonlocal grafo
        nome = a + de
        if a == 'CMakeLists.txt':
            if cmake is None:
                e.motivos.append(f'TUDO       {nome} (mudou fora da lista de fontes)')
                e.tudo()
            else:
                e.motivos.append(f'cmake      {nome} (so a lista de fontes: {len(cmake)} arquivo(s))')
                for f in cmake:
                    classificar(f, ' (entrou ou saiu do CMakeLists.txt)')
            return
        m = re.match(r'^Ferramentas/linha-de-base/([^/]+)\.txt$', a)
        if m:
            e.somar_tradicional({m.group(1)} & existem)
            e.motivos.append(f'gravada    {nome}')
            return
        m = re.match(r'^Ferramentas/linha-de-base-semestre/([^/]+)\.txt$', a)
        if m:
            e.somar_semestre({m.group(1)} & set(lutas))
            e.motivos.append(f'gravada    {nome} (semestre)')
            return
        if a in ('Ferramentas/linha-de-base.sh', 'Ferramentas/parado-reprova.sh'):
            e.tradicional, e.parado = None, True
            e.motivos.append(f'tradicional {nome} (o script da linha de base tradicional: ela toda)')
            return
        if a == 'Ferramentas/linha-de-base-semestre.sh':
            e.todo_o_semestre()
            e.motivos.append(f'semestre   {nome} (o script da linha de base do semestre: ela toda)')
            return
        if a == 'Ferramentas/semestre-inteiro.sh':
            e.inteiro = True
            e.motivos.append(f'semestre   {nome} (o semestre inteiro)')
            return
        if a == 'Ferramentas/desenhos-no-lugar.sh':
            # O workflow o roda junto com qualquer luta do semestre: a de fumaca basta.
            e.somar_semestre({FUMACA_SEMESTRE} & set(lutas))
            e.motivos.append(f'semestre   {nome} (os desenhos dos poderes no lugar, com a fumaca {FUMACA_SEMESTRE})')
            return
        porque = _casa(SEMESTRE, a)
        tela = _casa(SEMESTRE_TELAS, a)
        if porque or tela:
            if portas_novas:
                e.motivos.append(f'TUDO       {nome} (do semestre, mas o portao das PORTAS nao passou)')
                e.tudo()
                return
            e.somar_tradicional({FUMACA} & existem)
            e.inteiro = True
            chefe = chefe_do_arquivo(a, chefes)
            if porque and chefe:
                dele = lutas_do_chefe_no_semestre(chefe, lista, lutas, repo.materia_das_lutas_do_semestre())
                e.somar_semestre(dele)
                e.motivos.append(f'semestre   {nome} ({porque}): {len(dele)} luta(s) do semestre com {chefe}, o'
                                 f' semestre inteiro e a fumaca {FUMACA}')
            elif porque:
                e.todo_o_semestre()
                e.motivos.append(f'semestre   {nome} ({porque}): as lutas do semestre, o semestre inteiro'
                                 f' e a fumaca {FUMACA}')
            else:
                e.somar_semestre({FUMACA_SEMESTRE} & set(lutas))
                e.motivos.append(f'tela       {nome} ({tela}): o semestre inteiro e a fumaca das duas;'
                                 ' o desenho em si, so olhando')
            return
        chefe = chefe_do_arquivo(a, chefes)
        if chefe:
            donos = {chefe}
        else:
            if grafo is None:
                grafo = repo.incluido_por()
            donos = donos_pelo_include(a, chefes, grafo)
        if donos:
            for chefe in sorted(donos):
                daqui = batalhas_do_chefe(chefe, lista, existem)
                no_semestre = lutas_do_chefe_no_semestre(chefe, lista, lutas, repo.materia_das_lutas_do_semestre())
                if daqui:
                    e.somar_tradicional(daqui)
                    e.parado = e.parado or chefe in CHEFES_DO_PARADO
                else:
                    e.somar_tradicional({FUMACA} & existem)
                e.somar_semestre(no_semestre)
                e.motivos.append(f'professor  {nome} -> {len(daqui)} batalha(s) de {chefe}'
                                 + ('' if daqui else f' (nao esta na linha de base: {FUMACA})')
                                 + f' e {len(no_semestre)} luta(s) do semestre')
            return
        if _casa(NENHUMA, a):
            e.motivos.append(f'nenhuma    {nome}')
            return
        if _casa(FUMACA_REGRAS, a):
            e.somar_tradicional({FUMACA} & existem)
            e.somar_semestre({FUMACA_SEMESTRE} & set(lutas))
            e.motivos.append(f'fumaca     {nome}')
            return
        e.motivos.append(f'TUDO       {nome}')
        e.tudo()

    for a in arquivos:
        classificar(a)
    return e


def _git(args, raiz):
    return subprocess.run(['git'] + args, cwd=raiz, check=True, capture_output=True, text=True).stdout


def arquivos_mudados(base, topo, raiz=RAIZ):
    return [l.strip() for l in _git(['diff', '--name-only', base, topo], raiz).splitlines() if l.strip()]


def cmake_do_diff(base, topo, raiz=RAIZ):
    return fontes_do_cmake(_git(['diff', '-U0', base, topo, '--', 'CMakeLists.txt'], raiz))


def _so(nomes):
    return '^(' + '|'.join(sorted(nomes)) + ')$' if nomes else '^$'


def saidas(e, repo):
    """As saidas para o GitHub Actions: um dicionario de nome -> valor."""
    if e.tradicional is None:
        so, quantas = '.', len(repo.gravadas())
    else:
        so, quantas = _so(e.tradicional), len(e.tradicional)
    if e.semestre is None:
        so_s, quantas_s = '.', len(repo.lutas_do_semestre())
    else:
        so_s, quantas_s = _so(e.semestre), len(e.semestre)
    return {'so': so, 'quantas': str(quantas), 'parado': 'true' if e.parado else 'false',
            'so_semestre': so_s, 'quantas_semestre': str(quantas_s),
            'semestre_inteiro': 'true' if e.inteiro else 'false'}


def main(args, raiz=RAIZ):
    github = '--github' in args
    args = [a for a in args if a != '--github']
    repo = Repositorio(raiz)
    if not args or args[0] == '--todas':
        e = Escolha()
        e.tudo()
        e.motivos.append('TUDO       (pedido)')
    else:
        base, topo = args[0], (args[1] if len(args) > 1 else 'HEAD')
        e = escolher(arquivos_mudados(base, topo, raiz), repo, cmake_do_diff(base, topo, raiz))

    s = saidas(e, repo)
    for m in e.motivos:
        print(m)
    print(f'=> tradicional: {s["quantas"]} batalha(s)'
          + ('' if e.tradicional is None else ': ' + ' '.join(sorted(e.tradicional)))
          + ('; com o piloto parado' if e.parado else ''))
    print(f'=> semestre: {s["quantas_semestre"]} luta(s)'
          + ('' if e.semestre is None else ': ' + ' '.join(sorted(e.semestre)))
          + ('; e o semestre inteiro' if e.inteiro else ''))

    if github and os.environ.get('GITHUB_OUTPUT'):
        with open(os.environ['GITHUB_OUTPUT'], 'a', encoding='utf-8') as f:
            f.writelines(f'{k}={v}\n' for k, v in s.items())
    return s


if __name__ == '__main__':
    main(sys.argv[1:])
