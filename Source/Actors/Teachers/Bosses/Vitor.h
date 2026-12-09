//
// O chefe da INF 310 - Programacao Concorrente e Distribuida.
//

#pragma once

#include <array>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include <SDL_rect.h>

#include "../Boss.h"
#include "../../../Attacks/Correntes.h"
#include "../../../Attacks/Nuvem.h"
#include "../../../Attacks/Semaforo.h"
#include "../../../Attacks/Threads.h"
#include "../../../Attacks/Filosofos.h"
#include "../../../Attacks/Mensagens.h"

class BossProjectile;
class DrawLinhasComponent;
class EtiquetaDeCodigo;
class PainelDeCodigo;
class Player;

/// O professor de Programacao Concorrente e Distribuida (INF 310).
class Vitor : public Boss {
public:
    explicit Vitor(Scene* scene);
    ~Vitor() override = default;

    void OnUpdate(float deltaTime) override;
    [[nodiscard]] std::optional<Vector2> AlvoDoMovimento() const override;
    void AoTerminarABatalha() override;

    /// A fase do fork, que a nuvem abre (Nuvem.h).
    static constexpr const char* kFaseDoFork = Nuvem::kFaseDoFork;

protected:

private:
    // ---- O que as fases dividem ----


    /// Dispara 'gatilho' em 'onde' e devolve os projeteis que nasceram (o mesmo do Luizinho).
    std::vector<BossProjectile*> DispararEm(const char* gatilho, Vector2 onde, int quantos = 0,
                                            std::optional<float> centro = std::nullopt,
                                            std::optional<float> abertura = std::nullopt,
                                            float rapidez = 1.0f);



    /// Como o aluno anda: a velocidade media dos ultimos instantes, e nao a do quadro.
    void AcompanharOAluno(float deltaTime);
    Vector2 mVelocidadeDoAluno = Vector2::Zero;
    Vector2 mUltimaDoAluno = Vector2::Zero;
    bool mViuOAluno = false;
    static constexpr float kMemoriaDoAndar = 0.25f;


    /// Para onde o movimento "Conduzido" leva o professor.
    std::optional<Vector2> mAlvo;

    /// O acaso de cada fase nesta luta - o escalonador, as threads, a latencia, o jantar -, da semente
    /// da batalha. Criado na primeira vez e nunca recomecado: a volta seguinte pela fase continua a
    /// sequencia, e nao a repete.
    Variacao::Sorteio& Acaso(const std::string& fase);
    std::map<std::string, Variacao::Sorteio> mAcasos;

    static constexpr int kOrdemDasLinhas = 80;

    // ---- As correntes: nas fases 1 e 2, dos quatro cantos (Correntes.h) ----

    void AtualizarCorrentes(float deltaTime);
    void ComecarRajada(float agora);
    void DesenharCorrentes();

    /// O aluno livre (nao acorrentado) mais perto de 'de', pela posicao em Battle::Jogadores; -1 se
    /// todos estao presos.
    [[nodiscard]] int AlunoLivreMaisPerto(Correntes::Ponto de) const;
    [[nodiscard]] bool AlunoLivre(int i) const;

    /// Uma corrente em campo, e a ponta dela: o projetil que acorrenta. A ponta nasce quando ela
    /// aparece e nao volta - a que pega ou quebra segue sem ela.
    struct CorrenteEmCampo {
        Correntes::Corrente c;
        BossProjectile* ponta = nullptr;
        bool teveAPonta = false;
    };
    std::vector<CorrenteEmCampo> mCorrentes;
    Correntes::Degrau mDegrauDasCorrentes;

    /// O que fica por cima dos alunos (a algema no tornozelo): mLinhas fica por baixo deles.
    DrawLinhasComponent* mLinhasPorCima = nullptr;
    static constexpr int kOrdemDasLinhasPorCima = 105;
    std::string mFaseDasCorrentes;
    float mProximaRajada = 0.0f;
    bool mRajadaSaindo = false;
    static constexpr const char* kAcasoDasCorrentes = "correntes";

    // ---- A fase 1: os semaforos ----

    void AtualizarSemaforos();
    void MontarSemaforos();
    void DesmontarSemaforos();
    void ComecarRodadaDoSemaforo(int k);
    void SoltarAsPilhas(bool matando);
    void Mandar(int thread);
    void Acordar(int thread);
    void MoverInstrucoes(float t);
    void PintarThreads();
    void DesenharSemaforos();

    bool mNosSemaforos = false;
    int mRodadaDoSemaforo = -1;
    float mInicioDaRodada = 0.0f;
    Semaforo::Escalonador mEscalonador;
    std::vector<float> mColunas;

    /// O que esta batalha sorteou para a fase (a ordem das rodadas, o s do
    /// contador, o passo das colunas) e o degrau do modo. Sorteados ao montar.
    Semaforo::Plano mPlanoDosSemaforos = Semaforo::PlanoDeSempre();
    Semaforo::Degrau mDegrauDosSemaforos;

    /// Uma instrucao em campo: se ela ja saiu torta da faixa (na corrida).
    struct Instrucao {
        BossProjectile* p = nullptr;
        bool desviou = false;
    };

    /// Uma thread: quantas instrucoes ja mandou, quando manda a proxima (no ritmo dela), as que
    /// descem (ainda livres) e as paradas na pilha - ou girando, na espera ocupada.
    struct Thread {
        int mandadas = 0;
        float proximaEm = 0.0f;
        Semaforo::Ritmo ritmo;
        std::vector<Instrucao> descendo;
        std::vector<BossProjectile*> paradas;
        EtiquetaDeCodigo* nome = nullptr;
    };
    std::vector<Thread> mThreads;

    /// As que passaram pela porta e ainda estao descendo: so a corrida as
    /// entorta, uma vez, ao sair da faixa.
    std::vector<Instrucao> mPassando;

    PainelDeCodigo* mSecao = nullptr;
    EtiquetaDeCodigo* mCodigoDaSecao = nullptr;

    /// O aluno estava acorrentado no quadro anterior? A coluna dele fura a
    /// fila na hora em que ele e pego, uma vez por corrente.
    bool mAlunoPreso = false;

    /// Onde o professor fica: ao lado da coluna que ele vai acordar, no meio entre ela e a vizinha
    /// - fora das duas colunas, e fora da pilha.
    static constexpr float kAoLadoDaColuna = Semaforo::kEntreThreads / 2.0f;
    static constexpr float kAlturaDoProfessor = 200.0f;

    static constexpr float kAtrasoDaPerseguicao = 0.2f;
    static constexpr float kForcaDaPerseguicao = 2.4f;
    static constexpr float kDuracaoDaPerseguicao = 2.2f;

    static constexpr int kOrdemDaSecao = 52;
    static constexpr int kOrdemDosNomes = 57;

    // ---- A fase 2: as threads (Threads.h) ----

    void AtualizarThreads(float deltaTime);
    void MontarThreads();
    void DesmontarThreads();
    /// O que a thread 'i' fez no processador.
    void ExecutarNaThread(int i, const Threads::Acontecimento& a);
    /// A thread 'i' perde (ou ganha) o processador: os tiros dela param onde estao (ou voltam a andar
    /// com a velocidade que tinham).
    void CongelarThread(int i, bool congelar);
    /// O pthread_join: tudo volta a andar, o que ficou no buffer sai, e a barreira e o join terminam.
    void JuntarAsThreads();
    void MoverAsCopias(float t);
    void MoverOsItens(float deltaTime);
    void PintarAsThreads(float t);
    void DesenharThreads();

    /// Onde fica a thread 'i' (T1 e o proprio professor), a caixa 'k' do buffer, e o que a barreira da
    /// thread 'i' precisa saber.
    [[nodiscard]] Vector2 VagaDaThread(int i) const;
    /// A vaga mais o balanco de quem esta rodando.
    [[nodiscard]] Vector2 LugarDaThread(int i) const;
    [[nodiscard]] Vector2 CaixaDoBuffer(int k) const;
    [[nodiscard]] Threads::Geometria GeometriaDaThread(int i) const;
    [[nodiscard]] Vector2 PosicaoDaThread(int i) const;

    /// Algum aluno acorrentado? Os tiros que saem enquanto isso vao atras dele.
    [[nodiscard]] bool AlgumAlunoPreso() const;
    void PerseguirSePreso(BossProjectile* p) const;
    /// Atira 'p' (um chip ja em campo) no aluno, na cor da thread 'i', e o poe entre os tiros dela.
    void AtirarNoAluno(int i, BossProjectile* p, float velocidade);

    /// Um tiro de uma thread: a velocidade que ele tinha quando ela perdeu o processador, o ciclo do
    /// fork/join de que ele e, e o trabalhador da barreira que ele e (-1: nenhum, ou ja solto).
    struct TiroDaThread {
        BossProjectile* p = nullptr;
        Vector2 velocidade;
        int ciclo = -1;
        bool juntou = false;
        int trabalhador = -1;
    };

    /// Uma das quatro threads: o programa dela, os tiros, a copia do professor que ela e (T1 e ele
    /// mesmo), o nome embaixo, e a mira do join.
    struct Fio {
        Threads::Rotina rotina;
        std::vector<TiroDaThread> tiros;
        BossProjectile* copia = nullptr;
        EtiquetaDeCodigo* nome = nullptr;
        bool congelada = true;
        int ciclo = -1;
        bool mirando = false;
        Vector2 mira;
    };
    std::array<Fio, Threads::kThreads> mFios{};

    /// Um item do buffer: o chip, e se ja chegou na caixa dele. O mais velho na frente.
    struct Item {
        BossProjectile* p = nullptr;
        bool chegou = false;
    };
    std::deque<Item> mItens;

    bool mNasThreads = false;
    bool mJuntouAsThreads = false;
    Threads::Plano mPlanoDasThreads;
    Threads::Degrau mDegrauDasThreads;
    Threads::Escalonador mEscalonadorDasThreads;
    Threads::Buffer mBuffer;
    EtiquetaDeCodigo* mNomeDoBuffer = nullptr;

    /// O alto do campo, onde as quatro ficam; o nome embaixo de cada uma; o buffer; a barreira.
    static constexpr float kAlturaDasThreads = 118.0f;
    static constexpr float kAbaixoDaThread = 72.0f;
    static constexpr float kAlturaDoBuffer = 244.0f;
    static constexpr float kEntreCaixas = 36.0f;
    static constexpr float kMeiaCaixa = 15.0f;
    static constexpr float kAlturaDaBarreira = 0.47f;
    static constexpr float kMargemDaBarreira = 70.0f;
    /// O item anda do produtor ate a caixa dele a kVelocidadeDoItem.
    static constexpr float kVelocidadeDoItem = 520.0f;
    static constexpr float kRaioDaMira = 22.0f;
    // ---- A fase 3: a troca de mensagens ----

    void AtualizarMensagens();
    void MontarMensagens();
    void DesmontarMensagens();
    void ComecarRodadaDasMensagens(int k);
    void ExecutarMensagem(const Mensagens::Evento& e);
    void MoverEnvelopes(float u);
    void DesenharCanal();

    /// O outro corpo do fork, o servidor - o clone em campo, ou nulo.
    [[nodiscard]] Vitor* Servidor() const;

    /// O plano e o degrau da fase, sorteados no comeco dela: o fork ja leva cada corpo para o lugar
    /// da primeira rodada.
    void SortearMensagens();

    [[nodiscard]] Vector2 PosicaoDe(int processo) const;

    bool mNasMensagens = false;
    int mRodadaDasMensagens = -1;
    float mInicioDasMensagens = 0.0f;
    std::vector<Mensagens::Evento> mRoteiroDasMensagens;

    /// A fase desta batalha (a ordem, as contas da rpc, os lugares) e o degrau
    /// do modo. Sorteados quando os dois saem da nuvem.
    Mensagens::Plano mPlanoDasMensagens = Mensagens::PlanoDeSempre();
    Mensagens::Degrau mDegrauDasMensagens;
    [[nodiscard]] Mensagens::Rodada RodadaDasMensagens(int k) const;
    size_t mProximaMensagem = 0;
    float mRelogioDasMensagens = 0.0f;
    int mChamadaDaRpc = 0;
    bool mEsperandoRpc = false;
    bool mEstourou = false;

    /// Um envelope no canal: de quem saiu, quando, quanto leva, se para na porta (o impasse), e se
    /// chega com a caixa de quem recebe cheia - e estoura na porta.
    struct Envelope {
        BossProjectile* p = nullptr;
        int de = Mensagens::kCliente;
        float saiu = 0.0f;
        float voo = 1.0f;
        bool paraNaPorta = false;
        bool descartado = false;
    };
    std::vector<Envelope> mEnvelopes;

    /// "cliente" e "servidor", embaixo de cada corpo - com a caixa postal, quando ele recebe sem
    /// esperar.
    std::array<EtiquetaDeCodigo*, 2> mNomesDosProcessos{};
    void EscreverOsNomesDosProcessos(float u);
    static constexpr float kAbaixoDoProcesso = 78.0f;
    static constexpr float kAberturaPorDado = 9.0f;

    // ---- A final: o jantar dos filosofos ----

    void AtualizarJantar(float deltaTime);
    void MontarJantar();
    void DesmontarJantar();
    void ComecarRodadaDoJantar(int k);
    void ExecutarNoJantar(const Filosofos::Passo& p);
    void MoverGarfos(float deltaTime);
    void PintarFilosofos();
    void DesenharJantar();
    void FecharCerco(float u);
    void EstourarCerco();

    [[nodiscard]] Vector2 NoCampo(Filosofos::Ponto p) const;

    /// O filosofo mais perto do aluno: e quem o professor escolhe - a vitima
    /// do kill -9, e quem o garcom tira da mesa.
    [[nodiscard]] int FilosofoMaisPerto() const;

    bool mNoJantar = false;
    int mRodadaDoJantar = -1;
    float mInicioDoJantar = 0.0f;
    int mEscolhido = 0;
    Filosofos::Mesa mMesa;

    /// O jantar desta batalha (a ordem das solucoes, quem se senta, de onde o
    /// jantar comeca) e o degrau do modo. Sorteados ao por a mesa.
    Filosofos::Plano mPlanoDoJantar = Filosofos::PlanoDeSempre();
    Filosofos::Degrau mDegrauDoJantar;
    std::vector<Filosofos::Passo> mPassos;
    size_t mProximoPasso = 0;
    float mRelogioDoJantar = 0.0f;

    std::array<EtiquetaDeCodigo*, Filosofos::kFilosofos> mNomesDosFilosofos{};
    std::array<BossProjectile*, Filosofos::kFilosofos> mGarfos{};
    std::array<float, Filosofos::kFilosofos> mProximaGarfada{};

    /// O cerco do deadlock: as esperas ja postas, e quantas ja sairam.
    std::vector<BossProjectile*> mCerco;
    int mPostasNoCerco = 0;
    float mInicioDoCerco = 0.0f;
    bool mCercoAberto = false;

    /// Os nomes dos filosofos ficam por cima do professor (100), e so eles: ele vai ate quem vigia,
    /// e por baixo dele o nome de quem come sumia.
    static constexpr int kOrdemDosFilosofos = 102;

    /// Os garfos andam a kVelocidadeDoGarfo ate onde devem estar.
    static constexpr float kVelocidadeDoGarfo = 520.0f;

    /// O professor vai ate perto de quem ele vigia (kPertoDoEscolhido do caminho do meio da mesa
    /// ate o filosofo), e sem ninguem para vigiar balanca no meio.
    static constexpr float kBalancoNaMesa = 60.0f;
    static constexpr float kRitmoDoBalanco = 1.0f;
    static constexpr float kPertoDoEscolhido = 0.45f;
    static constexpr float kAbertoDaGarfada = 16.0f;

    // ---- O fork pela nuvem, no comeco da fase 3 ----

    /// No comeco da fase 3, uma vez por visita: as nuvens saem dele, se juntam, e o processo se divide
    /// por elas.
    void AtualizarOFork();
    bool mNoFork = false;

    /// O anel de cacos do envelope descartado em 'onde': a caixa de quem recebia estava cheia.
    void Estilhacar(Vector2 onde);

    /// As nuvens em campo: os projeteis no posto das nuvens.
    [[nodiscard]] std::vector<BossProjectile*> Nuvens() const;

    /// Puxa um gatilho das nuvens.
    void DispararNuvem(const char* gatilho);

    /// O angulo, em graus, de 'de' ate 'para'.
    static float Angulo(Vector2 de, Vector2 para);

    [[nodiscard]] float AnguloAdiante(Vector2 de, float rapidez, float quanto) const;

    /// O fork pela nuvem, no corpo original: forma as nuvens, manda os dois corpos para dentro dela,
    /// e a desfaz quando eles saem.
    void ComecarOFork();
    void AtualizarANuvemDoFork();
    void SairDaNuvem();

    /// Um corpo entra no fork pela nuvem (Nuvem::Fork): fica em 'onde', some ou nasce dentro dela,
    /// e quando ela abre anda ate 'destino'.
    void EntrarNaNuvem(Vector2 onde, Vector2 destino, bool nasceuDentro);

    /// Ha quanto tempo o corpo esta no fork (negativo: nao esta), de onde ele
    /// sai e para onde vai.
    float mTempoNoFork = -1.0f;
    bool mNasceuDentro = false;
    Vector2 mSaiDe;
    Vector2 mVaiPara;
    /// O tamanho de cada nuvem quando ela chegou (negativo: ainda nao chegou), e se elas ja voltaram
    /// para cima dele.
    float mEscalaDaNuvem = -1.0f;
    bool mNuvensJuntas = false;

    /// O fork: os tempos dele, e o tamanho da nuvem juntada - as duas viram uma maior que o
    /// professor.
    static constexpr Nuvem::Fork kFork{};
    static constexpr float kEscalaDaNuvemJunta = 5.0f;
    static constexpr const char* kNoFork = "nuvem: fork()";
    std::string mNomeDaFaseDoFork;
};
