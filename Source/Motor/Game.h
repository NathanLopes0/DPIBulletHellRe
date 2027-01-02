//
// Created by nslop on 03/04/2024.
//

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <memory>
#include <utility>
#include <vector>
#include <SDL.h>
#include "Math.h"
#include "../Scenes/Scene.h"
#include "../Personagem/Personagens.h"
#include "../Aluno/Progresso.h"
#include "Cadencia.h"
#include "Gabinete.h"
#include "../Pesquisa/Experimento.h"
#include "../Simulacao/Simulacao.h"
#include "../Interface/Transicao.h"
#include "../Entrada/Painel.h"
#include "../Entrada/Manches.h"
#include "../Entrada/Borda.h"
#include "../Entrada/TeclasPresas.h"
#include "../Aluno/Sessao.h"
#include "Configuracao.h"
#include "../Regras/DatasDoAno.h"
#include "../Regras/Dificuldade.h"
#include "../Curso/Semestre.h"
#include "../Pesquisa/DadosDoSemestre.h"
#include "../Curso/Aprendizados/Cartas.h"

class Atualizador;
class IBossFactory;
class MusicaDasTelas;
class Actor;
class Opcoes;

class Game {
public:

    // Uma materia e o indice dela em Materias::Carregadas(). Aqui havia um enum com as dez materias
    // escritas a mao.

    Game(int windowWidth, int windowHeight, const Gabinete::Configuracao& gabinete = {},
         const Simulacao::Configuracao& simulacao = {});
    ~Game();
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;

    /// A versao nova que se procura ao abrir (Atualizador.h); nulo, o jogo abre como sempre. Antes de
    /// Initialize.
    void DefinirAtualizador(std::unique_ptr<Atualizador> atualizador);
    [[nodiscard]] Atualizador* AtualizadorDoJogo() const { return mAtualizador.get(); }
    /// Da TelaDeAtualizacao para a primeira tela do jogo.
    void SeguirSemAtualizar();

    bool Initialize();
    void RunLoop();
    void Shutdown();
    void Quit() { mIsGameRunning = false; }

    // Actor functions.
    void LoadInitialScene();

    // Texture.
    class SDL_Texture* LoadTexture(const std::string& texturePath);

    /// Os quadros de uma folha de sprites (o JSON ao lado do PNG), lidos uma vez por caminho e
    /// compartilhados (padrao Flyweight, como as texturas).
    const std::vector<SDL_Rect>& QuadrosDaFolha(const std::string& dataPath);

    /// A silhueta da imagem: o mesmo desenho, todo branco e opaco onde ha pixel, transparente onde
    /// nao ha (Destrutivel::AlfaDaSilhueta).
    class SDL_Texture* LoadSilhueta(const std::string& texturePath);
    /// Monta e guarda a silhueta de 'superficie' na chave de 'texturePath': a da personagem composta,
    /// que nao tem arquivo para LoadSilhueta ler. Se ja havia uma guardada, devolve a de antes.
    class SDL_Texture* GuardarSilhueta(const std::string& texturePath, struct SDL_Surface* superficie);

    /// A textura guardada sob esta chave, ou nullptr. Para texturas que nao vem de arquivo - a
    /// personagem composta e a primeira delas.
    [[nodiscard]] class SDL_Texture* TexturaGuardada(const std::string& chave) const;

    /// Guarda uma textura ja pronta. O Game passa a ser dono dela.
    void GuardarTextura(const std::string& chave, class SDL_Texture* textura);

    /// Destroi e esquece uma textura guardada. Existe para a tela de criacao de personagem, que
    /// compoe uma textura nova a cada seta apertada.
    void EsquecerTextura(const std::string& chave);

    /// Devolve (criando na primeira chamada) o xadrez magenta/preto usado como marcador de textura
    /// ausente.
    SDL_Texture* GetPlaceholderTexture();

    class SDL_Renderer* GetRenderer() { return mRenderer; }

    // Window functions.
    [[nodiscard]] int GetWindowWidth() const { return mWindowWidth; }
    [[nodiscard]] int GetWindowHeight() const { return mWindowHeight; }

    // Audio System.
    class AudioSystem *GetAudio() { return mAudio.get(); }

    // Scenes.
    [[nodiscard]] Scene* GetScene() const { return mScene.get(); }
    void RequestSceneChange(Scene::SceneType nextScene);

    /// Abre as opcoes por cima da cena de agora, que fica parada e segue de onde estava quando elas fecham:
    /// nada do que se fazia nela se perde. O SELECT do painel abre por aqui, de qualquer tela (menos da luta
    /// valendo: Scene::CuidaDoSelect), e o menu principal tambem.
    void AbrirOpcoes();

    [[nodiscard]] Scene::SceneType GetCurrSceneType() const;

    IBossFactory* GetFactory(size_t n);

    // Funções pra retornar o estágio escolhido em StageSelect (retorna INF213 caso não tenha sido modificado,
    // porque é oq foi definido no construtor)
    [[nodiscard]] int GetSelectedStage() const { return mSelectedStage; }
    void SetSelectedStage(const int subject) { mSelectedStage = subject; }

    /// A materia em foco na selecao de fases: a ultima que o cursor tocou nesta partida, ou -1.
    [[nodiscard]] int MateriaEmFoco() const { return mMateriaEmFoco; }
    void FocarMateria(const int materia) { mMateriaEmFoco = materia; }

    /// O orientador da proxima batalha: o indice da materia de que ele e professor, ou -1 para
    /// batalha sem orientador.
    void DefinirOrientador(const int materia) { mOrientador = materia; }
    [[nodiscard]] int Orientador() const { return mOrientador; }

    // ---- O Modo Semestre (Curso/Semestre.h) ----

    /// Se esta partida pode abrir o semestre: quem joga ja passou no TCC (D1); em dupla, basta um dos
    /// dois (S11).
    [[nodiscard]] bool SemestreLiberado() const;
    /// Se o semestre ainda e novidade: quem joga nunca terminou um assim, sozinho ou em dupla
    /// (Progresso::MelhorSemestre).
    [[nodiscard]] bool SemestreENovidade() const;
    /// Se alguem em jogo abriu o modo e ainda nao o viu aparecer (Semestre::FaltaRevelar): a luta que o
    /// abriu volta para a tela de dificuldade, que faz a revelacao.
    [[nodiscard]] bool SemestreParaRevelar() const;
    /// A revelacao terminou: grava na ficha de quem abriu o modo, e ela nao se repete.
    void MarcarSemestreRevelado();
    /// Comeca um semestre com a semente 'semente' (Semestre::Plano), guardando o nivel de agora, que
    /// volta no fim. Falso se as regras tem problema: o modo nao comeca.
    bool ComecarSemestre(std::uint32_t semente);
    /// Guarda o semestre em curso no disco, para quem joga sair e continuar depois (SemestreGuardado.h). So a tela
    /// entre as provas o chama; comecar a prova ou trancar o apaga, para sair no meio de uma prova nao dar outra
    /// chance. A prova final o deixa no disco, marcado: fechar o jogo nela e perde-la, e o semestre das outras oito ainda
    /// tem de ir para a ficha. Falso, sem guardar, se alguem joga sem matricula.
    bool GuardarSemestre();
    /// O semestre em curso esta guardado como esta agora: da para sair sem o perder.
    [[nodiscard]] bool SemestreEstaGuardado() const { return mSemestreGuardado; }
    /// A prova (1, 2, 3...) em que o semestre guardado de quem joga parou, e de quantas; vazio sem nenhum.
    struct ProvaGuardada {
        int prova = 0;
        int quantas = 0;
        bool aFinal = false;   ///< e a prova final (Semestre::Andamento::NaFinal)
        bool perdida = false;  ///< o jogo fechou no meio dela (SemestreGuardado::Dados::naLuta): so falta ver o fim
    };
    [[nodiscard]] std::optional<ProvaGuardada> SemestreParaContinuar() const;
    /// Volta ao semestre guardado, do ponto em que ele parou; o que parou no meio da prova final volta acabado, em
    /// derrota. Falso se nao ha nenhum.
    bool ContinuarSemestre();
    /// As horas complementares do aluno 'quem' (HorasDoSemestre.h): as por gastar e as melhorias que elas
    /// compraram. As da ficha dele; as do visitante duram enquanto ele joga.
    [[nodiscard]] const HorasDoSemestre::Carteira& HorasDe(std::size_t quem) const;
    /// Compra para ele o proximo nivel de 'm', e grava. Antes da primeira prova, vale ja neste semestre
    /// (SeguirNoSemestre); depois dela, do proximo em diante. Devolve quantas horas custou; zero, sem mudar nada, se elas nao pagam ou se ele ja tem o ultimo.
    int ComprarMelhoria(HorasDoSemestre::Melhoria m, std::size_t quem);
    /// Os cosmeticos do aluno 'quem' (Cosmeticos.h): o que ele tem e o que usa. Valem em qualquer prova, e
    /// ficam na ficha dele; os do visitante duram enquanto ele joga.
    [[nodiscard]] const Cosmeticos::Armario& ArmarioDe(std::size_t quem) const;
    /// O que ele usa nesse lugar; nulo, nada.
    [[nodiscard]] const Cosmeticos::Item* CosmeticoDe(std::size_t quem, Cosmeticos::Lugar lugar) const;
    /// Compra o cosmetico para ele, ja o poe, e grava. Devolve quantas horas custou; zero, sem mudar nada, se
    /// elas nao pagam ou se ele ja o tem.
    int ComprarCosmetico(const Cosmeticos::Item& item, std::size_t quem);
    /// Poe ou tira um cosmetico que ele tem, e grava. Devolve se mudou.
    bool AlternarCosmetico(const Cosmeticos::Item& item, std::size_t quem);
    /// Poe a mencao do semestre ao lado do nome dele, ou a tira, e grava (Progresso::AlternarBroche).
    bool AlternarBroche(RecordeDoSemestre::Mencao m, std::size_t quem);
    /// O semestre em curso (ou acabado, ate SairDoSemestre), ou nulo fora dele.
    [[nodiscard]] const Semestre::Andamento* SemestreEmCurso() const { return mSemestre ? &*mSemestre : nullptr; }
    [[nodiscard]] bool EmSemestre() const { return mSemestre.has_value(); }
    /// Se o piloto da simulacao segura o foco agora: o da linha de comando (Simulacao::FocoDoPiloto).
    [[nodiscard]] bool FocoDoPiloto() const;
    /// O mesmo, para o piloto que aprendeu a usar o foco no Modo Semestre: em ciclos (Simulacao::kSeguraOFoco).
    [[nodiscard]] bool PilotoNoFoco() const;
    /// A semente da batalha da prova da vez (Semestre::SementeDaProva).
    [[nodiscard]] std::uint32_t SementeDaProvaDoSemestre() const;
    /// A semente do semestre em curso: a que o tentativas.csv grava (formato 7).
    [[nodiscard]] std::uint32_t SementeDoSemestre() const { return mSementeDoSemestre; }
    /// O que o fim do semestre deu na ficha do aluno 'quem' (RecordeDoSemestre::FraseDoFim): o recorde e
    /// as mencoes novas. Vazio antes do fim, sem nada novo, ou sem ficha (o visitante, a simulacao).
    [[nodiscard]] std::string FraseDoFimDoSemestre(const size_t quem = 0) const {
        return quem < mFrasesDoFimDoSemestre.size() ? mFrasesDoFimDoSemestre[quem] : "";
    }
    /// Quantas horas complementares o semestre que acabou rendeu a cada aluno, sem as perdidas; zero antes do fim.
    [[nodiscard]] int HorasDoFimDoSemestre() const { return mHorasDoFimDoSemestre; }
    /// Quantas a derrota na prova final levou (HorasDoSemestre::Perdidas), ou menos, se ninguem tinha tantas.
    [[nodiscard]] int HorasPerdidasNoSemestre() const { return mHorasPerdidas; }
    /// A batalha da prova da vez, no nivel dela; com o semestre acabado, a tela dele.
    void IrParaAProvaDoSemestre();
    /// A nota da prova da vez: a batalha do semestre chama isto no lugar de RegistrarNota, e nada vai
    /// para a ficha (D11). 'estrelas': as do Ponto Extra que sobraram no bolso de cada aluno. A prova que
    /// a Prova Substitutiva refaz (Semestre::Andamento::Registrar) nao deixa nota, e comeca de novo com as
    /// estrelas de antes dela. Devolve quantas horas complementares a prova rendeu a cada aluno; negativo, quantas ela
    /// levou.
    int RegistrarNotaDoSemestre(float nota, const std::vector<int>& estrelas);
    /// As cartas da escolha pendente do aluno 'quem' (Aprendizados::Cartas): tres sorteadas entre os
    /// aprendizados da materia em que ele acabou de passar, com a semente do semestre e a dele
    /// (Semestre::SementeDaEscolha); nenhuma sem escolha pendente. Na do Veterano, de uma materia que nao
    /// cai no semestre (Semestre::MateriasDoVeterano).
    [[nodiscard]] std::vector<Aprendizados::Id> CartasDoSemestre(std::size_t quem = 0) const;
    /// O que o sorteio das cartas da escolha pendente do aluno 'quem' olha.
    struct SorteioDaEscolha {
        std::string materia;
        std::uint32_t semente = 0;
        std::vector<std::string> aFrente;
        int quantas = Aprendizados::kCartas;
    };
    [[nodiscard]] SorteioDaEscolha DaEscolhaDoSemestre(std::size_t quem) const;
    /// A carta que entraria no lugar de uma das 'naMesa' do aluno 'quem' (Aprendizados::CartaDaTroca); nada sem
    /// troca para fazer (Semestre::Andamento::Trocas) ou sem outra carta na materia.
    [[nodiscard]] std::optional<Aprendizados::Id> CartaDaTrocaDoSemestre(const std::vector<Aprendizados::Id>& naMesa,
                                                                         std::size_t quem = 0) const;
    /// Ele trocou: a mesma carta, e a troca foi usada.
    std::optional<Aprendizados::Id> TrocarCartaDoSemestre(const std::vector<Aprendizados::Id>& naMesa, std::size_t quem = 0);
    /// O aluno 'quem' aprendeu 'id', uma das cartas 'naMesa', na escolha pendente dele (Semestre::Andamento::Escolher).
    void AprenderNoSemestre(Aprendizados::Id id, const std::vector<Aprendizados::Id>& naMesa, std::size_t quem = 0);
    /// O aluno 'quem' recusou as cartas 'naMesa' da escolha pendente dele (Semestre::Andamento::PularEscolha).
    void RecusarNoSemestre(const std::vector<Aprendizados::Id>& naMesa, std::size_t quem = 0);
    /// A nota da reprovacao que a Prova Substitutiva vai refazer, para a tela do semestre mostrar a troca. Uma vez so:
    /// a tela pergunta quando abre.
    [[nodiscard]] std::optional<float> TirarNotaSubstituida() { return std::exchange(mNotaSubstituida, std::nullopt); }
    /// No comeco do semestre e depois do resultado de uma prova: a escolha do aprendizado, se algum aluno
    /// tem uma e carta para ela (sem carta - a materia ainda nao tem aprendizado -, ela e pulada); senao, a
    /// tela do semestre. Antes da primeira prova, as melhorias compradas ate aqui passam a valer nele.
    void SeguirNoSemestre();
    /// O aluno desistiu no meio (Semestre::Andamento::Trancar).
    void TrancarSemestre();
    /// A prova final deste semestre ainda nao apareceu na tela dele (AberturaDaProvaFinal). Uma vez so: a tela pergunta
    /// quando abre.
    [[nodiscard]] bool TirarAberturaDaFinal() { return std::exchange(mAbrirAFinal, false); }
    /// Quem joga aceitou a prova final (Semestre::Andamento::NaFinal): primeiro a escolha livre, se ainda ha uma por
    /// fazer (Semestre::Andamento::EscolhaLivre), e depois a prova.
    void AceitarAFinal();
    /// Ou nao a quis: o semestre acaba como acabaria sem ela.
    void RecusarAFinal();
    /// A musica das telas para (MusicaDasTelas::Calar), e a da prova final comeca: os dois lados da abertura dela.
    void CalarAMusicaDasTelas();
    void TocarAProvaGamer();
    /// Sai do semestre, acabado ou nao: o nivel de antes volta.
    void SairDoSemestre();
    /// Para a tela de dificuldade, com o cursor no Modo Semestre: a volta do fim de um semestre e da loja
    /// das horas, para o proximo ficar a um botao.
    void VoltarAoModoSemestre();
    /// Da loja das horas complementares (TelaDasMelhorias e TelaDosCosmeticos) para onde ela foi aberta: o semestre em
    /// curso, ou a tela de dificuldade.
    void SairDaLojaDasHoras();
    /// Se e essa a volta. Uma vez so: a tela de dificuldade pergunta quando abre.
    [[nodiscard]] bool TirarVoltaAoModoSemestre();

    // ---- Notas ----

    /// A maior nota que o jogador ja tirou. Zero se nunca jogou.
    [[nodiscard]] float GetMelhorNota(const int materia) const {
        return ProgressoDoMapa().MelhorNota(materia);
    }

    /// O 100 no Dificil nesta materia: a medalha do cartao da selecao de fases.
    [[nodiscard]] bool CemNoDificil(const int materia) const { return ProgressoDoMapa().CemNoDificil(materia); }

    /// A maior nota no nivel de dificuldade de agora (o cartao da selecao de fases).
    [[nodiscard]] float GetMelhorNotaNoNivel(const int materia) const {
        return ProgressoDoMapa().MelhorNotaNoNivel(materia, mDificuldade);
    }

    /// O recorde do jogador 1 no modo e no nivel desta partida: o que a tela de resultado compara
    /// para dizer "NOVO RECORDE!".
    [[nodiscard]] float RecordeDaPartida(int materia) const;
    /// E a nota extra desse recorde (Progresso::Marca::extra): zero se ele nao e um 100.
    [[nodiscard]] float ExtraDoRecordeDaPartida(int materia) const;

    /// Como a tela mostra os botoes deste jogador agora: os do painel, no gabinete; no computador, os do que
    /// ele tem na mao, a tecla ou o controle (Manches::JeitoDe). Muda com o jogo aberto.
    [[nodiscard]] Painel::Jeito JeitoDosBotoes(const Painel::Jogador quem) const {
        return mGabinete.arcade ? Painel::Jeito::SoOPainel : mManches.JeitoDe(quem);
    }
    [[nodiscard]] Painel::Jeitos JeitosDosBotoes() const {
        return {JeitoDosBotoes(Painel::Jogador::Um), JeitoDosBotoes(Painel::Jogador::Dois)};
    }

    /// Se o jogo abriu no gabinete (--arcade). Quem precisa saber e quem muda de comportamento la -
    /// a pausa da batalha, que no gabinete nao existe (Pausa.h).
    [[nodiscard]] bool NoGabinete() const { return mGabinete.arcade; }

    /// As mecanicas que esta execucao desliga (--condicao): a condicao do experimento, gravada em
    /// cada tentativa.
    [[nodiscard]] const Experimento::Condicao& Condicao() const { return mCondicao; }

    /// O jogo rodando sozinho, para medir e fotografar (Simulacao.h): vazia, o jogo de sempre.
    [[nodiscard]] const Simulacao::Configuracao& ConfiguracaoDaSimulacao() const { return mSimulacao; }

    /// As festas de hoje (Regras/DatasDoAno.h), a principal primeiro: os chapeus dos professores e os enfeites do
    /// menu, da selecao de fases e da atracao. Vazio num dia comum e na simulacao. Decidido ao abrir o jogo
    /// e a cada volta ao menu ou a atracao (OlharOCalendario).
    [[nodiscard]] const std::vector<DatasDoAno::Festa>& Festas() const { return mFestas; }
    /// O dia das festas: o do relogio na ultima vez que se olhou, ou o do --dia.
    [[nodiscard]] const DatasDoAno::Dia& Hoje() const { return mHoje; }
    /// O chapeu da festa principal; nulo num dia comum.
    [[nodiscard]] const Natal::Chapeu* ChapeuDaFesta() const {
        return mFestas.empty() ? nullptr : &DatasDoAno::Chapeu(mFestas.front());
    }

    /// Quantos quadros ja foram desenhados. E o relogio do roteiro de teclas, das fotos e do fim
    /// forcado da simulacao.
    [[nodiscard]] int Quadro() const { return mQuadro; }

    /// O modo de dificuldade das batalhas (Dificuldade.h).
    [[nodiscard]] Dificuldade::Nivel NivelDeDificuldade() const { return mDificuldade; }
    void DefinirDificuldade(Dificuldade::Nivel nivel) { mDificuldade = nivel; }

    // ---- As opcoes da maquina (Configuracao.h) ----

    [[nodiscard]] int VolumeDaMusica() const { return mConfiguracao.volumeMusica; }
    [[nodiscard]] int VolumeDosEfeitos() const { return mConfiguracao.volumeEfeitos; }
    [[nodiscard]] bool TelaCheia() const { return mConfiguracao.telaCheia; }

    void DefinirVolumeDaMusica(int volume);
    void DefinirVolumeDosEfeitos(int volume);
    void DefinirTelaCheia(bool cheia);
    /// O modo daltonismo. As linhas, as caixas e o texto mudam na hora; as imagens ja carregadas sao
    /// refeitas na proxima troca de tela (LimparTexturas).
    void DefinirDaltonismo(Daltonismo::Modo modo);
    [[nodiscard]] Daltonismo::Modo ModoDeDaltonismo() const { return mConfiguracao.daltonismo; }
    /// O conforto visual (Conforto.h): muda na hora.
    void DefinirMenosFlashes(bool menos);
    [[nodiscard]] bool MenosFlashes() const { return mConfiguracao.menosFlashes; }

    /// A mesma regra que o desbloqueio le, e nao uma comparacao com 60 repetida em quem desenha. Do
    /// jogador 1.
    [[nodiscard]] bool Aprovado(const int materia) const {
        return ProgressoDoMapa().Aprovado(materia);
    }

    /// Registra o resultado de uma batalha: a retomada passa a ser esta nota, e o recorde so sobe.
    /// Chamado uma vez, ao fim da batalha.
    /// 'extra': a nota extra escondida depois do 100 (Nota::Conta::Extra), que desempata os 100.
    void RegistrarNota(int subject, float nota, float extra = 0.0f);

    /// Passa a jogar como este aluno, carregando a ficha dele do disco. A matricula ja deve vir
    /// canonica.
    void IdentificarAluno(const std::string& matriculaCanonica);

    /// Passa a jogar sem se identificar. O progresso da sessao comeca zerado e nao e gravado.
    void JogarComoVisitante();

    // ---- A entrada, de um ou de dois ----

    /// Quantos jogam esta partida. So o menu principal decide.
    void DefinirModoDeJogo(Sessao::Modo modo);
    [[nodiscard]] size_t QuantosJogadores() const { return mSessoes.size(); }

    [[nodiscard]] size_t PosicaoEntrando() const { return mPosicaoEntrando; }

    /// As sessoes, para quem precisa olhar todas.
    [[nodiscard]] const std::vector<Sessao::Dados>& Sessoes() const { return mSessoes; }

    /// A posicao atual terminou de entrar: chama a proxima ou vai jogar. A regra mora aqui, e nao
    /// nas duas telas que terminam a entrada.
    void AvancarEntrada();

    /// O aluno desta posicao ja se formou: passou na materia da formatura (Personagens::Formatura) e
    /// usa o capelo. Vale para o visitante tambem, enquanto a sessao dura.
    [[nodiscard]] bool Formado(size_t posicao) const;
    /// Se ele aparece de capelo: formado, e sem um chapeu dos cosmeticos, que vai no lugar dele.
    [[nodiscard]] bool ComCapelo(const size_t posicao) const {
        return Formado(posicao) && !CosmeticoDe(posicao, Cosmeticos::Lugar::Cabeca);
    }

    /// Abre a criacao de personagem para quem ja entrou: e assim que um perfil que ja existia troca de
    /// personagem, da dificuldade (Botao 3) ou do boletim (manche para cima). A volta e para 'voltarPara'.
    void EditarPersonagem(size_t posicao, Scene::SceneType voltarPara = Scene::SceneType::EscolhaDaDificuldade);
    /// A criacao foi aberta por EditarPersonagem, e nao pela entrada de um aluno novo.
    [[nodiscard]] bool EditandoPersonagem() const { return mEditandoPersonagem; }
    /// Fecha a edicao: a entrada volta a posicao em que estava, e a tela volta para quem abriu.
    void TerminarEdicaoDePersonagem();

    /// Desiste da entrada em curso e volta a ser uma partida de um.
    void CancelarEntrada();

    /// O voltar da tela da matricula (Sessao::VoltarDaMatricula): na vez do jogador 1, desiste da
    /// entrada e vai ao menu principal; na do jogador 2, a vez volta para o jogador 1, na ultima tela
    /// dele (a escolha do comeco, se ele passou por ela, ou a matricula) - o que o 2 tinha posto na
    /// sessao sai, e o que o 1 fez fica.
    void VoltarDaMatricula();

    /// Uma matricula entrou pela primeira vez (ainda nao tinha ficha): antes da selecao de fases, a
    /// pagina das mencoes do "Como Jogar" (IrParaASelecao).
    void MarcarPrimeiraEntrada() { mMencoesAntesDaSelecao = true; }
    /// O fim da entrada: a selecao de fases - ou, se alguem entrou pela primeira vez, antes a pagina
    /// das mencoes, que leva a selecao.
    void IrParaASelecao();
    /// O tutorial (INF 191) acabou, ou foi abandonado pela pausa: a pagina das mencoes (ou a da dupla,
    /// depois do tutorial da dupla), e dali as materias - o resto da entrada.
    void DepoisDoTutorial();

    /// As partes do tutorial que vai comecar (o professor generico pergunta): a de sempre, para quem e
    /// novo, e a da dupla (TutorialDaDupla.h), para a dupla em que nenhum dos dois a fez.
    struct PartesDoTutorial {
        bool solo = true;
        bool dupla = false;
    };
    [[nodiscard]] PartesDoTutorial PartesDoTutorialAgora() const { return mPartesDoTutorial; }
    /// A atividade de quem ja fez o tutorial da dupla (requisitos-coop-2.md, D25): vai para a ficha
    /// dos dois, como a revelacao da secreta; o visitante nao grava. Com ela em um dos dois, a dupla
    /// nao passa pelo tutorial (Sessao::PrecisaDoTutorialDaDupla).
    static constexpr const char* kTutorialDaDupla = "dupla@tutorial";
    /// Se o manual abre na pagina da dupla (depois do tutorial da dupla). O pedido e tirado ao ler.
    [[nodiscard]] bool TirarManualDaDupla();
    /// Se o aluno que esta entrando ainda nao passou na primeira materia do curso (a INF 110): ele
    /// escolhe entre personalizar a personagem e jogar agora (EscolhaDoComeco).
    [[nodiscard]] bool PrecisaEscolherOComeco() const;
    /// Se o "Como Jogar" que abre agora e o da entrada (so a pagina das mencoes, e depois a selecao).
    /// Vale uma vez: quem pergunta ja o consome.
    [[nodiscard]] bool TirarManualDaEntrada();

    /// O que a proxima tela de ranking deve mostrar, e para onde ela volta.
    struct PedidoDeRanking {
        bool geral = true;                                 ///< media do curso, e nao uma materia
        int  materia = 0;                                  ///< so vale quando geral e falso
        Scene::SceneType voltarPara = Scene::SceneType::MainMenu;
        bool semestre = false;                             ///< o ranking de semestres (S9), no lugar das listas
    };

    void PedirRanking(const PedidoDeRanking& pedido) { mPedidoDeRanking = pedido; }
    [[nodiscard]] const PedidoDeRanking& RankingPedido() const { return mPedidoDeRanking; }

    /// A matricula de uma posicao, ou Matricula::kVisitante.
    [[nodiscard]] const std::string& MatriculaDe(size_t posicao) const;

    /// A aparencia de uma posicao. Vazia quer dizer "a padrao".
    [[nodiscard]] const Personagens::Aparencia& AparenciaDe(size_t posicao) const;

    /// Troca a aparencia e grava, se o aluno estiver identificado.
    void DefinirAparencia(const Personagens::Aparencia& aparencia);

    /// Os desafios (Mencoes.h) que o aluno desta posicao acabou de cumprir: entram no progresso dele, e
    /// vao para o disco com a nota (RegistrarNota, que vem depois). Devolve os que ele ainda nao tinha.
    std::vector<std::string> RegistrarAtividades(size_t posicao, const std::vector<std::string>& chaves);

    /// Se o progresso desta posicao vai para o disco. Visitante nao grava.
    [[nodiscard]] bool ProgressoEGravado(size_t posicao) const;

    /// A materia esta liberada para jogar? Na dupla, so se estiver para os dois: o mapa e o de quem
    /// tem menos materias liberadas.
    bool IsStageUnlocked(int subject);

    /// Na dupla, as posicoes para quem a materia ainda esta fechada (vazio se esta aberta para todos).
    [[nodiscard]] std::vector<size_t> FechadaPara(int subject) const;

    /// A optativa que abriu para todos em jogo e ainda nao teve a festa para alguem deles
    /// (Materias::ChaveDaAbertura): a selecao de fases a faz. -1 quando nao ha.
    [[nodiscard]] int OptativaParaFestejar();
    /// A festa da optativa comecou: grava na ficha de todos em jogo, e ela nao se repete.
    void MarcarFestejada(int subject);
    /// Para quem desenvolve (F9 na selecao de fases): as festas das optativas e as revelacoes (a da
    /// secreta, que fecha de novo se foi aberta a mao, e a do Modo Semestre) voltam a acontecer, para
    /// todos os alunos em jogo. Grava a ficha. Devolve quantas festas e secretas voltaram.
    int RefazerAsFestas();
    /// Para quem desenvolve (F10 na selecao de fases): abre as materias secretas para todos os
    /// alunos em jogo, sem a regra (Materias::ChaveDaLiberacao). Grava a ficha; o F9 fecha de novo.
    /// Devolve quantas abriu.
    int LiberarSecretas();
    /// Para quem desenvolve (F8 na dificuldade, nas telas das melhorias e dos cosmeticos e na selecao de
    /// fases): tira as melhorias e os cosmeticos e zera as horas complementares de todos os alunos em jogo,
    /// para a progressao do semestre comecar de novo. Grava a ficha; o resto do progresso fica. Devolve se havia o que desfazer.
    bool DesfazerAsMelhorias();
    /// Se a materia e secreta e ainda esta fechada para alguem em jogo: a selecao de fases nao a mostra.
    [[nodiscard]] bool MateriaEscondida(int subject) const;
    /// A materia secreta que acabou de aparecer e ainda nao foi revelada para alguem em jogo
    /// (Materias::ChaveDaRevelacao): a selecao de fases faz a revelacao dela. -1 quando nao ha.
    [[nodiscard]] int SecretaParaRevelar() const;
    /// A revelacao terminou: grava na ficha de todos em jogo, e ela nao se repete.
    void MarcarRevelada(int subject);

    /// O codigo secreto entrou no menu inicial (Entrada/CodigoSecreto.h): quem entrar na proxima
    /// partida leva o atalho de cada materia secreta para a ficha (Materias::ChaveDoAtalho), e ela
    /// abre assim que o aluno passa na materia do atalho. Vale para uma partida so: a atracao do
    /// gabinete o esquece, e o proximo grupo nao o herda.
    void AceitarCodigoSecreto() { mCodigoSecreto = true; }
    [[nodiscard]] bool CodigoSecretoAceito() const { return mCodigoSecreto; }

private:
    /// Passam as opcoes de som e de janela para o AudioSystem e o SDL.
    void AplicarVolumes();
    /// Em tela cheia o cursor do mouse some; na janela, aparece.
    void AplicarTelaCheia();

    /// O progresso que o mapa do curso le: o do jogador 1.
    [[nodiscard]] const Progresso& ProgressoDoMapa() const { return mSessoes.front().progresso; }

    /// A sessao da posicao que esta na tela de matricula ou de personagem.
    [[nodiscard]] Sessao::Dados& SessaoEntrando();

    /// Espera a hora do quadro (Cadencia.h) e mede o passo dele, mPasso.
    void EsperarOQuadro();
    /// A cadencia do monitor em que a janela esta.
    void AcertarACadencia();
    void ProcessInput();
    void UpdateGame();
    void GenerateOutput();

    // SDL stuff.
    class SDL_Window* mWindow;
    SDL_Renderer* mRenderer;
    std::unique_ptr<AudioSystem> mAudio;
    std::unique_ptr<MusicaDasTelas> mMusicaDasTelas;

    // Textura "faltando": xadrez magenta/preto gerado em memoria, devolvido sempre que um arquivo
    // de imagem nao carrega.
    SDL_Texture* mPlaceholderTexture = nullptr;

    // Cache de texturas: caminho do arquivo -> textura ja carregada na GPU. O Game e o dono de
    // todas elas e as destroi em Shutdown().
    std::map<std::string, SDL_Texture*> mTextureCache;

    // Cache dos quadros de cada folha: caminho do JSON -> retangulos.
    std::map<std::string, std::vector<SDL_Rect>> mQuadrosCache;

    // Window properties.
    int mWindowWidth;
    int mWindowHeight;

    // O comeco do quadro anterior (SDL_GetPerformanceCounter), a cadencia e o passo deste quadro.
    Uint64 mInicioDoQuadro = 0;
    Cadencia mCadencia;
    float mPasso = 0.0f;

    // Track if game is running.
    bool mIsGameRunning;

    // Active scenes.
    std::unique_ptr<Scene> mScene;

    // All Boss factories As fabricas de chefe, pelo nome com que materias.json as chama.
    std::map<std::string, std::unique_ptr<IBossFactory>> mBossFactory;

    /// Quem esta jogando, uma entrada por posicao do painel.
    std::vector<Sessao::Dados> mSessoes{1};

    /// Quantos jogam esta partida. Posto pelo menu e so por ele.
    Sessao::Modo mModoDeJogo = Sessao::Modo::Um;
    Dificuldade::Nivel mDificuldade = Dificuldade::Nivel::Normal;

    size_t mPosicaoEntrando = 0;
    bool mEditandoPersonagem = false;
    bool mMencoesAntesDaSelecao = false;
    bool mManualDaEntrada = false;
    bool mManualDaDupla = false;
    PartesDoTutorial mPartesDoTutorial;
    /// Se a dupla em campo precisa do tutorial dela: alguem com matricula ainda nao o fez.
    [[nodiscard]] bool PrecisaDoTutorialDaDupla() const;
    bool mCodigoSecreto = false;
    /// Grava o atalho das secretas na ficha de todos em jogo, se o codigo secreto entrou.
    void LevarOCodigoSecreto();
    size_t mPosicaoAntesDaEdicao = 0;
    /// Para onde a criacao de personagem volta: a dificuldade (na entrada) ou o boletim.
    Scene::SceneType mVoltarDaEdicao = Scene::SceneType::EscolhaDaDificuldade;
public:
    /// O aluno que o boletim mostra (na dupla, o manche troca): a volta da troca de personagem cai nele.
    [[nodiscard]] size_t AlunoDoBoletim() const { return mAlunoDoBoletim; }
    void LembrarAlunoDoBoletim(const size_t aluno) { mAlunoDoBoletim = aluno; }
private:
    size_t mAlunoDoBoletim = 0;

    PedidoDeRanking mPedidoDeRanking{};

    //Selected Stage, used by Battle on ChangeScene()
    int mSelectedStage{};
    int mMateriaEmFoco = -1;

    int mOrientador = -1;

    /// O semestre (Curso/Semestre.h): vazio fora dele. O nivel e trocado a cada prova, e o de antes
    /// volta em SairDoSemestre.
    std::optional<Semestre::Andamento> mSemestre;
    std::uint32_t mSementeDoSemestre = 0;
    /// A sequencia de provas dele (Semestre::Regras): a de quando ele comecou.
    int mSequenciaDoSemestre = 1;
    bool mSemestreGuardado = false;
    /// Os dados gerais do modo, sem dizer de quem sao. Desligado na simulacao.
    DadosDoSemestre::Diario mDiario;
    std::optional<float> mNotaSubstituida;
    /// O guardado deixa de valer: a prova comecou, ou o semestre foi trancado.
    void EsquecerSemestreGuardado();
    /// Escreve o semestre em curso no disco. 'naLuta': a prova final esta comecando (SemestreGuardado::Dados::naLuta).
    bool GravarSemestre(bool naLuta) const;
    [[nodiscard]] std::vector<std::string> MatriculasEmJogo() const;
    /// Poe em jogo o semestre 'a', novo ou guardado, sem nada do que acabou antes.
    void PorEmJogo(Semestre::Andamento a, std::uint32_t semente, int sequencia);
    /// A simulacao com --sair-no-fim, no semestre que acabou (numa nota ou trancado): a linha SEMESTRE, e sai.
    void SairSeOSemestreAcabou() const;
    /// O semestre que acabou vai para a ficha de cada aluno, uma vez (S9): o recorde e as mencoes dele. Com a prova
    /// final por fazer, ele ainda nao acabou.
    void RegistrarFimDoSemestre();
    /// O semestre concluido por quem pode abre a prova final (Semestre::AbreAFinal). Na dupla basta um dos dois.
    void OferecerAFinal();
    /// Ela se abriu, e a tela do semestre ainda nao a mostrou chegando.
    bool mAbrirAFinal = false;
    /// Quem passou nela fica com a marca na ficha.
    void RegistrarAFinal();
    bool mFimDoSemestreRegistrado = false;
    std::vector<std::string> mFrasesDoFimDoSemestre;
    int mHorasDoFimDoSemestre = 0;
    int mHorasPerdidas = 0;
    bool mVoltandoAoModoSemestre = false;
    /// A cena para onde o semestre segue (SeguirNoSemestre).
    [[nodiscard]] Scene::SceneType CenaDoSemestre();
    /// O --semestre: comeca o semestre e diz a tela dele, ou nullopt se nao deu.
    [[nodiscard]] std::optional<Scene::SceneType> EntrarNoSemestreDoParametro();
    /// O que as melhorias de cada aluno em jogo valem num semestre.
    [[nodiscard]] std::vector<HorasDoSemestre::Efeitos> MelhoriasEmJogo() const;
    /// Da 'horas' a cada aluno - ou tira, ate zerar -, e grava: iguais para os dois da dupla, que as provas sao dos dois. As do
    /// visitante duram enquanto ele joga.
    void CreditarHoras(int horas);
    /// Na simulacao, as --horas, as --melhorias e os --cosmeticos de cada aluno.
    void DarAsHorasDaSimulacao();
    /// Em que recorde esta partida conta: o de solo ou o de dupla.
    [[nodiscard]] Progresso::Modo ModoDoRecorde() const {
        return QuantosJogadores() > 1 ? Progresso::Modo::Dupla : Progresso::Modo::Solo;
    }
    Dificuldade::Nivel mNivelAntesDoSemestre = Dificuldade::Nivel::Normal;

    /// As opcoes da maquina (Configuracao.h). Lidas do disco em
    /// LoadInitialScene, depois que a pasta base e descoberta.
    Configuracao::Dados mConfiguracao{};

    bool mPendingSceneChange;
    /// O modo daltonismo mudou: na proxima troca de tela, depois de a de agora sair, o cache de texturas
    /// e esvaziado e cada imagem e lida de novo, ja corrigida.
    bool mRecarregarTexturas = false;
    void LimparTexturas();
    Scene::SceneType mNextScene;

    std::unique_ptr<Atualizador> mAtualizador;

    // ---- Gabinete ----

    Gabinete::Configuracao mGabinete;
    Experimento::Condicao mCondicao;
    /// O encoder do painel quando ele e joystick (Manches.h), e o teclado com o que ele aperta.
    Manches mManches;
    std::vector<Uint8> mTecladoComManche;
    /// O SELECT do painel (Painel::Sistema::Select), as opcoes abertas por cima da cena (nulo sem elas) e os
    /// botoes que as fecharam.
    Borda mBordaDoSelect;
    std::unique_ptr<Opcoes> mOpcoes;
    TeclasPresas mPresasDasOpcoes;
    void FecharOpcoes();

    // ---- A simulacao (Simulacao.h) ----
    Simulacao::Configuracao mSimulacao;
    DatasDoAno::Dia mHoje;
    std::vector<DatasDoAno::Festa> mFestas;
    int mQuadro = 0;
    /// O teclado de verdade, com as teclas do roteiro apertadas por cima.
    std::vector<Uint8> mTecladoDoRoteiro;
    /// Os codigos das teclas do roteiro, na ordem dele; lidos no primeiro quadro, com o SDL de pe.
    std::vector<SDL_Scancode> mCodigosDoRoteiro;
    /// O teclado deste quadro: o de verdade, ou ele com o roteiro por cima.
    const Uint8* TecladoDoQuadro(const Uint8* real, int quantasTeclas);
    /// Fotografa a tela, se este quadro esta na lista; depois da ultima, sai.
    void FotografarSePedido();

    // ---- A troca de tela em blocos (Interface/Transicao.h) ----
    /// Cobrindo, a cena velha fica parada e sem botoes; coberta, a cena troca; e a nova e revelada.
    Transicao::Andamento mTransicao;
    /// Na simulacao, a troca e seca, como sempre foi: as fotos, os roteiros de teclas e a linha de
    /// base contam quadros, e a transicao atrasaria cada troca.
    [[nodiscard]] bool ComTransicao() const { return !mSimulacao.Ativa(); }
    void DesenharTransicao();

    /// Tempo sem ninguem mexer. Esgotando, volta ao menu.
    Gabinete::Contagem mOciosidade;

    /// Tempo com a combinacao de saida segurada. Esgotando, fecha o jogo.
    Gabinete::Contagem mSaidaDoOperador;

    /// Lidos em ProcessInput e consumidos em UpdateGame, que e onde existe
    /// deltaTime.
    Gabinete::Mexidas mMexidas;
    bool mSaidaSegurada = false;

    /// A volta ao menu e a saida do operador, quadro a quadro. A tela cheia
    /// nao esta aqui: ela acontece uma vez so, em Initialize.
    void AtualizarGabinete(float deltaTime);

    /// Monta a ficha de uma posicao e grava. O unico lugar que faz isso, para nenhum caminho de
    /// gravacao esquecer um campo.
    bool GravarFicha(size_t posicao);

    void InitializeBossFactory();

    void ChangeScene(Scene::SceneType sceneType);
    /// Le o dia de hoje e as festas dele (Festas).
    void OlharOCalendario();

    bool HasPassed(int subject);

    int CountPassedInList(const std::vector<int>& subjects);
};
