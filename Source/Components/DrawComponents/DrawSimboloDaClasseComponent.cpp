//
// O simbolo da classe na carta do aprendizado.
//

#include "DrawSimboloDaClasseComponent.h"

#include <cmath>

#include <SDL_render.h>

#include "Pincel.h"
#include "SimboloDaClasse.h"
#include "../../Actors/Actor.h"

namespace {
    constexpr int kRaioDoCanto = 14;
    const SDL_Color kFundoDoVerso{18, 24, 46, 255};
    /// O simbolo do verso, e a segunda moldura, para dentro da de fora (px).
    constexpr float kRaioDoSimbolo = 62.0f;
    constexpr int kMolduraDeDentro = 14;
}

DrawSimboloDaClasseComponent::DrawSimboloDaClasseComponent(Actor* owner, const Aprendizados::Tipo tipo,
                                                           const float raio, const int drawOrder)
    : DrawComponent(owner, drawOrder), mTipo(tipo), mRaio(raio)
{
}

void DrawSimboloDaClasseComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible()) return;
    const Pincel::Misturando misturando(renderer);
    SimboloDaClasse::Desenhar(renderer, mTipo, mOwner->GetPosition(), mRaio, SimboloDaClasse::Cor(mTipo));
}

DrawVersoDaCartaComponent::DrawVersoDaCartaComponent(Actor* owner, const Aprendizados::Tipo tipo, const int largura,
                                                     const int altura, const int drawOrder)
    : DrawComponent(owner, drawOrder), mTipo(tipo), mLargura(largura), mAltura(altura)
{
}

void DrawVersoDaCartaComponent::Draw(SDL_Renderer* renderer) {
    const int w = static_cast<int>(std::lround(static_cast<float>(mLargura) * mEscala * mEstreita));
    const int h = static_cast<int>(std::lround(static_cast<float>(mAltura) * mEscala));
    if (!IsVisible() || w < 4) return;

    const Pincel::Misturando misturando(renderer);
    const Vector2 meio = mOwner->GetPosition();
    const int x = static_cast<int>(meio.x) - w / 2;
    const int y = static_cast<int>(meio.y) - h / 2;
    const SDL_Color cor = SimboloDaClasse::Cor(mTipo);
    // De lado, o canto redondo estreita junto com a carta.
    const int raio = std::min(kRaioDoCanto, w / 2);
    Pincel::Caixa(renderer, x, y, w, h, raio, [](const float t) { return Pincel::Clarear(kFundoDoVerso, 0.12f * (1.0f - t)); });
    Pincel::Moldura(renderer, x, y, w, h, raio, std::max(1, static_cast<int>(3.0f * mEstreita)), cor);
    const int dy = static_cast<int>(static_cast<float>(kMolduraDeDentro) * mEscala);
    const int dx = static_cast<int>(static_cast<float>(kMolduraDeDentro) * mEscala * mEstreita);
    if (w - 2 * dx > 4) {
        Pincel::Moldura(renderer, x + dx, y + dy, w - 2 * dx, h - 2 * dy, std::max(1, raio - 4), 1, cor, 0.45f);
    }
    SimboloDaClasse::Desenhar(renderer, mTipo, meio, kRaioDoSimbolo * mEscala, cor, 0.95f, mEstreita);
}
