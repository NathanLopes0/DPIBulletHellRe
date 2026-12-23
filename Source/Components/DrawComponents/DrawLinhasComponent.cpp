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

    if (mLado > 0) {
        DesenharCheiosEmPixels(renderer);
    } else if (!mCheios.empty()) {
        SDL_RenderGeometry(renderer, nullptr, mCheios.data(), static_cast<int>(mCheios.size()), nullptr, 0);
    }
    if (!mLuzes.empty()) DesenharAsLuzes(renderer);

    for (const Linha& l : mLinhas) {
        if (mLado > 0) {
            DesenharEmPixels(renderer, l);
            continue;
        }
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

void DrawLinhasComponent::DesenharCheiosEmPixels(SDL_Renderer* renderer) const {
    const auto lado = static_cast<float>(mLado);
    for (std::size_t t = 0; t + 2 < mCheios.size(); t += 3) {
        const SDL_FPoint p[3] = {mCheios[t].position, mCheios[t + 1].position, mCheios[t + 2].position};
        const SDL_Color cor = mCheios[t].color;   // ja na cor da tela (Triangulo)
        SDL_SetRenderDrawColor(renderer, cor.r, cor.g, cor.b, cor.a);
        const float topo = std::min({p[0].y, p[1].y, p[2].y}), pe = std::max({p[0].y, p[1].y, p[2].y});
        // Um pixel e do triangulo quando o meio dele cai dentro: dois triangulos com um lado em comum nao
        // pintam o mesmo pixel.
        for (int i = static_cast<int>(std::ceil(topo / lado - 0.5f)); (static_cast<float>(i) + 0.5f) * lado < pe; ++i) {
            const float y = (static_cast<float>(i) + 0.5f) * lado;
            float de = 1e9f, ate = -1e9f;
            for (int k = 0; k < 3; ++k) {
                const SDL_FPoint a = p[k], b = p[(k + 1) % 3];
                if ((a.y <= y) == (b.y <= y)) continue;
                const float x = a.x + (b.x - a.x) * (y - a.y) / (b.y - a.y);
                de = std::min(de, x);
                ate = std::max(ate, x);
            }
            if (de >= ate) continue;
            const int c0 = static_cast<int>(std::ceil(de / lado - 0.5f)), c1 = static_cast<int>(std::ceil(ate / lado - 0.5f));
            const SDL_Rect fileira{c0 * mLado, i * mLado, (c1 - c0) * mLado, mLado};
            if (c1 > c0) SDL_RenderFillRect(renderer, &fileira);
        }
    }
}

void DrawLinhasComponent::DesenharAsLuzes(SDL_Renderer* renderer) const {
    constexpr int kLadoDaLuz = 4;
    constexpr int kDiscos = 3;
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
    for (const Luz& luz : mLuzes) {
        const int cx = static_cast<int>(luz.centro.x), cy = static_cast<int>(luz.centro.y);
        // Os discos se somam: no meio, os tres.
        Daltonizar::CorDeDesenho(renderer, luz.cor.r, luz.cor.g, luz.cor.b, static_cast<Uint8>(luz.cor.a / kDiscos));
        for (int d = 1; d <= kDiscos; ++d) {
            const float raio = luz.raio * static_cast<float>(d) / static_cast<float>(kDiscos);
            const int linhas = static_cast<int>(raio) / kLadoDaLuz;
            for (int i = -linhas; i <= linhas; ++i) {
                const auto y = static_cast<float>(i * kLadoDaLuz);
                const int meia = static_cast<int>(std::sqrt(std::max(0.0f, raio * raio - y * y))) / kLadoDaLuz * kLadoDaLuz;
                const SDL_Rect fileira{cx - meia, cy + i * kLadoDaLuz - kLadoDaLuz / 2, 2 * meia, kLadoDaLuz};
                if (meia > 0) SDL_RenderFillRect(renderer, &fileira);
            }
        }
    }
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
}

void DrawLinhasComponent::DesenharEmPixels(SDL_Renderer* renderer, const Linha& l) {
    // Um pixel por passo no eixo mais comprido. A grade parte da ponta da linha, e nao da tela: a forma que
    // anda nao treme de pixel em pixel.
    const float dx = l.ate.x - l.de.x, dy = l.ate.y - l.de.y;
    const bool deitada = std::fabs(dx) >= std::fabs(dy);
    const auto lado = static_cast<float>(mLado);
    const int passos = static_cast<int>(std::lround(std::max(std::fabs(dx), std::fabs(dy)) / lado));
    // Uma linha torta, ou que sai muito da tela, nao vale milhares de pixels.
    constexpr int kMaximo = 1000;
    if (passos > kMaximo) return;
    const int x0 = static_cast<int>(std::lround(l.de.x)) - mLado / 2, y0 = static_cast<int>(std::lround(l.de.y)) - mLado / 2;
    mPixels.clear();
    mPixelsDoBrilho.clear();
    for (int k = 0; k <= passos; ++k) {
        const float u = passos > 0 ? static_cast<float>(k) / static_cast<float>(passos) : 0.0f;
        const SDL_Rect pixel{x0 + static_cast<int>(std::lround(dx * u / lado)) * mLado,
                             y0 + static_cast<int>(std::lround(dy * u / lado)) * mLado, mLado, mLado};
        mPixels.push_back(pixel);
        for (const int fora : {-mLado, mLado}) {
            mPixelsDoBrilho.push_back({pixel.x + (deitada ? 0 : fora), pixel.y + (deitada ? fora : 0), mLado, mLado});
        }
    }
    if (mForcaDoBrilho > 0.0f) {
        // Os tracos curtos de uma forma pequena brilham uns por cima dos outros: cada um brilha menos, e ela
        // nao vira uma mancha.
        constexpr float kInteiro = 24.0f;
        const float forca = mForcaDoBrilho * std::min(1.0f, static_cast<float>(passos) * lado / kInteiro);
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_ADD);
        Daltonizar::CorDeDesenho(renderer, l.cor.r, l.cor.g, l.cor.b, static_cast<Uint8>(static_cast<float>(l.cor.a) * forca));
        SDL_RenderFillRects(renderer, mPixelsDoBrilho.data(), static_cast<int>(mPixelsDoBrilho.size()));
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    }
    Daltonizar::CorDeDesenho(renderer, l.cor.r, l.cor.g, l.cor.b, l.cor.a);
    SDL_RenderFillRects(renderer, mPixels.data(), static_cast<int>(mPixels.size()));
}
