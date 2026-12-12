//
// O chefe da INF 332 - Projeto e Analise de Algoritmos.
//

#pragma once

#include <array>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <SDL_pixels.h>

#include "../Boss.h"
#include "../../../Attacks/Caixeiro.h"
#include "../../../Attacks/Hanoi.h"
#include "../../../Attacks/Paradigmas.h"
#include "../../../Attacks/Rainhas.h"

class BossProjectile;

/// O professor de Projeto e Analise de Algoritmos (INF 332). Cada prova e um algoritmo rodando no
/// campo, e cada luta sorteia o que ele faz - nenhuma prova e igual a outra:
///   1. as Torres de Hanoi - o plano de lances, os desvios e os erros dele;
///   2. uma tecnica de projeto, sorteada - o guloso, a divisao e conquista ou a programacao dinamica;
///   3. o backtracking das N rainhas, num tabuleiro do tamanho do campo;
///   e o exame, o caixeiro viajante - o vizinho mais proximo, o 2-opt e os clientes que mudam.
///
/// Toda prova se refaz sozinha: o que o Ponto Extra limpa volta no quadro seguinte, porque o que
/// anda e o algoritmo, e nao os projeteis.
///
/// Ele anda conforme a prova pede, mas devagar e parando (o movimento Conduzido com parada, em
/// fases.json): em cada lugar fica um tempo parado - a vez de o aluno acerta-lo.
class Arroyo : public Boss {
public:
    explicit Arroyo(Scene* scene);
    ~Arroyo() override = default;

    void OnUpdate(float deltaTime) override;
    [[nodiscard]] std::optional<Vector2> AlvoDoMovimento() const override;
    void AoTerminarABatalha() override;
    /// No Hanoi, a conta do disco no ar que caiu (na dupla, o fio da explicacao): fica de fora ate
    /// o disco pousar.
    void OnDerrubou(BossProjectile* qual) override;

private:
    // ---- A luta sorteada ----

    void SortearALuta();
    bool mLutaSorteada = false;

    /// A sequencia de uma fase na vez 'mVez' que ela comeca nesta luta: a fase repetida (depois do
    /// exame) nao repete o que fez.
    [[nodiscard]] Variacao::Sorteio SorteioDaVez(const char* fase) const;
    int mVez = 0;

    // ---- O que as fases dividem ----

    /// O primeiro que nasceu, ja com a cara e a escala; nullptr se nao nasceu nada. Com 'velocidade',
    /// nasce andando: o WaveAttack poe a velocidade do disparo no primeiro quadro do projetil
    /// (ActivateBehavior), e uma velocidade dada antes disso se perderia.
    BossProjectile* Um(const char* gatilho, Vector2 onde, const std::string& cara, float escala = 1.0f,
                       std::optional<Vector2> velocidade = std::nullopt);

    [[nodiscard]] float AnguloAteOAluno(Vector2 de) const;
    /// Um leque de 'quantos' mirado no aluno, mais aberto quanto mais tiros.
    void LequeNoAluno(const char* gatilho, Vector2 de, int quantos);

    /// A fase em que o professor estava no quadro anterior: a troca desmonta a anterior.
    std::string mFase;
    void Desmontar();

    static constexpr int kOrdemDasLinhas = 82;
    /// Os circulos dele sao mais redondos que o padrao (Boss::Circulo).
    void Circulo(Vector2 centro, float raio, SDL_Color cor, int lados = 36) { Boss::Circulo(centro, raio, cor, lados); }
    /// Uma linha grossa: tres lado a lado.
    void Grossa(Vector2 de, Vector2 ate, SDL_Color cor);

    std::optional<Vector2> mAlvo;
    [[nodiscard]] float AlturaDoProfessor() const;

    /// A fase da vez ja tirou os sorteios dela? A troca de fase (Desmontar) zera.
    bool mComecou = false;

    // ---- Fase 1: as Torres de Hanoi ----

    void AtualizarTorre(float t);
    void DesmontarTorre();
    Hanoi::Degrau mDegrauDaTorre;
    Hanoi::Plano mPlano;
    Hanoi::Palco mPalco;
    std::vector<Hanoi::Rota> mRotas;
    std::vector<float> mInicios;
    Hanoi::Torres mTorres;
    int mAplicados = 0;            ///< os lances do plano que ja estao nas torres
    bool mBateu = false;           ///< o erro da vez ja bateu
    Vector2 mOndeBateu;
    float mQuandoBateu = -10.0f;
    float mQuandoFicouPronta = -10.0f;
    int mOndeFicouPronta = 0;
    std::vector<std::vector<BossProjectile*>> mContas;   ///< por disco (o indice e disco - 1)
    /// As contas lascadas de cada disco no ar (na dupla, pelo fio ou pelo tiro): nao voltam ate ele
    /// pousar - o disco atravessa o campo com o buraco, e pousa inteiro.
    std::vector<std::vector<bool>> mLascadas;
    std::array<BossProjectile*, Hanoi::kPinos> mRotulos{};
    [[nodiscard]] float XDoPino(int pino) const;
    /// O centro do disco 'disco' em repouso, pelas torres de agora.
    [[nodiscard]] Vector2 EmRepouso(int disco) const;
    /// Poe as contas do disco em 'centro'. So o disco 'voando' machuca; os das pilhas sao cenario.
    void PorODisco(int disco, Vector2 centro, bool voando);
    static constexpr Uint8 kApagado = 150;
    /// A rota; tracejada (o aviso), com o trecho 'cheio' (0 a 1) ja firme: o disco sai quando enche.
    void DesenharRota(const Hanoi::Rota& rota, SDL_Color cor, float cheio);

    // ---- Fase 2: a tecnica sorteada ----

    void AtualizarParadigmas(float t);
    void DesmontarParadigmas();
    Paradigmas::Tecnica mTecnica = Paradigmas::Tecnica::Guloso;
    Paradigmas::Degrau mDegrauDosParadigmas;
    Variacao::Sorteio mSorteioDosParadigmas{0u};

    // O guloso.
    void AtualizarGuloso(float t);
    int mTrocoDaVez = -1;
    Paradigmas::Troco mTroco;
    std::vector<int> mMoedas;
    size_t mMoedaDaVez = 0;
    float mProximaMoeda = 0.0f;
    bool mDesperdicioPago = false;

    // A divisao e conquista: o quicksort.
    void AtualizarQuicksort(float t);
    Paradigmas::Ordenacao mOrdenacao;
    float mInicioDaOrdenacao = -1.0f;
    int mNivelDaVez = -1;
    bool mNivelAssentou = false;
    std::array<BossProjectile*, Paradigmas::kElementos> mElementos{};
    /// Onde o valor 'valor' esta depois do nivel 'nivel' (-1: o vetor do comeco).
    [[nodiscard]] Vector2 LugarDoValor(int valor, int nivel) const;

    // A programacao dinamica: a tabela.
    void AtualizarTabela(float t);
    std::vector<int> mOrdemDosPares;
    int mTabelaDaVez = -1;
    float mInicioDaTabela = 0.0f;
    std::string mPalavraA, mPalavraB;
    std::vector<std::vector<int>> mTabela;
    std::vector<std::vector<std::pair<int, int>>> mOndas;
    std::vector<std::pair<int, int>> mCaminho;
    size_t mOndaDaVez = 0;
    size_t mCasaDoCaminho = 0;
    int mLugarDaTabela = -1;
    float mCentroDaTabela = 0.0f;
    float mXDaOnda = 0.0f;
    std::vector<std::vector<BossProjectile*>> mCasas;
    [[nodiscard]] float TopoDaTabela() const;
    /// Quando a tabela da vez acaba: as ondas, o caminho e a pausa.
    [[nodiscard]] float FimDaTabela() const;

    // ---- Fase 3: as N rainhas ----

    void AtualizarRainhas(float t);
    void DesmontarRainhas();
    Rainhas::Degrau mDegrauDasRainhas;
    Variacao::Sorteio mSorteioDasRainhas{0u};
    int mTamanho = 8;
    Rainhas::Procura mProcura;
    float mInicioDaProcura = -1.0f;
    int mPassosFeitos = 0;
    bool mSolucaoAtirou = false;
    struct Rainha {
        BossProjectile* p = nullptr;
        int coluna = -1;
        float nasceu = 0.0f;
        float ultimoPulso = -1.0f;
    };
    std::vector<Rainha> mRainhas;   ///< por linha
    int mUltimaColuna = 0;
    [[nodiscard]] SDL_FRect Tabuleiro() const;
    [[nodiscard]] Vector2 Casa(int linha, int coluna) const;
    /// As oito direcoes da rainha em 'de', um tiro por direcao.
    void Pulso(const char* gatilho, Vector2 de, float velocidade);
    void LinhasDaRainha(int linha, int coluna, SDL_Color cor, bool tracejada);

    // ---- O exame: o caixeiro viajante ----

    void AtualizarCaixeiro(float t, float deltaTime);
    void DesmontarCaixeiro();
    Caixeiro::Degrau mDegrauDoCaixeiro;
    Variacao::Sorteio mSorteioDoCaixeiro{0u};
    std::vector<Vector2> mOndeCidades;
    std::vector<BossProjectile*> mCidades;
    std::vector<int> mVizinho;      ///< a rota do vizinho mais proximo, montada aresta por aresta
    std::vector<int> mRota;         ///< vazia enquanto o vizinho monta
    float mProximaTroca = 0.0f;
    size_t mClientesQueChegaram = 0;
    int mArestasMontadas = 0;
    struct Mudanca {
        int cidade = -1;
        Vector2 de;
        Vector2 para;
        float comeco = 0.0f;
    };
    std::optional<Mudanca> mMudanca;
    struct Vendedor {
        BossProjectile* p = nullptr;
        Vector2 onde;
        int alvo = 0;               ///< a cidade para onde ele vai
        int sentido = 1;
    };
    std::vector<Vendedor> mVendedores;
    struct Risco {
        Vector2 de;
        Vector2 para;
        float ate = 0.0f;
    };
    std::vector<Risco> mRiscos;     ///< as arestas que o 2-opt tirou, riscadas por um instante
    Vector2 mOndeMexeu;
    [[nodiscard]] SDL_FRect Mapa() const;
    void SairOsVendedores();

    static constexpr SDL_Color kPino = {200, 214, 235, 150};
    static constexpr SDL_Color kArcoCerto = {150, 220, 200, 120};
    static constexpr SDL_Color kArcoErrado = {255, 110, 90, 150};
    static constexpr SDL_Color kPivo = {250, 214, 110, 190};
    static constexpr SDL_Color kGalho = {150, 220, 200, 60};
    static constexpr SDL_Color kCaminho = {150, 240, 160, 170};
    static constexpr SDL_Color kTabuleiro = {200, 200, 230, 32};
    static constexpr SDL_Color kAvisoDaRainha = {255, 150, 175, 150};
    static constexpr SDL_Color kAtaqueDaRainha = {255, 120, 150, 55};
    static constexpr SDL_Color kRota = {250, 214, 110, 150};
    static constexpr SDL_Color kMontando = {150, 220, 200, 120};
    static constexpr SDL_Color kRiscada = {255, 95, 70, 200};
};
