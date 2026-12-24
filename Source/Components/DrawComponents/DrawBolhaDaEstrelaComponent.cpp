//
// O desenho da bolha do Ponto Extra que cai (BolhaDaEstrela.h).
//

#include "DrawBolhaDaEstrelaComponent.h"

#include "../../Actors/Actor.h"
#include "../../Interface/BolhaDaEstrela.h"

namespace {
    /// O pixel dela, do tamanho do da estrela (a escala 2 de ExtraPointItem).
    constexpr int kPixel = 2;
    constexpr int kLados = 28;

    Uint8 Alfa(const float a) { return static_cast<Uint8>(std::clamp(a, 0.0f, 1.0f) * 255.0f); }
}

DrawBolhaDaEstrelaComponent::DrawBolhaDaEstrelaComponent(Actor* owner, const int drawOrder)
    : DrawLinhasComponent(owner, drawOrder)
{
    DefinirPixels(kPixel, 0.35f);
}

void DrawBolhaDaEstrelaComponent::Update(const float deltaTime) {
    if (!mParada) mTempo += deltaTime;
}

void DrawBolhaDaEstrelaComponent::Draw(SDL_Renderer* renderer) {
    Montar();
    DrawLinhasComponent::Draw(renderer);
}

void DrawBolhaDaEstrelaComponent::Montar() {
    Limpar();
    const Vector2 c = mOwner->GetPosition();
    Vector2 rumo = Vector2::Zero;
    float longe = 0.0f;
    if (mAluno) {
        rumo = *mAluno - c;
        longe = rumo.Length();
        if (longe > 0.0f) rumo *= 1.0f / longe;
    }
    const float chamado = mAluno ? BolhaDaEstrela::Chamado(longe) : 0.0f;

    // A luz, mais forte com o aluno perto.
    Clarear(c, 44.0f, SDL_Color{255, 226, 120, Alfa(0.22f + 0.14f * chamado)});

    // A borda, quase branca, e o reflexo de bolha no alto, a esquerda.
    const SDL_Color borda{255, 250, 225, 235};
    for (int k = 0; k < kLados; ++k) {
        const float a = Math::TwoPi * static_cast<float>(k) / kLados, b = Math::TwoPi * static_cast<float>(k + 1) / kLados;
        Acrescentar(c + BolhaDaEstrela::Borda(mTempo, a, rumo, chamado), c + BolhaDaEstrela::Borda(mTempo, b, rumo, chamado), borda);
    }
    const float dentro = BolhaDaEstrela::Raio(mTempo) - 6.0f;
    for (int k = 0; k < 4; ++k) {
        const float a = Math::Pi * (1.08f + 0.09f * static_cast<float>(k)), b = a + Math::Pi * 0.09f;
        Acrescentar(c + Vector2(std::cos(a), std::sin(a)) * dentro, c + Vector2(std::cos(b), std::sin(b)) * dentro,
                    SDL_Color{255, 255, 255, 235});
    }

    // Os brilhos que ela junta, cada um uma cruzinha.
    const auto cruz = [&](const Vector2 onde, const float meio, const SDL_Color cor) {
        Acrescentar(onde - Vector2(meio, 0.0f), onde + Vector2(meio, 0.0f), cor);
        Acrescentar(onde - Vector2(0.0f, meio), onde + Vector2(0.0f, meio), cor);
    };
    for (int k = 0; k < BolhaDaEstrela::kBrilhos; ++k) {
        const BolhaDaEstrela::Brilho b = BolhaDaEstrela::Chegando(k, mTempo);
        cruz(c + b.onde, 2.0f + 2.0f * b.aceso, SDL_Color{255, 240, 160, Alfa(b.aceso)});
    }

    // O fio ate o aluno.
    if (chamado <= 0.0f) return;
    for (int k = 0;; ++k) {
        const float d = BolhaDaEstrela::NoFio(k, mTempo);
        if (d >= longe) break;
        cruz(c + rumo * d, 2.0f, SDL_Color{255, 244, 180, Alfa(0.9f * chamado)});
    }
}
