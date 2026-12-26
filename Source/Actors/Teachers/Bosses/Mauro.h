//
// O chefe da INF 281 - Pesquisa Operacional 2.
//

#pragma once

#include <array>
#include <optional>
#include <string>
#include <vector>

#include <SDL_pixels.h>

#include "../Boss.h"
#include "../../../Attacks/BranchAndBound.h"
#include "../../../Attacks/Descida.h"
#include "../../../Attacks/FluxoEmRede.h"
#include "../../../Attacks/Simplex.h"

class BossProjectile;
class EtiquetaDeCodigo;

/// O professor de Pesquisa Operacional 2 (INF 281, optativa). Quem pergunta na aula dele ganha uma bala de
/// caramelo, e na prova tambem (Caramelo.h): e a unica bala do jogo que se quer pegar, e a unica coisa que da
/// nota nesta prova. O acerto nele nao paga: enche o anel em volta dele, e cheio, ele joga uma. Cada fase e um
/// capitulo da ementa, e em todas ler o problema vale mais que desviar depressa:
///   1. a programacao linear (Simplex.h) - a regiao viavel protege da chuva, e o Simplex so anda pelos
///      vertices; a seta do objetivo diz em qual deles esta a bala, e depois uma restricao aperta;
///   2. as redes (FluxoEmRede.h) - os pacotes vao da fonte ao destino, e quem corta os arcos finos (o
///      corte minimo) para tudo;
///   3. a programacao inteira (BranchAndBound.h) - o campo se divide em ramos, e o de pior limite e podado;
///   e a repescagem, a programacao nao linear (Descida.h) - tudo desce para o vale mais perto, e a bala de
///   verdade esta no minimo global.
class Mauro : public Boss {
public:
    explicit Mauro(Scene* scene);
    ~Mauro() override = default;

    void OnUpdate(float deltaTime) override;
    void AoTerminarABatalha() override;
    /// So as balas de caramelo pagam; o que os acertos pagariam vira bala jogada (JogarAGuardada).
    [[nodiscard]] bool SoPagaNoQueEntrega() const override { return true; }

    /// O Ponto Extra dele e uma bala de caramelo, e quem a pega ganha tambem o que toda bala da.
    [[nodiscard]] const char* FolhaDoPontoExtra() const override;
    void AoPegaremOPontoExtra(Vector2 onde) override;

    /// Para onde vai o piloto da simulacao (PilotoDoAluno), que esta em 'eu': a bala de verdade mais perto
    /// dele, ou, sem nenhuma, 'quer'. Na programacao inteira, sem sair do ramo que fica - e o que faz quem le
    /// os limites. Sem nada, o de sempre.
    [[nodiscard]] std::optional<Vector2> LugarDoPiloto(Vector2 quer, Vector2 eu) const;

private:
    // ---- A luta ----

    void SortearALuta();
    bool mLutaSorteada = false;
    Variacao::Sorteio mSorteio{0u};
    std::string mFase;
    float mRelogio = 0.0f;
    float mTempoAntes = 0.0f;                     ///< o relogio da fase no quadro passado
    float mProximoLeque = 0.0f;
    /// Antes de qualquer disparo do quadro: o que morreu no quadro passado e esquecido (o pool o reaproveita).
    void EsquecerOsMortos();
    /// Tira o que a fase armou. As balas jogadas e ainda no chao ficam: quem as ganhou ainda pode pega-las.
    void Desmontar();

    static constexpr int kOrdemDasLinhas = 82;
    /// O primeiro que nasceu, ja com a cara e andando a 'velocidade' (parado, sem ela).
    BossProjectile* Um(const char* gatilho, Vector2 onde, const char* cara, std::optional<Vector2> velocidade = std::nullopt);
    /// O leque do professor, mirado no aluno, de tempos em tempos.
    void Leque(float t, int quantos, float cada);
    /// Um anel de 'quantos' tiros em volta de 'onde'.
    void Anel(Vector2 onde, int quantos, float velocidade);
    /// Uma linha de 'grossura' px.
    void Grossa(Vector2 de, Vector2 ate, SDL_Color cor, int grossura);
    /// Uma seta de 'de' a 'ate'.
    void Seta(Vector2 de, Vector2 ate, SDL_Color cor);

    // Os rotulos curtos do campo, reaproveitados a cada quadro.
    std::vector<EtiquetaDeCodigo*> mRotulos;
    std::size_t mRotulosUsados = 0;
    void Rotulo(const std::string& texto, Vector2 onde, SDL_Color tinta, int largura = 90, int altura = 24);
    void EsconderRotulosSobrando();

    // ---- As balas de caramelo ----

    struct Bala {
        BossProjectile* p = nullptr;
        Vector2 de;
        Vector2 para;
        float nasceu = 0.0f;       ///< no relogio da luta
        float espera = 0.0f;       ///< quanto fica no chao; zero, ate alguem a tirar
        bool deVerdade = true;     ///< falsa: so o papel
        int vale = 1;              ///< quantas balas ela paga (Caramelo::Vale)
        bool daFase = false;       ///< a que a fase pos num lugar dela, e tira
    };
    std::vector<Bala> mBalas;
    int mJogadas = 0;
    float mProximaJogada = 0.0f;                  ///< no relogio da luta
    /// O papel vazio que alguem abriu: onde, e desde quando.
    std::vector<std::pair<Vector2, float>> mPapeis;
    void Jogar(Vector2 de, Vector2 para, float espera, int vale = 1);
    /// Com o anel cheio (Battle::GanhoGuardado), joga uma bala em algum lugar do campo.
    void JogarAGuardada();
    /// O lugar da proxima jogada: sorteado, longe dos alunos e no que esta aberto.
    [[nodiscard]] Vector2 LugarDaJogada();
    /// Nas fases extras do semestre, a bala de cada etapa (Caramelo::DaExtra).
    void DeixarADaExtra(float t);
    int mEtapaDaExtra = -1;
    /// O anel em volta do professor: quanto falta para a proxima bala. No comeco da luta, diz a regra.
    void DesenharOAnel();
    /// Tira as balas que 'quais' escolhe.
    template <typename Quais>
    void TirarAsBalas(Quais quais);
    /// Uma bala da fase, ja no lugar.
    void Deixar(Vector2 onde, bool deVerdade, float espera = 0.0f);
    void TirarAsDaFase();
    /// Tira a bala da fase que esta em 'onde': o Simplex chegou antes.
    void Recolher(Vector2 onde);
    void AtualizarAsBalas();
    /// O que toda bala da: a nota e a onda curta em volta de quem a pegou.
    void Adocar(Vector2 onde, float nota);

    // ---- Fase 1: a programacao linear ----

    void AtualizarSimplex(float t, float deltaTime);
    /// O objetivo novo e o caminho ate o otimo dele, a partir do vertice mais perto do pivo.
    void NovoObjetivo(float t);
    /// Anda com o pivo de vertice em vertice, com o anel em cada um. 'parado': uma restricao esta apertando.
    void AndarComOPivo(float t, float deltaTime, bool parado);
    /// A chuva do que e inviavel: cai de cima e dos lados, e se desfaz na borda da regiao.
    void ChoverForaDaRegiao(float t);
    void DesenharARegiao(float t);
    [[nodiscard]] Vector2 CentroDaRegiao() const;
    Simplex::Degrau mDegrauDoSimplex;
    bool mTemRegiao = false;
    std::vector<Simplex::Restricao> mDaLuta;      ///< as restricoes sorteadas, sem aperto
    std::vector<Simplex::Restricao> mRestricoes;  ///< as de agora
    std::array<int, 2> mQuemAperta{};
    std::vector<Vector2> mVertices;
    Vector2 mObjetivo;
    std::vector<int> mCaminho;
    std::size_t mPasso = 0;
    Vector2 mPivoOnde;                            ///< contado do centro
    BossProjectile* mPivo = nullptr;
    float mPivoVoltaEm = 0.0f;                    ///< no relogio da luta, depois que uma onda o levou
    float mPivoEsperaAte = 0.0f;
    bool mNoOtimo = false;
    bool mApertava = false;
    float mProximaGota = 0.0f;
    std::vector<BossProjectile*> mGotas;

    // ---- Fase 2: as redes ----

    void AtualizarRede(float t, float deltaTime);
    void NovaRede(float t);
    void AndarComOsPacotes(float t, float deltaTime);
    /// As Duvidas nos arcos finos.
    void RomperOGargalo(float t);
    void DesenharARede(float t);
    [[nodiscard]] Vector2 LugarDoNo(int no) const;
    [[nodiscard]] Vector2 MeioDoArco(std::size_t arco) const;
    FluxoEmRede::Degrau mDegrauDaRede;
    std::vector<FluxoEmRede::Arco> mArcos;
    std::vector<int> mFluxo;
    std::vector<std::size_t> mCorte;
    std::vector<float> mVidaDoArco;
    std::vector<float> mApanhouEm;
    struct Pacote {
        BossProjectile* p = nullptr;
        std::size_t arco = 0;
        float andado = 0.0f;
    };
    std::vector<Pacote> mPacotes;
    std::array<int, FluxoEmRede::kNos> mVezDoNo{};
    /// O arco por onde sai o proximo pacote de 'no', revezando entre os que tem fluxo (-1: nenhum).
    int ArcoDaVez(int no);
    float mProximoPacote = 0.0f;
    int mEntregues = 0;
    float mDestinoAtiraEm = 0.0f;                 ///< o destino cheio pisca ate la; zero, nao esta
    int mVezDaRede = 0;
    bool mEspelhada = false;
    float mProximaRede = 0.0f;                    ///< quando nasce a seguinte, depois do corte

    // ---- Fase 3: a programacao inteira ----

    void AtualizarRamos(float t);
    void NovaArvore(float t);
    void Podar(const BranchAndBound::Ret& r);
    /// O X de um ramo podado.
    BossProjectile* PorOX(Vector2 onde);
    /// A poda e definitiva: o X que uma onda levou volta, longe de quem esta ali.
    void ManterOsRamosFechados();
    void AbrirOsRamos();
    void DesenharOsRamos(float t);
    [[nodiscard]] BranchAndBound::Ret Problema() const;
    BranchAndBound::Degrau mDegrauDosRamos;
    BranchAndBound::Arvore mArvore;
    int mVezDaArvore = 0;
    int mPodas = 0;                               ///< quantas ja foram, nesta arvore
    float mDividiuEm = 0.0f;
    float mProximaPena = 0.0f;
    struct Podado {
        BossProjectile* p = nullptr;
        Vector2 onde;
        float voltaEm = 0.0f;                     ///< no relogio da luta, sem o X
    };
    std::vector<Podado> mPodados;

    // ---- Final: a programacao nao linear ----

    void AtualizarDescida(float t);
    void NovoTerreno(float t);
    void DesenharOTerreno(float t);
    Descida::Degrau mDegrauDaDescida;
    std::vector<Descida::Vale> mVales;
    float mTerrenoDesde = 0.0f;
    float mProximaBolinha = 0.0f;
    float mProximoAnel = 0.0f;
    int mValeDaVez = 0;
    std::vector<BossProjectile*> mBolinhas;
};
