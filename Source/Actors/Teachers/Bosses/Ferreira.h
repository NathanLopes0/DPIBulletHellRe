//
// O chefe da INF 216 - Projeto e Implementacao de Jogos Digitais, a optativa secreta.
//

#pragma once

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <SDL_pixels.h>

#include "../Boss.h"
#include "../../../Attacks/AulasDaFinal.h"
#include "../../../Attacks/CobrasDaFinal.h"
#include "../../../Attacks/CopiasDaFinal.h"
#include "../../../Attacks/JogosDigitais.h"
#include "../../../Attacks/MotorDoJogo.h"
#include "../../../Attacks/PalcoEm3D.h"
#include "../../../Attacks/Trilha.h"
#include "../../../Attacks/TruquesDoMotor.h"
#include "../../../Components/DrawComponents/DrawTelaInclinadaComponent.h"
#include "../../../Regras/PoseDoFerreira.h"
#include "../../../Scenes/Battle/ExtrasDaPausa.h"

class BossProjectile;
class DrawCopiaComponent;
class DrawLinhasComponent;
class DrawMotorDoJogoComponent;
class EtiquetaDeCodigo;
class FaixaDaNota;
class PainelDeMenu;
class Player;

/// O professor de jogos digitais (INF 216, a optativa secreta), o mais dificil de todos. Ele nao
/// ensina materia: pega o jogo que o aluno ja conhece e mexe nos sistemas dele. Cada padrao de ataque
/// e uma fase inteira (um State), e cada uma abre com um glitch na tela:
///   1. a barra (StateOne): ele tira o numero da nota da HUD, reescreve para 100 e o devolve - e o
///      primeiro acerto da barra, que nao ha como evitar, leva a 15 -; a barra da nota, a da HUD de
///      verdade, sai do rodape e varre o campo, cheia ate a nota do aluno;
///   2. a camera (StateTwo): o manche move a camera, e nao o aluno - o fundo quadriculado, os tiros e o
///      professor andam juntos, e nada na tela explica: e o mundo andando que diz. Ele pausa o jogo e
///      mexe nas opcoes dela (inverte os eixos; depois a suavizacao e o tremor);
///   3. a fisica (StateThree): jogo de plataforma, e ele escolhe para que lado a gravidade puxa;
///   4. o fogo amigo (StateFour): o tiro do aluno que erra volta por baixo, e a cobrinha atravessa as
///      bordas atras dele;
///   5. o FPS (StateFive): o vermelho foi feito sem deltaTime e corre com o FPS; o azul nao;
///   6. o quick save (StateSix): o disquete guarda a nota e anda - foge ou persegue -, e quem ele
///      encosta volta para o save, com a nota dele;
///   7. os poderes (StateSeven): o aluno escolhe um de tres, e o professor fica com os outros;
///   e os creditos (StateFinal): sobem e param, sem perigo, e cada letra acertada vale um pouco.
/// As contas estao em JogosDigitais.h; aqui, os tiros no campo (um arquivo por prova).
///
/// Na prova final do semestre (Battle::EhAProvaFinal; requisitos-semestre.md, D21) as sete sao as mesmas, mais dificeis
/// e cada uma com uma peca a mais; os creditos deixam de ser um descanso; e depois deles o jogo cai, o professor vira
/// o motor do jogo, e vem a Fase Final (MotorDoJogo.h, FerreiraMotor.cpp).
class Ferreira : public Boss {
public:
    explicit Ferreira(Scene* scene);
    ~Ferreira() override;

    void OnUpdate(float deltaTime) override;
    /// O de cada prova: na dos poderes, menos (o poder ja multiplica os acertos).
    [[nodiscard]] float FatorDoGanho() const override {
        return mSuprema ? MotorDoJogo::FatorDoGanhoDa(mFase) : JogosDigitais::FatorDoGanhoDa(mFase);
    }
    /// De lado nos creditos o tiro nele nao conta; com o menu dele aberto o jogo esta pausado; e com o
    /// escudo dos poderes ligado, ele tambem nao leva tiro.
    [[nodiscard]] bool AceitaDano() const override;
    /// A decisao (a prova final ou o fim) vem depois da setima prova, e nao da terceira.
    /// Na prova final do semestre nenhuma fase decide assim: quem leva uma a outra e o arquivo delas, e o que cada
    /// uma pede para seguir e NotaMinimaNoFimDe.
    [[nodiscard]] const char* UltimaFaseRegular() const override { return mSuprema ? "" : TresPoderes::kFase; }
    [[nodiscard]] float NotaMinimaNoFimDe(const std::string& fase) const override {
        return mSuprema ? MotorDoJogo::NotaMinimaNoFimDe(fase) : 0.0f;
    }
    /// Sete provas pagam o bonus de fase limpa das tres de um professor; os creditos nao pagam.
    [[nodiscard]] float FatorDaFaseLimpa(const std::string& fase) const override {
        return mSuprema ? MotorDoJogo::FatorDaFaseLimpaDa(fase) : JogosDigitais::FatorDaFaseLimpa(fase);
    }
    /// O que o piloto da simulacao (PilotoDoAluno) mira, no x: nos creditos, a letra apagada mais
    /// perto do aluno em 'aluno'. Sem nada, o professor, como sempre.
    [[nodiscard]] std::optional<float> MiraDoPiloto(Vector2 aluno) const;
    /// Para onde o piloto vai (no x e no y): na escolha dos poderes, a capsula mais perto que ainda
    /// espera um dono. Sem nada, o de sempre.
    [[nodiscard]] std::optional<Vector2> LugarDoPiloto(Vector2 aluno) const;
    /// O chao que machuca, ou vai machucar, na Fase Final da prova final do semestre: para o piloto que desvia
    /// (Simulacao::ZonaVista). Ha 'ha' segundos a vista, e vale de 'vale' a 'some' segundos daqui.
    struct ZonaDoPiloto {
        MotorDoJogo::Caixa area;
        float ha = 0.0f;
        float vale = 0.0f;
        float some = 0.0f;
    };
    [[nodiscard]] std::vector<ZonaDoPiloto> ZonasDoPiloto() const;
    /// Se o manche move a camera ao contrario agora, nos dois eixos: o piloto da simulacao
    /// (PilotoDoAluno) inverte o que pede, como quem ja se acostumou - a medida do 'esquiva' e o teto
    /// de quem so desvia. Ele nunca pausa: os graus dele sao sempre os do professor.
    [[nodiscard]] bool CameraInvertida() const { return mCameraLigada && mMenuDaCamera < 0 && mGrausDaCamera.inverter >= 2; }
    void AoTerminarABatalha() override;
    /// Cada pergunta no motor do jogo gasta a integridade dele (MotorDoJogo::IntegridadeDo).
    void AoSerPerguntado() override;
    [[nodiscard]] float FolgaDoRelogio() const override;
    /// Com o jogo caido ele nem aparece, e depois do break nada mais machuca.
    [[nodiscard]] bool Esbarra() const override;
    /// O nome da animacao do comando da fase 'fase' no instante 't' dela.
    [[nodiscard]] std::string ComandoDaEtapa(const std::string& fase, float t) const;
    /// A pausa de verdade ganha a linha do que ele mexeu (PausaDeVerdade).
    [[nodiscard]] ExtrasDaPausa* Extras() override { return &mPausaDeVerdade; }
    /// A animacao do comando de agora (PoseDoFerreira.h); vazia onde nao ha uma.
    [[nodiscard]] std::string AnimacaoPropria() const override { return mComando; }
    [[nodiscard]] float RitmoProprio() const override { return PoseDoFerreira::Ritmo(mComando); }
    /// Os poderes de quem, nesta luta (TresPoderes): para os testes e o relatorio.
    [[nodiscard]] std::optional<TresPoderes::Poder> PoderDoAluno(size_t aluno) const;
    [[nodiscard]] const std::vector<TresPoderes::Poder>& PoderesDoProfessor() const { return mPoderesDoProfessor; }

private:
    // ---- A luta sorteada ----

    void SortearALuta();
    bool mLutaSorteada = false;
    bool mDificil = false;
    /// Se esta e a prova final do semestre (Battle::EhAProvaFinal), com as fases dela montadas.
    bool mSuprema = false;
    /// A fase dos creditos: a StateFinal - e a oitava, na prova final do semestre.
    [[nodiscard]] const char* FaseDosCreditos() const { return mSuprema ? MotorDoJogo::kFaseDosCreditos : Lancamento::kFase; }
    /// Cada prova sorteia do seu: o que muda numa nao muda as outras.
    Variacao::Sorteio mSorteio{0u};
    /// O da fisica e sorteado no comeco da luta: o placar de cada etapa ja diz o lado que ela tem.
    Variacao::Sorteio mSorteioDaFisica{0u};
    HudHostil::Degrau mDegrauDoHud;
    Gravidade::Degrau mDegrauDaGravidade;
    RegrasTrocadas::Degrau mDegrauDasRegras;
    TresPoderes::Degrau mDegrauDosPoderes;
    Lancamento::Degrau mDegrauDoLancamento;

    // ---- O que as provas dividem ----

    /// O primeiro que nasceu, ja com a cara. Com 'velocidade', nasce andando.
    BossProjectile* Um(const char* gatilho, Vector2 onde, const std::string& cara,
                       std::optional<Vector2> velocidade = std::nullopt);
    /// Uma peca parada que o professor conduz (um segmento, um bloco, uma letra): nao sai do campo sozinha.
    BossProjectile* Peca(const char* gatilho, Vector2 onde, const std::string& cara);
    /// Uma peca que anda sozinha, em linha reta: o motor a move, e quem olha o campo (o piloto da
    /// simulacao) ve para onde ela vai.
    BossProjectile* PecaAndando(const char* gatilho, Vector2 onde, const std::string& cara, Vector2 velocidade);
    /// Um anel inteiro e um leque mirado no aluno, saindo do professor.
    std::vector<BossProjectile*> Anel(const char* gatilho, int quantos, float velocidade, const std::string& cara);
    std::vector<BossProjectile*> Leque(const char* gatilho, int quantos, float abertura, float velocidade,
                                       const std::string& cara);
    [[nodiscard]] static Vector2 VelocidadeDe(const BossProjectile* p);
    [[nodiscard]] static float RaioDe(const Player* aluno);
    [[nodiscard]] float Nota() const;
    /// O campo, para a camada pura.
    [[nodiscard]] JogosDigitais::Campo CampoPuro() const;
    /// A faixa da nota da batalha: a barra que a primeira prova arranca.
    [[nodiscard]] FaixaDaNota* Faixa() const;
    /// O tamanho do desenho do aluno: o centro dele para a isto das bordas (Player::PrenderNoCampo).
    [[nodiscard]] Vector2 TamanhoDoAluno() const;

    /// O pool recicla o projetil que morre. No comeco de cada quadro, antes de qualquer disparo, todo
    /// ponteiro guardado de um tiro morto e esquecido: o que sobra e meu e esta vivo.
    void Sanear();
    static void Sanear(std::vector<BossProjectile*>& ps, bool encolher);

    std::string mFase;
    int mEtapaAnterior = -1;
    /// Se a etapa mudou (so a barra e a fisica tem etapas): a de antes e desmontada.
    bool TrocouDeEtapa(int etapa);
    void DesmontarEtapa();
    /// A troca de prova leva tudo.
    void Desmontar();

    static constexpr int kOrdemDasLinhas = 82;
    /// O chao do jogo de plataforma vai embaixo de tudo o que a HUD do campo mostra (o placar e 60).
    DrawLinhasComponent* mLinhasDoChao = nullptr;
    static constexpr int kOrdemDoChao = 55;
    /// O contador de FPS e o glitch sao um overlay: vao por cima de tudo, o cartao do professor inclusive.
    DrawLinhasComponent* mLinhasDoContador = nullptr;
    static constexpr int kOrdemDoContador = 160;
    void Preencher(Vector2 de, Vector2 ate, SDL_Color cor);
    void Seta(Vector2 de, Vector2 ate, SDL_Color cor);
    /// A seta grossa da virada da gravidade, no meio do campo.
    void SetaGrande(Vector2 centro, Vector2 direcao, float tamanho, SDL_Color cor);

    /// O texto no campo (a nota do save, o nome de um poder): as etiquetas nascem na primeira vez e
    /// depois so se escondem.
    EtiquetaDeCodigo* Etiqueta(std::vector<EtiquetaDeCodigo*>& grupo, size_t k, int largura, int altura,
                               int ordem = kOrdemDasEtiquetas, int letra = 20);
    void Escrever(EtiquetaDeCodigo* e, const std::string& texto, Vector2 onde);
    static void Esconder(std::vector<EtiquetaDeCodigo*>& grupo);
    std::vector<EtiquetaDeCodigo*> mEtiquetasDoSave;
    std::vector<EtiquetaDeCodigo*> mEtiquetasDosPoderes;
    static constexpr int kOrdemDasEtiquetas = 98;

    float mRelogio = 0.0f;

    /// Os tiros soltos da prova em curso (os aneis e os leques), para quem precisa deles depois.
    std::vector<BossProjectile*> mTiros;
    float mProximoAnel = 0.0f;
    float mProximoLeque = 0.0f;
    /// O clarao de um instante (o load, o 100 na placa): a tela inteira, que se apaga.
    float mClarao = 0.0f;
    SDL_Color mCorDoClarao{255, 255, 255, 255};
    /// O glitch que abre cada prova (JogosDigitais::kGlitch): faixas coloridas pela tela, que se apagam.
    float mGlitch = 0.0f;
    void DesenharOGlitch(float deltaTime);
    /// O comando da prova de agora, so para o desenho (AnimacaoPropria).
    std::string mComando;
    /// De lado nos creditos: o tiro nele nao conta.
    bool mSemLevarTiro = false;
    void TocarSom(const char* som);

    // ---- Prova 1: a barra da nota (HudHostil, StateOne) ----

    void AtualizarABarraDaNota(float t, float deltaTime);
    void AtualizarAbertura(float te);
    /// A abertura reescreve a nota uma vez por luta; a de antes e a que o numero mostra saindo.
    bool mNotaEditada = false;
    float mNotaAntesDaEdicao = -1.0f;
    /// O 100 da abertura: so na placa (e na barra que sai dela), ate o primeiro acerto da barra, que
    /// leva a nota a HudHostil::kNotaDoPrimeiroAcerto sem contar (Battle::CapturarAcertos).
    bool mCemNaPlaca = false;
    bool mPrimeiroAcertoDado = false;
    float mFolgaDoPrimeiroAcerto = 0.0f;
    void SegurarOCem();
    void DarOPrimeiroAcerto(Player& aluno);
    void AtualizarOPrimeiroAcerto(int etapa, float deltaTime);
    void AtualizarBarra(int etapa, float te);
    /// A barra volta para o rodape, e os segmentos embaixo dela somem.
    void DevolverABarra();
    std::vector<BossProjectile*> mBarra;
    /// A pose da barra no ultimo quadro, e quantos segmentos ela tinha: de onde saem os cacos.
    HudHostil::PoseDaBarra mPoseDaBarra;
    int mSegmentosDaBarra = 0;
    /// A brincadeira (HudHostil::Cacos): a onda do Ponto Extra dissolveu um segmento da barra. A
    /// quebra comeca no quadro seguinte, e dali em diante e so ela: 'mQuebrada' conta os segundos.
    bool mBarraAcertada = false;
    float mQuebrada = -1.0f;
    float mNotaAntesDaQuebra = 0.0f;
    std::vector<HudHostil::Caco> mCacos;
    SDL_Color mCorDosCacos{200, 150, 0, 255};
    void QuebrarABarra();
    /// Na prova final do semestre, a ponta do cheio cospe um leque quando a barra vira (HudHostil::kCuspe).
    void CuspirDaBarra(const HudHostil::PoseDaBarra& pose, float mostrada);
    void AtualizarQuebra(float deltaTime);

    // ---- Prova 2: a camera (HudHostil::Camera, StateTwo) ----

    void AtualizarCamera(float te, float deltaTime);
    /// O enquadramento: no fim do aviso a camera vai ate o aluno - ele desliza ate a ancora, e o mundo
    /// inteiro desliza junto; dali ele nao sai.
    void EnquadrarOAluno(float te);
    /// O manche move a camera, e o mundo anda o contrario na tela.
    void MoverOMundo(float te, float deltaTime);
    /// Na volta, a camera vai sozinha para onde comecou.
    void VoltarACamera(float te);
    /// O mundo anda 'passo' na tela: os tiros (os do aluno tambem), as estrelas do Ponto Extra, o
    /// professor e o fundo quadriculado da batalha.
    void DeslocarOMundo(Vector2 passo);
    void AtirarNaCamera(float te, HudHostil::Camera momento);
    /// As tarjas do cinema, na prova final do semestre (HudHostil::kTarja).
    void DesenharAsTarjas(float te);
    /// O menu do professor (HudHostil::MenuDaCamera): o jogo pausa - o campo congela -, a pausa da
    /// batalha abre com a linha dele, e o cursor dele muda as opcoes da camera. Fecha e devolve o campo.
    void AtualizarOMenuDaCamera(float te, float deltaTime);
    void PausarOCampo();
    void RetomarOCampo();
    void FecharOMenuDaCamera();
    /// O ponteiro do mouse dele, ao lado da linha em foco, por cima do menu.
    void DesenharOPonteiro(Vector2 ponta, bool clicando);
    /// As opcoes que ele pos (o menu dele as muda), e os graus que valem agora: os dele, menos o que o
    /// aluno desfez pela pausa de verdade (HudHostil::AjustarACamera). Com eles, a velocidade da camera
    /// (com a suavizacao, ela escorrega) e o tremor.
    HudHostil::OpcoesDaCamera mOpcoesDaCamera;
    HudHostil::GrausDaCamera mGrausDaCamera;
    Vector2 mVelocidadeDaCamera = Vector2::Zero;
    Vector2 mTremorAntes = Vector2::Zero;
    float mTremorDesde = -1.0f;
    float mUltimoTremor = -1.0f;
    /// O menu aberto (-1: nenhum), os cliques que ja tocaram, e o ponteiro (que desliza ate o foco).
    int mMenuDaCamera = -1;
    int mCliquesOuvidos = 0;
    Vector2 mPonteiro = Vector2::Zero;
    float mClique = 0.0f;
    std::unique_ptr<PainelDeMenu> mPausaDoProfessor;
    std::unique_ptr<PainelDeMenu> mOpcoesDoProfessor;
    /// O que o menu congelou: cada tiro com a velocidade que tinha.
    struct Congelado {
        BossProjectile* p = nullptr;
        Vector2 v;
    };
    std::vector<Congelado> mCongelados;
    /// As linhas por cima do menu (o ponteiro): a pausa e o resto da HUD ficam embaixo.
    DrawLinhasComponent* mLinhasDoMenu = nullptr;
    static constexpr int kOrdemDoMenu = 880;
    /// O quanto a camera andou desde o comeco da prova: o fundo anda com ela. 'mCamera' e o que se ve
    /// (com o tremor); 'mCameraNoMundo', sem ele - e e ele que fica nos limites do mundo.
    Vector2 mCamera = Vector2::Zero;
    Vector2 mCameraNoMundo = Vector2::Zero;
    /// De onde cada aluno desliza ate a ancora, e o quanto o mundo ja deslizou com ele.
    std::vector<Vector2> mDeslizaDe;
    Vector2 mEnquadrado = Vector2::Zero;
    /// De onde a camera volta para casa (HudHostil::CameraNaVolta).
    std::optional<Vector2> mVoltaDe;
    /// As caixas paradas do mundo: so a camera as move.
    struct CaixaDaCamera {
        BossProjectile* p = nullptr;
        float nasceu = 0.0f;
    };
    std::vector<CaixaDaCamera> mCaixasDaCamera;
    float mProximaCaixa = 0.0f;
    /// As paredes do cenario (HudHostil::CaixasDaParede): presas no mundo, descem com um vao.
    struct ParedeDaCamera {
        std::vector<BossProjectile*> caixas;
        float nasceu = 0.0f;
    };
    std::vector<ParedeDaCamera> mParedesDaCamera;
    float mProximaParedeDaCamera = 0.0f;
    /// O meio do vao da ultima parede, no mundo (HudHostil::AlcanceEntreVaos): o da seguinte fica ao
    /// alcance dele.
    std::optional<float> mVaoAnteriorDaCamera;
    bool mCameraAvisada = false;
    bool mCameraLigada = false;

    // ---- A pausa de verdade: o aluno desfaz o que ele mexeu na camera, mas nao tudo ----

    /// O que a pausa de verdade pergunta (ExtrasDaPausa): na prova da camera, depois que ele mexeu, as
    /// opcoes dela - num submenu, como no menu dele.
    [[nodiscard]] std::vector<ExtrasDaPausa::Linha> LinhasDaPausaDeVerdade() const;
    [[nodiscard]] std::vector<ExtrasDaPausa::Linha> OpcoesDaPausaDeVerdade() const;
    ExtrasDaPausa::Resposta AjustarNaPausaDeVerdade(int sub, int passo);
    class PausaDeVerdade final : public ExtrasDaPausa {
    public:
        explicit PausaDeVerdade(Ferreira& f) : mF(f) {}
        [[nodiscard]] std::vector<Linha> LinhasDaPausa() const override { return mF.LinhasDaPausaDeVerdade(); }
        [[nodiscard]] std::string TituloDe(int /*linha*/) const override { return HudHostil::kTituloDasOpcoes; }
        [[nodiscard]] std::vector<Linha> OpcoesDe(int /*linha*/) const override { return mF.OpcoesDaPausaDeVerdade(); }
        Resposta Ajustar(int /*linha*/, const int sub, const int passo) override { return mF.AjustarNaPausaDeVerdade(sub, passo); }

    private:
        Ferreira& mF;
    };
    PausaDeVerdade mPausaDeVerdade{*this};

    // ---- Prova 3: a fisica (Gravidade, StateThree) ----

    void AtualizarFisica(float t, float deltaTime);
    /// Sorteia o que o lado da etapa vai por no campo.
    void PrepararLado(int etapa);
    /// Todos os alunos voltam a voar.
    void SoltarAGravidade();
    /// A gravidade virou: os tiros roxos do campo somem (Gravidade::kCaraQueAViradaLimpa).
    void LimparOsTirosRoxos();
    /// O tamanho do desenho do aluno: o centro dele para a isto da borda (Player::PrenderNoCampo).
    [[nodiscard]] float ChaoDoAluno() const;
    void DesenharOChao(Plataforma::Lado l, float chao, float pes, SDL_Color cor, bool aviso);
    void AtualizarPulos(float te, float dt, Plataforma::Lado l, float chao, float pes);
    void AtualizarLancas(float te, float dt, Plataforma::Lado l, float chao, float pes);
    void AtualizarChuva(float te, float dt, Plataforma::Lado l, float chao, float pes);
    void AtualizarEsteira(float te, float dt, Plataforma::Lado l, float chao, float pes);
    std::array<Plataforma::Lado, 4> mOrdem{};
    /// A etapa cuja gravidade ja vale - a virada em que o professor ja pulou para o ceu dela.
    int mVirada = -1;
    struct PilhaViva {
        std::vector<BossProjectile*> caixas;
        float u = 0.0f;
        float sentido = 1.0f;
        float velocidade = 0.0f;
        int altura = 0;
        int largura = 0;
    };
    std::vector<Gravidade::Pilha> mPilhasPorVir;
    size_t mProximaPilha = 0;
    std::vector<PilhaViva> mPilhas;
    struct LancaViva {
        BossProjectile* p = nullptr;
        float u = 0.0f;
        float sentido = 1.0f;
        float velocidade = 0.0f;
        float h = 0.0f;
    };
    std::vector<Gravidade::Lanca> mLancasPorVir;
    size_t mProximaLanca = 0;
    std::vector<LancaViva> mLancas;
    struct QuedaViva {
        BossProjectile* p = nullptr;
        float u = 0.0f;
        float h = 0.0f;
        bool moeda = false;
    };
    std::vector<Gravidade::Queda> mQuedasPorVir;
    size_t mProximaDaChuva = 0;
    std::vector<QuedaViva> mQuedas;
    struct FagulhaViva {
        BossProjectile* p = nullptr;
        float u = 0.0f;
        float sentido = 1.0f;
    };
    std::vector<FagulhaViva> mFagulhas;
    struct BuracoVivo {
        std::vector<BossProjectile*> espinhos;
        float u = 0.0f;
    };
    std::vector<Gravidade::Buraco> mBuracosPorVir;
    size_t mProximoBuraco = 0;
    std::vector<BuracoVivo> mBuracos;
    std::vector<BossProjectile*> mMoedor;
    float mSentidoDaEsteira = 1.0f;

    // ---- Prova 4: o fogo amigo e a cobrinha (RegrasTrocadas, StateFour) ----

    void AtualizarFogoAmigo(float te, float deltaTime);
    std::unordered_set<std::uint64_t> mVoltaram;
    struct QueDaAVolta {
        BossProjectile* p = nullptr;
        bool voltou = false;
    };
    std::vector<QueDaAVolta> mQueDaoAVolta;
    /// A cobrinha (RegrasTrocadas::Cobra): a conta anda na grade, e cada celula do corpo tem um
    /// colisor sem cara embaixo do desenho. A onda do Ponto Extra a desfaz; ela volta pela borda.
    struct CobraViva {
        RegrasTrocadas::Cobra cobra;
        std::vector<BossProjectile*> blocos;   ///< um por celula do corpo, na mesma ordem
        float proximoPasso = 0.0f;
        float proximoCrescer = 0.0f;
        float entraEm = 0.0f;   ///< quando ela (re)entra pela borda; antes, o aviso
        bool viva = false;
        bool dissolvida = false;
    };
    std::vector<CobraViva> mCobras;
    void AtualizarCobras(float te);
    void DesenharACobra(const CobraViva& c);

    /// Na prova final do semestre, a INF 216 editada: as cobras tambem estao no fogo amigo, ha macas, e quem joga tem um
    /// rabo (CobrasDaFinal, FerreiraCobras.cpp).
    void AtualizarAsCobrasDaFinal(float te);
    void ComerAsMacas(float te, RegrasTrocadas::Grade grade);
    void ExplodirACobra(size_t k, float te);
    void AndarACobra(size_t k, float te, RegrasTrocadas::Grade grade);
    void DesenharAsMacasEOsRabos(float te);
    /// A maca que o piloto da simulacao vai buscar.
    [[nodiscard]] std::optional<Vector2> MacaDoPiloto(Vector2 aluno) const;
    /// A linha por onde uma cobra entra: no meio do campo, longe do alto (o professor) e do rodape.
    int LinhaDaEntrada(RegrasTrocadas::Grade grade);
    /// O aviso de onde ela entra: a celula pisca, com a seta para dentro.
    void AvisarACobra(const CobraViva& c, float te);
    /// Um colisor por celula do corpo, no lugar de cada uma.
    void PorOsBlocosDaCobra(CobraViva& c);
    struct Maca {
        RegrasTrocadas::Celula onde;
        float ate = 0.0f;
        bool deCobra = false;
    };
    struct CobrasDaProvaFinal {
        std::vector<Maca> macas;
        float proximaMaca = CobrasDaFinal::kPrimeiraMaca;
        std::array<int, 2> rabo{};                      ///< quantos pedacos cada aluno tem
        std::array<Trilha, 2> trilhas;
        std::array<std::vector<Vector2>, 2> pedacos;    ///< onde eles estao agora
        std::array<int, 3> vezes{};                     ///< quantas vezes cada cobra ja explodiu
    };
    CobrasDaProvaFinal mFinalDasCobras;

    // ---- Prova 5: o FPS (RegrasTrocadas, StateFive) ----

    void AtualizarFps(float te, float deltaTime);
    /// O FPS desta prova, e o que ele foi nos ultimos segundos (o grafico embaixo do contador).
    float mFps = RegrasTrocadas::kFpsDeReferencia;
    RegrasTrocadas::Folga mFolgaDoFoco;
    /// O foco de cada aluno, para o impulso de quem o solta.
    std::array<RegrasTrocadas::Arranque, 2> mArranques{};
    std::vector<float> mHistoricoDoFps;
    float mProximaAmostra = 0.0f;
    /// O relogio de quem foi feito sem deltaTime: anda SemDeltaTime(FPS) segundos por segundo.
    float mRelogioSemDt = 0.0f;
    float mProximaEspiral = 0.0f;
    float mGiroDaEspiral = 0.0f;
    float mProximaParede = 0.0f;
    float mVaoDaParede = -1.0f;
    /// Um tiro vermelho e a velocidade dele a kFpsDeReferencia: a de agora e ela vezes o FPS.
    struct Vermelho {
        BossProjectile* p = nullptr;
        Vector2 v;
    };
    std::vector<Vermelho> mVermelhos;
    static constexpr size_t kAmostrasDoGrafico = 64;
    /// O contador: digitos e letras de sete segmentos, de 'altura' px, a partir do canto de cima a
    /// esquerda. Devolve a largura escrita.
    float SeteSegmentos(const std::string& texto, Vector2 canto, float altura, SDL_Color cor);

    // ---- Prova 6: o quick save (RegrasTrocadas, StateSix) ----

    void AtualizarSaveLoad(float te, float deltaTime);
    /// O quick load: quem o save encostou volta para onde estava, e a nota volta a ser a dele.
    void Carregar(float te);
    /// O save corrompido da prova final do semestre: um disquete a mais, que so persegue e machuca.
    void AtualizarOCorrompido(float te, float deltaTime);
    BossProjectile* mCorrompido = nullptr;
    float mCorrompidoNasceu = 0.0f;
    float mCorrompidoVolta = RegrasTrocadas::kPrimeiroCorrompido;
    struct Salvo {
        bool tem = false;
        float nota = 0.0f;
        float ha = 0.0f;   ///< segundos desde o save (kGravando: ainda nao carrega)
        std::vector<Vector2> alunos;
    };
    Salvo mSalvo;
    /// O disquete do save, vivo no campo, e a fuga dele (o canto que trava, o tiro que engasga).
    BossProjectile* mSave = nullptr;
    RegrasTrocadas::Fuga mFuga;
    float mUltimoLoad = -1.0f;

    // ---- Prova 7: os poderes (TresPoderes, StateSeven) ----

    void AtualizarPoderes(float te, float deltaTime);
    /// As tres capsulas: descem, boiam, e quem encosta pega a sua; no fim da escolha, as que sobraram
    /// voam para o professor.
    void AtualizarAsCapsulas(float te);
    /// Os poderes em campo: no aluno (os tiros dele, o escudo, o drone) e no professor (os dele).
    void PoderesDoAluno(float te, float deltaTime);
    void PoderesDoProfessor(float te, float deltaTime);
    void AtirarComPoderes(float te);
    /// O conteudo adicional da prova final do semestre: ele compra mais um poder, um que nem estava nas capsulas.
    void ComprarOConteudo(float te);
    float mComprouEm = -1.0f;
    std::string mConteudo;
    /// Um tiro a mais do aluno 'aluno', saindo de 'onde' no rumo 'rumo' (Player::DispararExtra): os
    /// poderes ja o viram, e ele nao abre outro leque.
    void TiroExtra(Player& aluno, Vector2 onde, Vector2 rumo);
    /// Um tiro do professor que nasceu com os poderes dele: o gigante ja cresce; o teleguiado e o
    /// ricochete o guardam em mTirosComPoder.
    void MarcarComPoder(BossProjectile* p, float te);
    /// Quando o poder do aluno 'aluno' comecou a valer (a capsula chegou nele); -1 sem poder.
    [[nodiscard]] float InicioDoPoderDoAluno(size_t aluno) const;
    [[nodiscard]] bool ProfessorTem(TresPoderes::Poder p) const;
    [[nodiscard]] bool AlunoTem(size_t aluno, TresPoderes::Poder p) const;
    [[nodiscard]] bool EscudoDoProfessor() const;
    void DesenharACapsula(Vector2 onde, TresPoderes::Poder p, float luz);
    void DesenharODrone(Vector2 onde, SDL_Color cor);
    void DesenharOEscudo(Vector2 onde, float raio, SDL_Color cor);
    struct Capsula {
        BossProjectile* p = nullptr;   ///< a estrela, de enfeite
        TresPoderes::Poder poder = TresPoderes::Poder::TiroDuplo;
        int dono = -1;                 ///< -1 ninguem; 0 e 1, os alunos; 2, o professor
        float pegaEm = -1.0f;
        Vector2 de;
    };
    std::array<Capsula, 3> mCapsulas{};
    bool mCapsulasMontadas = false;
    /// Quando a escolha acabou (todos pegaram, ou o tempo dela passou); antes, -1.
    float mEscolhaAcabou = -1.0f;
    /// Desde quando (no mRelogio) os poderes do professor valem: o escudo dele le o ciclo daqui.
    float mPoderesDeleDesde = -1.0f;
    std::array<std::optional<TresPoderes::Poder>, 2> mPoderDoAluno{};
    std::vector<TresPoderes::Poder> mPoderesDoProfessor;
    /// Os tiros do aluno que os poderes ja viram (o leque, o gigante), e os quiques de cada um.
    std::unordered_set<std::uint64_t> mTirosVistos;
    std::unordered_map<std::uint64_t, int> mQuiquesDoAluno;
    /// Os tiros do professor com os poderes dele: quando nasceu e quantos quiques ja deu.
    struct TiroComPoder {
        BossProjectile* p = nullptr;
        float nasceu = 0.0f;
        int quiques = 0;
    };
    std::vector<TiroComPoder> mTirosComPoder;
    /// O segundo leque do tiro duplo do professor, se houver um por sair.
    float mSegundoLeque = -1.0f;
    std::array<float, 2> mProximoTiroDoDrone{};
    float mProximoTiroDoDroneDele = 0.0f;

    // ---- A prova final: os creditos (Lancamento, StateFinal) ----

    void AtualizarCreditos(float te, float deltaTime);
    void AtualizarConfete(float deltaTime);
    /// Um punhado de confete de 'onde', para cima.
    void EstourarConfete(Vector2 onde, int quantos);
    /// O tiro do aluno que encosta numa letra apagada a acende: ela fica dourada e paga um pouco.
    void AcenderAsLetras();
    /// Na prova final do semestre, a letra apagada cai em quem joga (Lancamento::EntreQuedasEm); e no fim a linha dos
    /// bugs volta e se corrige (Lancamento::kSegundosDoBug).
    void DerrubarAsLetras(float te);
    void MostrarOBug(float te);
    struct LetraQueCai {
        BossProjectile* p = nullptr;
        float em = 0.0f;   ///< quando ela se solta; antes, pisca
        bool solta = false;
    };
    std::vector<LetraQueCai> mLetrasQueCaem;
    float mProximaQueda = 0.0f;
    float mBugDesde = -1.0f;
    bool mBugCorrigido = false;
    std::vector<BossProjectile*> mLinhaDoBug;
    struct LinhaDeCredito {
        std::vector<BossProjectile*> letras;
        std::vector<float> xs;   ///< o x de cada letra
        std::vector<char32_t> codigos;
        std::vector<bool> acesas;
        bool montada = false;
    };
    std::vector<LinhaDeCredito> mCreditos;
    bool mCreditosParados = false;
    int mLetrasAcesas = 0;
    struct Confete {
        Vector2 p;
        Vector2 v;
        SDL_Color cor{255, 255, 255, 255};
        float vida = 0.0f;
    };
    std::vector<Confete> mConfete;
    float mProximoConfete = 0.0f;
    int mConfetesFeitos = 0;

    // ---- A Fase Final da prova final do semestre: o motor do jogo (MotorDoJogo, FerreiraMotor.cpp) ----

    /// Os corpos dele: a cabeca na engrenagem, o mouse e o direcional; e o cenario do editor.
    void CriarOMotor();
    /// O corpo do professor some, e o do motor aparece no lugar dele (ou o contrario).
    void VestirOMotor(bool vestir);
    void DesmontarOMotor();
    /// Tira de campo tudo o que ele atirou, com uma faisca em cada um.
    void LimparOCampo();
    void AtualizarAQueda(float te, float deltaTime);
    void AtualizarOMotor(float te, float deltaTime);
    void AtualizarAEntrada(float te, float deltaTime);
    /// 'picos': quantos picos de dt ja deviam ter vindo; o que falta trava tudo por 'trava' segundos.
    void AtualizarOPasso(float te, float entre, int picos, float trava, bool trazProfessor);
    void AtualizarODesenho(float te, float deltaTime);
    void AtualizarOLaco(float te, float deltaTime);
    /// O laco passa para a funcao 'ato' da volta 'volta', que comecou em 'desde'.
    void TrocarDeTrecho(MotorDoJogo::Ato ato, int volta, float desde);
    /// O break: o motor para, racha, estoura, e o professor volta.
    void AtualizarOBreak(float te, float deltaTime);

    void AbrirSelecao(float te);
    void PassarAsSelecoes(float te);
    void PassarASequencia(float te);
    /// Os blocos do passo se desfazem: o ato acabou, ou o atualizar(dt) passou a ser de outro.
    void DissolverOsBlocos();
    /// So os da vaga 'vaga'; AulasDaFinal::kDoMotor, os que ninguem sobrescreveu.
    void DissolverOsBlocosDe(int vaga);
    void PorOsBlocos(const std::vector<AulasDaFinal::Bloco>& novos, int vaga = AulasDaFinal::kDoMotor);
    [[nodiscard]] std::vector<AulasDaFinal::NaGrade> OsBlocosNaGrade() const;
    /// No pico: o que, depois do pulo, fecharia a saida de quem joga se desfaz (AulasDaFinal::QuemFecha).
    void AbrirASaida(const AulasDaFinal::Pulo& pulo);
    /// O contorno de onde cada bloco vai estar no passo seguinte, e o do que ainda vai nascer.
    void DesenharOsBlocos(float te, float falta, int casas);
    void AnelDeFotons(int quantos);
    void TracarRaios(float te, int quantos);
    void PassarOsRaios(float te);
    /// A tela que nao foi desenhada: 'quanto' (0 a 1) do escuro, com a varredura e a luz de cada um.
    void Escurecer(float quanto, float te);
    void DesenharAIntegridade();
    void MostrarOCodigo(bool mostrar);
    /// O titulo grande, no meio do campo, por 'segundos'.
    void Anunciar(const std::string& texto, float segundos);
    void PosarOMotor(float te, float deltaTime);
    /// Para onde o piloto da simulacao vai na Fase Final: fora da selecao, no ponto que serve a sequencia inteira, ou
    /// para o lado do raio.
    [[nodiscard]] std::optional<Vector2> LugarNoMotor(Vector2 aluno) const;

    struct SelecaoViva {
        MotorDoJogo::Caixa caixa;
        float aperta = 0.0f;
        bool soltou = false;
    };
    struct SequenciaViva {
        MotorDoJogo::Sequencia s;
        float comeco = 0.0f;
        size_t apertadas = 0;
    };
    struct BlocoVivo {
        AulasDaFinal::Bloco b;
        int idade = 0;                ///< em passos do laco: onde ele esta sai so dela
        BossProjectile* p = nullptr;  ///< so enquanto vale
        bool nasceu = false;          ///< ja teve corpo: se ele morreu, o bloco acabou
        int vaga = AulasDaFinal::kDoMotor;   ///< a do professor que o pos
    };
    struct RaiosVivos {
        Vector2 de;
        std::vector<float> graus;
        float nasceu = 0.0f;
        bool acenderam = false;
    };
    /// Os atores e o desenho duram a luta inteira; o resto e do ato em curso (DesmontarOMotor).
    Actor* mCorpoDoMotor = nullptr;
    Actor* mMouse = nullptr;
    Actor* mDirecional = nullptr;
    DrawMotorDoJogoComponent* mCenarioDoMotor = nullptr;
    /// Por cima do escuro do terceiro ato: os raios, e a barra da integridade.
    DrawLinhasComponent* mLinhasDoMotor = nullptr;
    static constexpr int kOrdemDoCenario = 12;
    static constexpr int kOrdemDoCodigo = 14;
    static constexpr int kOrdemDoCorpoDoMotor = 88;
    static constexpr int kOrdemDasMaos = 97;
    std::vector<EtiquetaDeCodigo*> mTerminal;
    std::vector<EtiquetaDeCodigo*> mCodigo;
    std::vector<EtiquetaDeCodigo*> mTitulo;
    float mTituloAte = -1.0f;
    float mRaioDoProfessor = 0.0f;   ///< o do colisor dele, antes do motor
    bool mVestido = false;
    float mMontadoAgora = 0.0f;
    struct EstadoDoMotor {
        float levados = 0.0f;         ///< as perguntas que a integridade ja levou neste ato (no laco, nao contam)
        float atacou = 0.0f;          ///< quanto a boca aberta ainda dura
        float batida = 0.0f;
        size_t evento = 0;
        std::vector<float> selecoesPorVir;
        std::vector<SelecaoViva> selecoes;
        size_t selecoesFeitas = 0;
        std::optional<SequenciaViva> sequencia;
        std::vector<BlocoVivo> blocos;
        float proximoPasso = -1.0f;
        float primeiroPasso = 0.5f;   ///< quanto o primeiro espera
        float trava = 0.0f;           ///< quanto dura o pico de agora
        int passos = 0;
        int comeco = 0;               ///< onde comeca a ultima fileira
        int picos = 0;
        int casasDoPico = 0;          ///< quantas casas tudo pula no pico de agora; negativo, para tras
        bool travado = false;
        float proximoRaio = 0.0f;
        std::vector<RaiosVivos> raios;
        int trecho = -1;              ///< a volta e o ato do laco, juntos
        float escuro = 0.0f;
        float racha = -1.0f;          ///< quando o break chegou
        bool estourou = false;
        bool pisouNoFim = false;
        int comandoDoMouse = 0;       ///< 1 apertando
        std::string teclaDoDirecional;
        Vector2 ondeOMouse;
        Vector2 ondeODirecional;
    };
    EstadoDoMotor mMotor;

    // ---- Os truques do motor: ele mexe no proprio jogo (TruquesDoMotor) ----

    /// Os corpos do gigante e das maos dele, que so existem fora da tela, e a tela que se inclina.
    void CriarOsTruques(Actor& palco);
    void DesmontarOsTruques();
    /// O que todo quadro da Fase Final faz antes do ato: a trilha de quem joga, as copias e os professores.
    void AtualizarOsTruques(float te, float deltaTime);

    // ---- As copias (TruquesDoMotor, CopiasDaFinal, FerreiraCopias.cpp) ----

    struct VezDaCopia;
    /// As que seguem quem joga: 'atraso' segundos atras dele, desde 'quando' ate 'ate'.
    void ColarUmaCopia(float quando, float atraso, float ate);
    void AtualizarAsCopias(float te, float deltaTime);
    void MarcarACopia(float te);
    /// A fila marcha, e, apagada, vem outra, se couber ate 'acaba'.
    void AtualizarAFila(float te, float deltaTime, float acaba);
    void DissolverAFila();
    /// O corpo da copia 'k', com a cara de quem joga; na dupla, um de cada, alternados. Um ator que se reusa.
    Actor* CorpoDaCopia(size_t k);
    DrawCopiaComponent* DesenhoDaCopia(size_t k);
    /// O aprendizado de cada uma das 'quantas', do 'desde' em diante no caderno, e a ordem das vezes, que comecam em
    /// 'primeiraVez'.
    void DistribuirOsPapeis(int quantas, int desde, float primeiraVez);
    /// O quadro da copia 'k', com o lugar dela em 'casa' e 'u' (0 a 1) dela ja no campo: a vez, o corpo e o desenho.
    /// Devolve quantas perguntas a acertaram.
    int AtualizarACopia(size_t k, Vector2 casa, float u, float& apanhou, BossProjectile*& p, float te, float deltaTime);
    /// Ela sai do campo: 'apagada' pelas perguntas, ou porque o tempo dela acabou.
    void SumirACopia(size_t k, BossProjectile*& p, bool apagada);
    /// A vez passa para a proxima da ordem que 'onde' diz que esta em campo, e onde; a seguinte, 'entre' depois.
    void DarAVez(float te, float entre, const std::function<std::optional<Vector2>(size_t)>& onde);
    /// O que ela faz com o que copiou; devolve onde ela esta, que no bote nao e a casa dela.
    Vector2 PassarAVez(VezDaCopia& v, Vector2 casa, float te);
    /// A Duvida da copia de corpo 'corpo', contra o aluno 'aluno'; a que nao vai so reto entra em 'duvidas'.
    void SoltarADuvida(const CopiasDaFinal::Duvida& d, size_t corpo, size_t aluno, float te);
    void AtualizarAsDuvidas(float te, float deltaTime);
    void PassarOsEscudos(float te);
    struct ZonaNoChao;
    void DesenharAZona(const ZonaNoChao& x, float te);
    void AtualizarAsZonas(float te);
    void AtualizarAsEstrelas(float te);
    /// A velocidade de quem joga, em px/s; parado, zero.
    [[nodiscard]] Vector2 OndeAnda(size_t aluno) const;
    /// As vezes, o chao e as estrelas saem do campo, e as Duvidas soltas ficam com a velocidade que tinham.
    void RecolherAsCopias();

    // ---- Os professores (AulasDaFinal, FerreiraProfessores.cpp) ----

    struct ProfessorVivo;
    /// new Thiago(): o proximo da lista de QuemVolta que nao esta em campo entra, arrastado pelo mouse em 'entra'
    /// segundos, e fica ate cair, 'minimo' passos de aula pelo menos. Com o campo cheio, o mais antigo sai. 'anuncia': o
    /// nome da funcao dele no meio da tela.
    void ChamarOProfessor(float te, float entra, int minimo, bool anuncia);
    /// Ele sai do campo, e o que pos na grade se desfaz com ele.
    void DispensarOProfessor(size_t k);
    void DispensarOsProfessores();
    void AtualizarOsProfessores(float te, float deltaTime);
    /// O quadro de um deles; devolve se ele ainda esta de pe.
    bool AtualizarOProfessor(ProfessorVivo& p, float te, float deltaTime);
    /// No passo do laco, a aula de cada um: Thiago::atualizar(dt). Devolve se sao eles que poem os blocos, e nao o motor.
    bool PassoDosProfessores(float te);
    /// Onde esta cada um dos que jogam; sempre ha um.
    [[nodiscard]] std::vector<MotorDoJogo::Casa> CasasDosAlunos() const;
    [[nodiscard]] std::vector<MotorDoJogo::Casa> CasasDosProfessores(const ProfessorVivo* menos = nullptr) const;
    /// A cor da vaga: a dos blocos de quem esta nela, e a do contorno e da etiqueta dele.
    static SDL_Color CorDaVaga(int vaga);

    /// A tela nas maos dele, com o que cai la dentro: nasce de 'comeca' a 'acaba', e o que ja caia segue caindo.
    void AtualizarAGravidade(float te, float deltaTime, float comeca, float acaba);
    /// O mouse mira um ponto do campo e clica nele: um anel.
    void AtualizarOClique(float te, float comeca, float acaba);

    // ---- A tela em perspectiva (PalcoEm3D, FerreiraPalco.cpp) ----

    /// As chamadas de 'de' a 'ate', com 'ha' segundos do roteiro; em 'acaba' o que ainda esta em campo se desfaz.
    void SeguirORoteiro(const PalcoEm3D::Chamada* de, const PalcoEm3D::Chamada* ate, float ha, float acaba, float te);
    void Chamar(const PalcoEm3D::Chamada& c, float te);
    /// Tudo o que ja foi chamado, e os cacos.
    void AtualizarOPalco(float te, float deltaTime);
    void DissolverOPalco();
    void NascerAParede();
    void AtualizarOsCubos(float deltaTime);
    void AtualizarOChao(float deltaTime);
    void AtualizarAsNaves(float te, float deltaTime);
    void AtualizarAsTorres(float te);
    void AtualizarOsQueCaem(float te);
    void NascerORolo(float x, float te);
    void AtualizarORolo(float te, float deltaTime);
    /// Os cacos que voam de 'onde', a 'altura' do chao: so desenho.
    void Estilhacar(Vector2 onde, float altura, SDL_Color cor, int quantos);
    /// Quem esta no pedaco de chao que um solido ocupa leva o golpe.
    void Pisotear(const MotorDoJogo::Caixa& chao, const std::string& causa);
    void PorOsSolidos(std::vector<DrawTelaInclinadaComponent::Solido>& s, float te) const;
    /// Para o piloto da simulacao: o ponto fora de todas as ZonasDoPiloto mais perto de 'aluno' - o dele mesmo, se ja
    /// serve. Sem zona nenhuma, nada.
    [[nodiscard]] std::optional<Vector2> LugarLivre(Vector2 aluno) const;
    /// A tela vai para onde 'mTruques' a quer, e o gigante com ela.
    void AtualizarATela(float deltaTime);
    /// bool jogando = true: enquanto nao se le "false", o laco segue. Devolve se acabou.
    bool AtualizarOJogando(float te, float deltaTime);
    /// O atalho do teclado, ou o que o dt virou.
    void EscreverOTruque(const std::string& texto, Vector2 onde, SDL_Color moldura);
    /// Gasta as perguntas que chegam ao circulo, e devolve quantas foram: com PerguntasEm elas valem nota, como as que
    /// acertam o motor.
    int GastarPerguntasEm(Vector2 centro, float raio);
    int PerguntasEm(Vector2 centro, float raio);

    struct CopiaViva {
        size_t aluno = 0;
        float quando = 0.0f;              ///< quando ela aparece; apagada, a proxima no lugar dela
        float atraso = 0.0f;
        float ate = 0.0f;
        float levou = 0.0f;
        float apanhou = 0.0f;
        BossProjectile* p = nullptr;
    };
    /// A vez de uma copia (CopiasDaFinal::TemposDe).
    struct VezDaCopia {
        size_t corpo = 0;
        CopiasDaFinal::Papel papel;
        float desde = 0.0f;
        size_t aluno = 0;                 ///< em quem ela mira
        Vector2 alvo;                     ///< onde ele estava quando ela travou
        CopiasDaFinal::Investida bote;
        int soltos = 0;                   ///< as levas que ja sairam; no que e uma coisa so, um
        int comeu = 0;                    ///< as perguntas que pararam no escudo
        Vector2 rumo;                     ///< o olho: para onde quem joga ia, e quando ele atirou
        float piscou = -1.0f;
    };
    struct DuvidaNoAr {
        CopiasDaFinal::Duvida d;
        float desde = 0.0f;
        size_t corpo = 0;                 ///< a copia que a soltou
        size_t aluno = 0;
        BossProjectile* p = nullptr;
    };
    struct ZonaNoChao {
        CopiasDaFinal::Zona z;
        float desde = 0.0f;
        bool valeu = false;
    };
    struct EstrelaNoAr {
        Vector2 de;
        Vector2 alvo;
        float desde = 0.0f;
        BossProjectile* p = nullptr;
    };
    struct ProfessorVivo {
        int vaga = 0;                     ///< de 0 a AulasDaFinal::kDeUmaVez - 1: nunca a de outro que esteja em campo
        int prova = 0;
        bool anuncia = false;
        Actor* corpo = nullptr;
        std::string chefe;                ///< de quem e a aula (AulasDaFinal::NoPasso)
        std::string nome;                 ///< como a classe se chama: Thiago
        MotorDoJogo::Casa casa;
        int rumo = 0;
        Vector2 onde;                     ///< onde ele aparece, a caminho da casa
        float entrou = 0.0f;
        float entra = 0.0f;               ///< quanto o mouse leva para o trazer
        float vida = 0.0f;
        float levou = 0.0f;
        float apanhou = 0.0f;
        int minimo = 0;
        int passos = 0;                   ///< os da aula; negativo, antes dela
        float comecou = -1.0f;
        AulasDaFinal::Memoria memoria;
        BossProjectile* p = nullptr;
    };
    struct CuboDeOuro {
        BossProjectile* p = nullptr;      ///< um dos de 'cubos'
        int vida = 0;
        float apanhou = 0.0f;
    };
    struct CaixaSolta {
        BossProjectile* p = nullptr;
        int vida = 0;
    };
    struct NaveViva {
        int vida = 0;
        Vector2 onde;
        float inclina = 0.0f;
        float apanhou = 0.0f;
        BossProjectile* p = nullptr;
    };
    struct FormacaoViva {
        PalcoEm3D::Coisa forma = PalcoEm3D::Coisa::Cunha;
        float desde = 0.0f;
        float eixo = 0.0f;
        float proximoTiro = 0.0f;
        std::vector<NaveViva> naves;
    };
    struct TorreViva {
        PalcoEm3D::Torre t;
        float desde = 0.0f;
        bool caiu = false;
    };
    struct CuboQueCai {
        Vector2 onde;
        float desde = 0.0f;
        float gira = 0.0f;
        bool caiu = false;
    };
    struct RoloVivo {
        PalcoEm3D::Rolo r;
        float passo = 0.0f;               ///< quando o passo de agora comecou
        float vida = PalcoEm3D::kVidaDoRolo;
        float levou = 0.0f;
        float apanhou = 0.0f;
        bool bateu = false;
    };
    struct Lasca {
        Vector2 p;
        float h = 0.0f;
        Vector2 v;
        float sobe = 0.0f;
        float lado = 0.0f;
        float gira = 0.0f;
        float vida = 0.0f;
        SDL_Color cor{};
    };
    struct EstadoDoPalco {
        size_t chamadas = 0;              ///< quantas do roteiro ja vieram
        bool fechou = false;
        PalcoEm3D::Coisa cena = PalcoEm3D::Coisa::Parede;   ///< a ultima chamada
        std::vector<CuboDeOuro> ouro;
        std::vector<FormacaoViva> formacoes;
        std::vector<TorreViva> torres;
        std::vector<CuboQueCai> quedas;
        std::optional<RoloVivo> rolo;
        int rolos = 0;                    ///< quantos ja vieram: Cubo (1), Cubo (2)
        float outroRolo = -1.0f;          ///< quando vem o proximo
        float acaba = 0.0f;               ///< e quando a tela volta para o lugar
        std::vector<Lasca> cacos;
        size_t cacosFeitos = 0;
        float proximoAnel = 0.0f;
        float velocidade = TruquesDoMotor::kVelocidadeDosCubos;   ///< a do chao, e quanto ele ja correu
        float correu = 0.0f;
        float tremor = 0.0f;
    };
    /// Os atores duram a luta inteira; o resto e do ato em curso (DesmontarOsTruques).
    DrawTelaInclinadaComponent* mTela = nullptr;
    Actor* mGigante = nullptr;
    std::array<Actor*, 2> mMaosDoGigante{};
    std::vector<Actor*> mCorposDasCopias;
    std::map<int, Actor*> mCorposDosProfessores;
    std::vector<EtiquetaDeCodigo*> mEtiquetasDosTruques;
    std::vector<EtiquetaDeCodigo*> mEtiquetasDasCopias;   ///< o nome do que a copia 'k' copiou, na vez dela
    std::vector<EtiquetaDeCodigo*> mEtiquetasDosProfessores;   ///< uma por vaga
    std::vector<EtiquetaDeCodigo*> mEtiquetaDoJogando;
    std::array<Trilha, 2> mTrilhas;
    static constexpr int kOrdemDaTela = -1000;        ///< antes de tudo o que a luta desenha
    static constexpr int kOrdemDoFimDoCampo = 250;    ///< depois do campo, antes da faixa da nota
    static constexpr int kOrdemDoFimDaTela = 700;     ///< depois da HUD, antes da pausa
    struct EstadoDosTruques {
        std::vector<CopiaViva> copias;
        size_t coladas = 0;
        std::optional<TruquesDoMotor::Fila> fila;
        float filaDesde = 0.0f;
        float filaAcabou = -1.0f;         ///< quando a ultima copia dela se apagou
        float proximoPassoDaFila = 0.0f;
        float proximoTiroDaFila = 0.0f;
        std::array<BossProjectile*, TruquesDoMotor::kNaFila> naFila{};
        std::array<float, TruquesDoMotor::kNaFila> apanhou{};
        /// O que cada copia em campo copiou, e a vez delas.
        std::vector<CopiasDaFinal::Papel> papeis;
        std::vector<int> ordemDasVezes;
        size_t vezesFeitas = 0;           ///< em que ponto da ordem se esta
        size_t vezesDadas = 0;            ///< quantas foram no ato: na dupla, uma em cada aluno
        float proximaVez = 0.0f;
        std::vector<VezDaCopia> vezes;
        std::vector<DuvidaNoAr> duvidas;
        std::vector<ZonaNoChao> zonas;
        std::vector<EstrelaNoAr> estrelas;
        std::vector<ProfessorVivo> professores;   ///< o mais antigo primeiro
        size_t professoresChamados = 0;
        int passosDesdeOProfessor = 0;            ///< desde que o ultimo foi chamado
        /// A tela: para onde ela vai (0 ou 1), onde esta, e o giro dela nas maos dele.
        bool querTombar = false;
        bool querPegar = false;
        float tombada = 0.0f;
        float pega = 0.0f;
        float gira = 0.0f;
        std::vector<BossProjectile*> cubos;
        float vao = -1.0f;
        EstadoDoPalco palco;
        std::vector<BossProjectile*> gotas;
        float proximaGota = 0.0f;
        std::vector<CaixaSolta> caixas;
        float proximaCaixa = 0.0f;
        std::optional<Vector2> clique;    ///< onde o mouse mira, no campo
        float proximoClique = TruquesDoMotor::kPegaEm + TruquesDoMotor::kPrimeiroClique;
        float clicou = 0.0f;
        float mira = 0.0f;                ///< quanto a mao ja foi ate la, e onde e isso na tela
        Vector2 ondeClica;
        bool jogando = false;
        float levou = 0.0f;
        float tremeu = 0.0f;
        std::optional<Vector2> mouse;     ///< onde o mouse aperta agora, quando o truque o chama
    };
    EstadoDosTruques mTruques;

    // ---- As cores ----

    /// O motor: o ciano do cursor, o laranja do passo e a luz do raio.
    static constexpr SDL_Color kCiano = {90, 235, 255, 230};
    static constexpr SDL_Color kLaranja = {255, 160, 70, 220};
    static constexpr SDL_Color kRaio = {255, 246, 200, 255};
    static constexpr SDL_Color kGuia = {235, 240, 255, 110};
    static constexpr SDL_Color kSeguro = {90, 255, 150, 22};
    static constexpr SDL_Color kVazio = {235, 240, 255, 70};
    static constexpr SDL_Color kPerigo = {255, 90, 80, 210};
    static constexpr SDL_Color kOuro = {255, 214, 90, 220};
    static constexpr SDL_Color kMagenta = {255, 60, 230, 200};
    static constexpr SDL_Color kSave = {110, 170, 255, 220};
    /// O FPS: o rastro do vermelho (o tamanho e a velocidade) e o frio da camera lenta.
    static constexpr SDL_Color kRastro = {255, 110, 90, 150};
    static constexpr SDL_Color kFrio = {110, 220, 255, 235};
    /// O chao do jogo de plataforma: a faixa, a linha de cima e as juntas dos ladrilhos.
    static constexpr SDL_Color kChaoFundo = {26, 30, 54, 215};
    static constexpr SDL_Color kChaoLinha = {175, 185, 235, 235};
    static constexpr SDL_Color kChaoJunta = {95, 105, 160, 170};
    /// A cobrinha: o corpo verde de fliperama, o escuro das juntas, e o aviso de onde ela entra.
    static constexpr SDL_Color kCobra = {110, 230, 120, 245};
    static constexpr SDL_Color kCobraEscura = {40, 120, 60, 245};
    /// Os poderes: o do aluno e o do professor.
    static constexpr SDL_Color kDoAluno = {120, 220, 255, 230};
    static constexpr SDL_Color kDoProfessor = {255, 120, 90, 230};
};
