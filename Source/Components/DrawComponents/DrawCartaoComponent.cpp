//
// O cartao das telas de escolha.
//

#include "DrawCartaoComponent.h"

#include <SDL_render.h>

#include "Pixels.h"
#include "../../Actors/Actor.h"
#include "../../Interface/Destaque.h"

namespace {
    constexpr int kBracoDaCantoneira = 5;
    /// A faixa clara de cima ocupa um terco da caixa; as baixas demais (um selo, uma linha de menu) nao a tem.
    constexpr int kAlturaComFaixa = 60;
    const SDL_Color kLuz{255, 255, 255, 16};
    const SDL_Color kSombra{0, 0, 0, 70};
    constexpr float kForcaDoClarao = 0.55f;
}

DrawCartaoComponent::DrawCartaoComponent(Actor* owner, const int largura, const int altura, const Cores parado,
                                         const Cores emFoco, const int drawOrder)
    : DrawComponent(owner, drawOrder),
      mLargura(largura), mAltura(altura), mParado(parado), mEmFoco(emFoco)
{
}

void DrawCartaoComponent::Draw(SDL_Renderer* renderer) {

    if (!IsVisible()) return;

    constexpr int kLado = Pixels::kLado;
    const Pincel::Misturando misturando(renderer);
    const float foco = Destaque::EmPassos(mFoco, Destaque::kPassosDoFoco);
    const int cresce = Pixels::NaGrade(static_cast<float>(Destaque::kCresce) * foco);
    const int w = mLargura + 2 * cresce;
    const int h = mAltura + 2 * cresce;
    const int x = static_cast<int>(mOwner->GetPosition().x) - w / 2;
    const int y = static_cast<int>(mOwner->GetPosition().y) - h / 2;
    const SDL_Color moldura = Pincel::Misturar(mParado.moldura, mEmFoco.moldura, foco);
    const SDL_Color fundo = Pincel::Misturar(mParado.fundo, mEmFoco.fundo, foco);

    // O fundo chapado: uma faixa clara em cima, que acaba num xadrez, e uma escura no pe, como no titulo.
    if (fundo.a > 0) Pixels::Caixa(renderer, x, y, w, h, Pixels::kDegraus, fundo);
    if (fundo.a > 0 && moldura.a > 0 && h >= kAlturaComFaixa) {
        const int recuo = kLado;
        const int topo = y + Pixels::kDegraus * kLado;
        const int faixa = h / (3 * kLado) * kLado - Pixels::kDegraus * kLado;
        Pincel::Cor(renderer, kLuz);
        Pixels::Retangulo(renderer, x + recuo, topo, w - 2 * recuo, faixa);
        Pixels::Xadrez(renderer, x + recuo, topo + faixa, w - 2 * recuo, kLuz);
        Pincel::Cor(renderer, kSombra);
        Pixels::Retangulo(renderer, x + Pixels::kDegraus * kLado, y + h - 2 * kLado, w - 2 * Pixels::kDegraus * kLado, kLado);
    }
    if (mClarao) Pixels::Caixa(renderer, x, y, w, h, Pixels::kDegraus, moldura, kForcaDoClarao);

    if (moldura.a == 0) return;
    // O contorno marinho por fora, e a moldura, que em foco pisca entre dois tons.
    const bool forte = mPulso > 0.5f;
    Pixels::Moldura(renderer, x - kLado, y - kLado, w + 2 * kLado, h + 2 * kLado, Pixels::kDegraus, Pixels::kMarinho,
                    static_cast<float>(moldura.a) / 255.0f);
    Pixels::Moldura(renderer, x, y, w, h, Pixels::kDegraus,
                    mClarao ? SDL_Color{255, 255, 255, 255} : foco > 0.0f && forte ? Pincel::Clarear(moldura, 0.45f * foco) : moldura);

    // Em foco, a mira nos quatro cantos, que abre e fecha um pixel.
    if (!mCantoneiras || foco < 1.0f) return;
    const int folga = (forte ? 3 : 2) * kLado;
    Pixels::Cantoneiras(renderer, x - folga, y - folga, w + 2 * folga, h + 2 * folga, kBracoDaCantoneira, moldura);
}
