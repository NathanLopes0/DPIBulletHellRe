//
// Os momentos da dupla na tela: o cadeado duplo em volta do professor, o cerco da prova oral e o
// professor sem resposta - e o relogio que diz quando cada um comeca.
//

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <SDL_pixels.h>

#include "../../Motor/Math.h"
#include "../../Regras/Cadeado.h"
#include "../../Regras/Cerco.h"
#include "../../Regras/Momentos.h"

class DrawLinhasComponent;
class Player;
class Scene;

/// Guarda o estado dos momentos (Cadeado.h, Cerco.h, Momentos.h) e os desenha (requisitos-coop-2.md,
/// 2.6 e 2.7); quem decide quando eles podem comecar, e o que cada fim paga, e a batalha.
///   - o cadeado: a metade esquerda na cor do aluno 1, a direita na do aluno 2, cada uma com as
///     marcas que acendem de baixo para cima; dentro, o tempo que falta; em cima, o cadeado;
///   - o cerco: as pecas na cor do visado, e a brecha piscando onde uma foi quebrada;
///   - o professor sem resposta: o anel dourado em volta dele, e o "x2" ao lado, do lado com mais
///     espaco (o professor vive no alto da tela, e em cima o "x2" sairia dela).
/// No aviso, o contorno pisca em branco. Sozinho, nada disso acontece.
class MomentosDaDupla {
public:
    /// 'sorteia': os momentos saem do sorteio de cada fase (Momentos::Cabem). Sem ele - o tutorial,
    /// o TCC, a secreta -, so os que alguem pede (o tutorial da dupla).
    MomentosDaDupla(Scene& cena, int larguraDaTela, bool sorteia);

    // ---- O relogio ----
    /// Uma fase nova: o que estava valendo some sem premio, e sai o plano dela (Momentos::DaFase).
    void TrocarDeFase(std::uint32_t semente, const std::string& estado);
    /// O tempo passa: o da fase e o do professor sem resposta.
    void Avancar(float deltaTime);
    /// O momento que comeca agora: o da fase, se ja e a hora dele, se ainda nao comecou e se 'pode'.
    /// Senao, Nenhum - e o que nao pode espera, quadro a quadro, ate a fase acabar.
    Momentos::Tipo Hora(bool pode);
    [[nodiscard]] const Momentos::Plano& PlanoDaFase() const { return mPlano; }

    // ---- Os momentos ----
    [[nodiscard]] Cadeado::Estado& OCadeado() { return mCadeado; }
    [[nodiscard]] const Cadeado::Estado& OCadeado() const { return mCadeado; }
    [[nodiscard]] Cerco::Estado& OCerco() { return mCerco; }
    [[nodiscard]] const Cerco::Estado& OCerco() const { return mCerco; }
    /// O aluno da prova oral em curso.
    [[nodiscard]] std::size_t Visado() const { return mVisado; }
    void DefinirVisado(const std::size_t quem) { mVisado = quem < 2 ? quem : 0; }
    [[nodiscard]] bool AlgumValendo() const { return mCadeado.Fechado() || mCerco.Ativo(); }

    // ---- O professor sem resposta (D24) ----
    void DeixarSemResposta() { mSemResposta = Momentos::kSemResposta; }
    [[nodiscard]] bool SemResposta() const { return mSemResposta > 0.0f; }

    /// A luta acabou: tudo some, sem premio nem castigo.
    void Encerrar();
    /// O cadeado e o cerco em curso somem, sem premio nem castigo (a etapa do tutorial mudou). O
    /// professor sem resposta continua.
    void Cancelar() {
        mCadeado.Cancelar();
        mCerco.Cancelar();
    }

    // ---- O desenho ----
    /// Um quadro: o cadeado em volta de 'professor', de raio 'raioDoCadeado'; o cerco; e o professor
    /// sem resposta, um pouco por fora do cadeado.
    void Desenhar(float deltaTime, Vector2 professor, float raioDoCadeado, const std::vector<Player*>& alunos);

    static constexpr int kOrdem = 104;

private:
    void DesenharOCadeado(Vector2 professor, float raio);
    void DesenharOCerco();
    void DesenharSemResposta(Vector2 professor, float raio);
    /// Um arco de 'de' a 'ate' (radianos, no sentido da tela), em 'lados' tracos.
    void Arco(Vector2 centro, float raio, float de, float ate, SDL_Color cor, int lados);
    /// O aviso: aceso metade do tempo.
    [[nodiscard]] bool Piscando() const;

    Scene& mCena;
    float mLargura = 0.0f;
    bool mSorteia = true;
    DrawLinhasComponent* mLinhas = nullptr;
    Cadeado::Estado mCadeado;
    Cerco::Estado mCerco;
    std::size_t mVisado = 0;
    Momentos::Plano mPlano;
    /// O momento do plano ja comecou (ou a fase nao tem nenhum).
    bool mComecou = true;
    float mTempoNaFase = 0.0f;
    float mSemResposta = 0.0f;
    float mPulso = 0.0f;
    /// Quantas vezes cada fase regular ja comecou: a luta volta a primeira depois da final.
    std::array<int, 4> mVezes{};
};
