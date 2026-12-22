//
// Segmentos de reta desenhados: ponteiros, buscas e chamadas no campo.
//

#include "DrawLinhasComponent.h"
#include "../../Motor/Daltonizar.h"

#include <algorithm>
#include <cmath>
#include <SDL_render.h>

#include "../../Actors/Actor.h"

DrawLinhasComponent::DrawLinhasComponent(Actor* owner, const int drawOrder)
    : DrawComponent(owner, drawOrder)
{
}

void DrawLinhasComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible() || (mLinhas.empty() && mRetangulos.empty() && mCheios.empty() && mLuzes.empty())) return;

    // Um dono parado nao desenha.
    if (mOwner->GetState() != ActorState::Active) return;

    SDL_BlendMode anterior;
    SDL_GetRenderDrawBlendMode(renderer, &anterior);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    for (const Linha& r : mRetangulos) {
        Daltonizar::CorDeDesenho(renderer, r.cor.r, r.cor.g, r.cor.b, r.cor.a);
        const SDL_FRect caixa{std::min(r.de.x, r.ate.x), std::min(r.de.y, r.ate.y), std::fabs(r.ate.x - r.de.x),
                              std::fabs(r.ate.y - r.de.y)};
        SDL_RenderFillRectF(renderer, &caixa);
    }

    if (!mCheios.empty()) {
        SDL_RenderGeometry(renderer, nullptr, mCheios.data(), static_cast<int>(mCheios.size()), nullptr, 0);
    }
    if (mForcaDoBrilho > 0.0f || !mLuzes.empty()) DesenharALuz(renderer);

    for (const Linha& l : mLinhas) {
        Daltonizar::CorDeDesenho(renderer, l.cor.r, l.cor.g, l.cor.b, l.cor.a);

        // A segunda linha vai de lado, um pixel para fora no eixo menos inclinado.
        const float dx = l.ate.x - l.de.x, dy = l.ate.y - l.de.y;
        const int ox = (std::fabs(dy) > std::fabs(dx)) ? 1 : 0;
        const int oy = 1 - ox;
        const int x1 = static_cast<int>(l.de.x), y1 = static_cast<int>(l.de.y);
        const int x2 = static_cast<int>(l.ate.x), y2 = static_cast<int>(l.ate.y);
        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
        SDL_RenderDrawLine(renderer, x1 + ox, y1 + oy, x2 + ox, y2 + oy);
    }

    SDL_SetRenderDrawBlendMode(renderer, anterior);
}

void DrawLinhasComponent::Triangulo(const Vector2& a, const Vector2& b, const Vector2& c, const SDL_Color cor) {
    const SDL_Color naTela = Daltonizar::NaTela(cor);
    for (const Vector2& p : {a, b, c}) mCheios.push_back({{p.x, p.y}, naTela, {0.0f, 0.0f}});
}

void DrawLinhasComponent::PorALuz(const Luz& luz) {
    constexpr int kLados = 24;
    const SDL_Color meio = Daltonizar::NaTela(luz.cor);
    const SDL_Color borda{meio.r, meio.g, meio.b, 0};
    const int k = static_cast<int>(mVertices.size());
    mVertices.push_back({{luz.centro.x, luz.centro.y}, meio, {0.0f, 0.0f}});
    for (int i = 0; i < kLados; ++i) {
        const float a = Math::TwoPi * static_cast<float>(i) / static_cast<float>(kLados);
        mVertices.push_back({{luz.centro.x + luz.raio * std::cos(a), luz.centro.y + luz.raio * std::sin(a)}, borda,
                             {0.0f, 0.0f}});
        mIndices.insert(mIndices.end(), {k, k + 1 + i, k + 1 + (i + 1) % kLados});
    }
}

void DrawLinhasComponent::PorOBrilho(const Linha& l) {
    const Vector2 ao = l.ate - l.de;
    const float comprimento = ao.Length();
    if (comprimento < 0.5f) return;
    const Vector2 lado = Vector2(-ao.y, ao.x) * (mLarguraDoBrilho / comprimento);
    // Os tracos curtos de uma forma pequena brilham uns por cima dos outros: cada um brilha menos, e ela
    // nao vira uma mancha.
    constexpr float kInteiro = 10.0f;
    SDL_Color meio = Daltonizar::NaTela(l.cor);
    meio.a = static_cast<Uint8>(static_cast<float>(l.cor.a) * mForcaDoBrilho * std::min(1.0f, comprimento / kInteiro));
    const SDL_Color borda{meio.r, meio.g, meio.b, 0};
    const int k = static_cast<int>(mVertices.size());
    for (const Vector2& p : {l.de, l.ate}) {
        mVertices.push_back({{p.x - lado.x, p.y - lado.y}, borda, {0.0f, 0.0f}});
        mVertices.push_back({{p.x, p.y}, meio, {0.0f, 0.0f}});
        mVertices.push_back({{p.x + lado.x, p.y + lado.y}, borda, {0.0f, 0.0f}});
    }
    for (const int i : {0, 1, 3, 1, 4, 3, 1, 2, 4, 2, 5, 4}) mIndices.push_back(k + i);
}

void DrawLinhasComponent::DesenharALuz(SDL_Renderer* renderer) {
    mVertices.clear();
    mIndices.clear();
    for (const Luz& luz : mLuzes) PorALuz(luz);
    if (mForcaDoBrilho > 0.0f) {
        for (const Linha& l : mLinhas) PorOBrilho(l);
    }
    if (mIndices.empty()) return;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    SDL_RenderGeometry(renderer, nullptr, mVertices.data(), static_cast<int>(mVertices.size()), mIndices.data(),
                       static_cast<int>(mIndices.size()));
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
}
