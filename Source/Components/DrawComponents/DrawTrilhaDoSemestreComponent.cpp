//
// A trilha da faixa do Modo Semestre.
//

#include "DrawTrilhaDoSemestreComponent.h"

#include <algorithm>
#include <cmath>
#include <utility>

#include <SDL_render.h>

#include "Pincel.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Destaque.h"

namespace {
    // ---- As miniaturas ----
    constexpr float kEntreProvas = 84.0f;   ///< de um meio ao outro, e da ultima ao capelo
    constexpr float kBase = 23.0f;          ///< o pe delas, a partir do meio da faixa
    constexpr int kLarguraDaPrimeira = 27;
    constexpr int kAlturaDaPrimeira = 32;
    constexpr int kLarguraAMais = 2;        ///< o que cada prova tem a mais que a anterior
    constexpr int kAlturaAMais = 3;
    constexpr int kRaio = 5;

    // O azul do aluno (Hud::CorDoAluno) no Normal; no Dificil, do laranja ao vermelho do nivel.
    const SDL_Color kNormal{110, 190, 255, 255};
    const SDL_Color kPrimeiroDificil{255, 184, 92, 255};
    const SDL_Color kUltimoDificil{255, 92, 78, 255};
    const SDL_Color kApagada{30, 36, 48, 235};
    const SDL_Color kDourado{255, 214, 90, 255};
    const SDL_Color kBranco{255, 255, 255, 255};

    // ---- O reflexo ----
    constexpr float kMeiaLarguraDoReflexo = 46.0f;
    constexpr float kInclinacao = 0.55f;
    constexpr float kForcaDoReflexo = 0.20f;
    constexpr int kRaioDaFaixa = 14;

    // ---- As faiscas ----
    constexpr int kFaiscas = 14;
    constexpr float kVoltaDaFaisca = 1.5f;

    SDL_Color CorDaProva(const Dificuldade::Nivel nivel, const int k, const int quantas) {
        if (nivel == Dificuldade::Nivel::Normal) return kNormal;
        const float t = quantas > 2 ? static_cast<float>(k - 1) / static_cast<float>(quantas - 2) : 1.0f;
        return Pincel::Misturar(kPrimeiroDificil, kUltimoDificil, t);
    }

    /// Um numero de 0 a 1 que so depende de 'k' e de 'semente': cada faisca tem o seu lugar.
    float Sorteio(const int k, const int semente) {
        const float x = std::sin(static_cast<float>(k) * 12.9898f + static_cast<float>(semente) * 78.233f) * 43758.5453f;
        return x - std::floor(x);
    }

    int Px(const float x) { return static_cast<int>(std::lround(x)); }
}

DrawTrilhaDoSemestreComponent::DrawTrilhaDoSemestreComponent(Actor* owner, std::vector<Dificuldade::Nivel> niveis,
                                                             const int largura, const int altura, const int drawOrder)
    : DrawComponent(owner, drawOrder),
      mNiveis(std::move(niveis)), mLargura(largura), mAltura(altura)
{
}

Vector2 DrawTrilhaDoSemestreComponent::LugarDaProva(const int k, const int quantas) {
    const float x = (static_cast<float>(k) - static_cast<float>(quantas) / 2.0f) * kEntreProvas;
    return Vector2(x, kBase - static_cast<float>(kAlturaDaPrimeira + kAlturaAMais * k) / 2.0f);
}

void DrawTrilhaDoSemestreComponent::Draw(SDL_Renderer* renderer) {

    if (!IsVisible()) return;

    const Pincel::Misturando misturando(renderer);
    const Vector2 meio = mOwner->GetPosition();
    const int x = Px(meio.x) - mLargura / 2;
    const int y = Px(meio.y) - mAltura / 2;
    DesenharReflexo(renderer, x, y);
    DesenharProvas(renderer, meio);
    if (mNovidade) DesenharFaiscas(renderer, x, y);
}

void DrawTrilhaDoSemestreComponent::DesenharReflexo(SDL_Renderer* r, const int x, const int y) const {
    const float onde = Destaque::Reflexo(mTempo);
    if (onde < 0.0f) return;

    // Uma tira inclinada de luz, de fora a fora, cortada na borda da faixa.
    const float folga = kMeiaLarguraDoReflexo + kInclinacao * static_cast<float>(mAltura);
    const float centro = -folga + onde * (static_cast<float>(mLargura) + 2.0f * folga);
    const float forca = kForcaDoReflexo * (0.55f + 0.45f * mFoco);
    for (int i = 0; i < mAltura; ++i) {
        const int recuo = Pincel::Recuo(i, mAltura, kRaioDaFaixa) + 3;
        const float aqui = centro + kInclinacao * (static_cast<float>(mAltura) / 2.0f - static_cast<float>(i));
        // Duas tiras, a de dentro mais forte: o bastante para parecer um reflexo, e barato.
        for (const float meiaLargura : {kMeiaLarguraDoReflexo, kMeiaLarguraDoReflexo * 0.45f}) {
            const int de = std::max(recuo, Px(aqui - meiaLargura));
            const int ate = std::min(mLargura - 1 - recuo, Px(aqui + meiaLargura));
            if (de > ate) continue;
            Pincel::Cor(r, kBranco, forca * 0.5f);
            SDL_RenderDrawLine(r, x + de, y + i, x + ate, y + i);
        }
    }
}

void DrawTrilhaDoSemestreComponent::DesenharProvas(SDL_Renderer* r, const Vector2& meio) const {
    const int quantas = static_cast<int>(mNiveis.size());
    if (quantas == 0) return;
    const float forca = 0.62f + 0.38f * mFoco;

    // O caminho entre elas, que acende com a prova em que chega.
    const int yDoCaminho = Px(meio.y + kBase) - kAlturaDaPrimeira / 2;
    for (int k = 0; k < quantas; ++k) {
        const int de = Px(meio.x + LugarDaProva(k, quantas).x);
        const bool ateOCapelo = k + 1 == quantas;
        const float aceso = ateOCapelo ? Destaque::PassoDaTrilha(mTempo, k, quantas).aceso
                                       : Destaque::PassoDaTrilha(mTempo, k + 1, quantas).aceso;
        const SDL_Color cor = Pincel::Misturar(kApagada, ateOCapelo ? kDourado : CorDaProva(mNiveis[static_cast<size_t>(k) + 1], k + 1, quantas), aceso);
        const SDL_Rect caminho{de, yDoCaminho, Px(kEntreProvas), 3};
        Pincel::Cor(r, cor, forca);
        SDL_RenderFillRect(r, &caminho);
    }

    for (int k = 0; k < quantas; ++k) {
        const Destaque::Passo passo = Destaque::PassoDaTrilha(mTempo, k, quantas);
        const SDL_Color cor = CorDaProva(mNiveis[static_cast<size_t>(k)], k, quantas);
        const Vector2 lugar = meio + LugarDaProva(k, quantas);
        const int pop = Px(3.0f * passo.estalo);
        const int w = kLarguraDaPrimeira + kLarguraAMais * k + 2 * pop;
        const int h = kAlturaDaPrimeira + kAlturaAMais * k + 2 * pop;
        const int x = Px(lugar.x) - w / 2;
        const int y = Px(lugar.y) - h / 2;

        // O anel de quem acabou de acender abre e some.
        if (passo.estalo > 0.0f) {
            const int folga = 2 + Px(9.0f * (1.0f - passo.estalo));
            Pincel::Moldura(r, x - folga, y - folga, w + 2 * folga, h + 2 * folga, kRaio + folga, 2, cor,
                            0.8f * passo.estalo * forca);
        }
        const SDL_Color aceso = Pincel::Escurecer(cor, 0.45f);
        const SDL_Color fundo = Pincel::Misturar(kApagada, aceso, passo.aceso);
        Pincel::Caixa(r, x, y, w, h, kRaio, [fundo](const float t) { return Pincel::Clarear(fundo, 0.16f * (1.0f - t)); });
        Pincel::Moldura(r, x, y, w, h, kRaio, 2, cor, forca * (0.35f + 0.65f * passo.aceso));
    }

    DesenharCapelo(r, meio + Vector2(LugarDaProva(quantas - 1, quantas).x + kEntreProvas, 0.0f),
                   Destaque::PassoDaTrilha(mTempo, quantas - 1, quantas).aceso);
}

void DrawTrilhaDoSemestreComponent::DesenharCapelo(SDL_Renderer* r, const Vector2& onde, const float aceso) const {
    const float forca = 0.62f + 0.38f * mFoco;
    const SDL_Color cor = Pincel::Misturar({92, 92, 96, 255}, kDourado, aceso);
    const SDL_Color sombra = Pincel::Escurecer(cor, 0.35f);
    const int x = Px(onde.x);
    const int y = Px(onde.y) - 6;

    // A copa, embaixo; a tabua, um losango deitado; e a borla, do meio ate a ponta.
    constexpr int kMeiaTabua = 25, kAlturaDaTabua = 10, kMeiaCopa = 13;
    Pincel::Cor(r, sombra, forca);
    for (int i = 0; i < 15; ++i) SDL_RenderDrawLine(r, x - kMeiaCopa, y + 3 + i, x + kMeiaCopa, y + 3 + i);
    Pincel::Cor(r, cor, forca);
    for (int i = -kAlturaDaTabua; i <= kAlturaDaTabua; ++i) {
        const int meia = kMeiaTabua * (kAlturaDaTabua - std::abs(i)) / kAlturaDaTabua;
        SDL_RenderDrawLine(r, x - meia, y + i, x + meia, y + i);
    }
    const SDL_Color claro = Pincel::Clarear(cor, 0.55f);
    Pincel::Cor(r, claro, forca);
    for (int e = 0; e < 2; ++e) {
        SDL_RenderDrawLine(r, x, y + e, x + 20, y + 4 + e);
        SDL_RenderDrawLine(r, x + 20 + e, y + 4, x + 20 + e, y + 17);
    }
    const SDL_Rect borla{x + 18, y + 16, 6, 7};
    SDL_RenderFillRect(r, &borla);
}

void DrawTrilhaDoSemestreComponent::DesenharFaiscas(SDL_Renderer* r, const int x, const int y) const {
    // Cruzinhas que piscam na beirada da faixa, como as do titulo do menu; cada volta, noutro lugar.
    for (int k = 0; k < kFaiscas; ++k) {
        const float fase = mTempo / kVoltaDaFaisca + Sorteio(k, 1);
        const int volta = static_cast<int>(std::floor(fase));
        const float u = fase - std::floor(fase);
        const float brilho = std::sin(Math::Pi * u);
        const float ao = Sorteio(k * 31 + volta, 2);
        const bool emCima = Sorteio(k * 17 + volta, 3) < 0.5f;
        const int cx = x + Px(ao * static_cast<float>(mLargura));
        const int cy = emCima ? y - Px(4.0f + 10.0f * Sorteio(k + volta, 4))
                              : y + mAltura + Px(4.0f + 10.0f * Sorteio(k + volta, 5));
        const int braco = 1 + Px(4.0f * brilho);
        Pincel::Cor(r, k % 3 == 0 ? kBranco : kDourado, brilho);
        const SDL_Rect deitada{cx - braco, cy - 1, 2 * braco + 1, 2};
        const SDL_Rect emPe{cx - 1, cy - braco, 2, 2 * braco + 1};
        SDL_RenderFillRect(r, &deitada);
        SDL_RenderFillRect(r, &emPe);
    }
}
