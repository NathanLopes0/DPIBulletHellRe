//
// O simbolo da classe na carta do aprendizado.
//

#include "DrawSimboloDaClasseComponent.h"

#include <cmath>

#include <SDL_render.h>

#include "Pixels.h"
#include "SimboloDaClasse.h"
#include "../../Actors/Actor.h"

namespace {
    const SDL_Color kFundoDoVerso{18, 24, 46, 255};
    /// O simbolo do verso, e a segunda moldura, para dentro da de fora (px).
    constexpr float kRaioDoSimbolo = 62.0f;
    constexpr int kMolduraDeDentro = 16;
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
    // Quase de lado, nao sobra largura para os degraus do canto.
    const int degraus = w > 8 * Pixels::kLado ? Pixels::kDegraus : 0;
    Pixels::Caixa(renderer, x, y, w, h, degraus, kFundoDoVerso);
    Pixels::Moldura(renderer, x, y, w, h, degraus, cor);
    const int dy = static_cast<int>(static_cast<float>(kMolduraDeDentro) * mEscala);
    const int dx = static_cast<int>(static_cast<float>(kMolduraDeDentro) * mEscala * mEstreita);
    if (w - 2 * dx > 4 * Pixels::kLado) {
        Pixels::Moldura(renderer, x + dx, y + dy, w - 2 * dx, h - 2 * dy, degraus, cor, 0.35f);
    }
    SimboloDaClasse::Desenhar(renderer, mTipo, meio, kRaioDoSimbolo * mEscala, cor, 0.95f, mEstreita);
}
