//
// A tela do jogo como um plano no espaco.
//

#include "DrawTelaInclinadaComponent.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

#include "../../Actors/Actor.h"
#include "../../Motor/Daltonizar.h"
#include "../../Motor/EscalaDaTela.h"
#include "../../Motor/Game.h"
#include "../../Scenes/Scene.h"

namespace {
    /// O plano em pedacos: dentro de cada um a textura vai reta, sem a conta da perspectiva.
    constexpr int kColunas = 24;
    constexpr int kLinhas = 24;

    SDL_Color Luz(const SDL_Color c, const float l) {
        const auto x = [l](const Uint8 v) { return static_cast<Uint8>(std::clamp(static_cast<float>(v) * l, 0.0f, 255.0f)); };
        return SDL_Color{x(c.r), x(c.g), x(c.b), c.a};
    }

    void Quadrilatero(SDL_Renderer* renderer, const Vector2 a, const Vector2 b, const Vector2 c, const Vector2 d, const SDL_Color cor) {
        const SDL_Color n = Daltonizar::NaTela(cor);
        const SDL_Vertex v[4] = {{{a.x, a.y}, n, {0, 0}}, {{b.x, b.y}, n, {0, 0}}, {{c.x, c.y}, n, {0, 0}}, {{d.x, d.y}, n, {0, 0}}};
        constexpr int indices[6] = {0, 1, 2, 0, 2, 3};
        SDL_RenderGeometry(renderer, nullptr, v, 4, indices, 6);
    }
}

DrawTelaInclinadaComponent::DrawTelaInclinadaComponent(Actor* owner, const int drawOrder) : DrawComponent(owner, drawOrder) {}

DrawTelaInclinadaComponent::~DrawTelaInclinadaComponent() {
    if (mTextura) SDL_DestroyTexture(mTextura);
}

void DrawTelaInclinadaComponent::Draw(SDL_Renderer* renderer) {
    mAberta = false;
    if (!mQuadro || !SDL_RenderTargetSupported(renderer)) return;
    const Game* jogo = mOwner->GetScene()->GetGame();
    mTelaW = static_cast<float>(jogo->GetWindowWidth());
    mTelaH = static_cast<float>(jogo->GetWindowHeight());
    // Na resolucao da tela, para os textos sairem nitidos.
    const float escala = EscalaDaTela(renderer);
    const int w = static_cast<int>(std::lround(mTelaW * escala)), h = static_cast<int>(std::lround(mTelaH * escala));
    if (!mTextura || w != mLargura || h != mAltura) {
        if (mTextura) SDL_DestroyTexture(mTextura);
        mTextura = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET, w, h);
        mLargura = w;
        mAltura = h;
        if (!mTextura) return;
        SDL_SetTextureScaleMode(mTextura, SDL_ScaleModeLinear);
        SDL_SetTextureBlendMode(mTextura, SDL_BLENDMODE_NONE);
    }
    mAntes = SDL_GetRenderTarget(renderer);
    if (SDL_SetRenderTarget(renderer, mTextura) != 0) return;
    SDL_RenderSetScale(renderer, escala, escala);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    mAberta = true;
}

void DrawTelaInclinadaComponent::Fechar(SDL_Renderer* renderer) {
    if (!mAberta) return;
    mAberta = false;
    SDL_SetRenderTarget(renderer, mAntes);
    const Quadro& q = *mQuadro;
    SDL_BlendMode mistura = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(renderer, &mistura);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    const SDL_FRect area = q.area.value_or(SDL_FRect{0.0f, 0.0f, mTelaW, mTelaH});

    SDL_Rect recorteDeAntes;
    const SDL_bool tinhaRecorte = SDL_RenderIsClipEnabled(renderer);
    SDL_RenderGetClipRect(renderer, &recorteDeAntes);
    if (q.area) {
        // O que nao tomba fica onde estava.
        const SDL_FRect tela{0.0f, 0.0f, mTelaW, mTelaH};
        SDL_RenderCopyF(renderer, mTextura, nullptr, &tela);
        const SDL_Rect recorte{static_cast<int>(area.x), static_cast<int>(area.y), static_cast<int>(area.w), static_cast<int>(area.h)};
        SDL_RenderSetClipRect(renderer, &recorte);
    }
    const auto desenhar = [&](const std::vector<DrawComponent*>& quais) {
        for (DrawComponent* d : quais) {
            if (!d) continue;
            const bool antes = d->IsVisible();
            d->SetIsVisible(true);
            d->Draw(renderer);
            d->SetIsVisible(antes);
        }
        SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    };
    Fundo(renderer, area);
    desenhar(q.atras);
    if (q.moldura > 0.0f) Moldura(renderer, area);
    Plano(renderer, area);
    Solidos(renderer);
    desenhar(q.naFrente);
    SDL_RenderSetClipRect(renderer, tinhaRecorte ? &recorteDeAntes : nullptr);
    SDL_SetRenderDrawBlendMode(renderer, mistura);
}

void DrawTelaInclinadaComponent::Fundo(SDL_Renderer* renderer, const SDL_FRect& area) const {
    const Quadro& q = *mQuadro;
    const SDL_Color alto = Daltonizar::NaTela(SDL_Color{5, 4, 14, 255}), baixo = Daltonizar::NaTela(q.horizonte);
    const float x0 = area.x, x1 = area.x + area.w, y0 = area.y;
    const float y1 = q.area ? TelaInclinada::NaTela(Vector2(area.x + area.w / 2.0f, area.y), q.pose).onde.y : area.y + area.h;
    const SDL_Vertex v[4] = {{{x0, y0}, alto, {0, 0}}, {{x1, y0}, alto, {0, 0}}, {{x0, y1}, baixo, {0, 0}}, {{x1, y1}, baixo, {0, 0}}};
    constexpr int indices[6] = {0, 1, 2, 1, 2, 3};
    SDL_RenderGeometry(renderer, nullptr, v, 4, indices, 6);
    // Estrelas de um pixel grande, sempre as mesmas.
    for (int k = 0; k < 90; ++k) {
        const float a = std::sin(static_cast<float>(k) * 12.9898f) * 43758.5453f, b = std::sin(static_cast<float>(k) * 78.233f) * 24634.6345f;
        const float x = x0 + (a - std::floor(a)) * (x1 - x0), y = y0 + (b - std::floor(b)) * (y1 - y0) * 0.9f;
        const float lado = k % 7 == 0 ? 4.0f : 2.0f;
        const SDL_Color cor = Daltonizar::NaTela(SDL_Color{230, 225, 255, static_cast<Uint8>(k % 3 == 0 ? 210 : 110)});
        SDL_SetRenderDrawColor(renderer, cor.r, cor.g, cor.b, cor.a);
        const SDL_FRect p{x, y, lado, lado};
        SDL_RenderFillRectF(renderer, &p);
    }
    const float fim = area.y + area.h;
    if (y1 >= fim) return;
    // Dos lados do plano, o vazio, com os riscos do horizonte cada vez mais afastados.
    Quadrilatero(renderer, Vector2(x0, y1), Vector2(x1, y1), Vector2(x1, fim), Vector2(x0, fim), Luz(q.horizonte, 0.28f));
    const SDL_Color risco = Daltonizar::NaTela(SDL_Color{q.horizonte.r, q.horizonte.g, q.horizonte.b, 170});
    SDL_SetRenderDrawColor(renderer, risco.r, risco.g, risco.b, risco.a);
    for (int k = 0; k < 9; ++k) {
        const float y = y1 + (fim - y1) * static_cast<float>(k * k) / 64.0f;
        const SDL_FRect linha{x0, y, x1 - x0, k == 0 ? 4.0f : 2.0f};
        SDL_RenderFillRectF(renderer, &linha);
    }
}

void DrawTelaInclinadaComponent::Moldura(SDL_Renderer* renderer, const SDL_FRect& area) const {
    const Quadro& q = *mQuadro;
    const float m = q.moldura;
    const auto anel = [&](const float dentro, const float fora, const SDL_Color cor) {
        const auto canto = [&](const int k, const float folga) {
            const float x = k == 1 || k == 2 ? area.x + area.w + folga : area.x - folga;
            const float y = k >= 2 ? area.y + area.h + folga : area.y - folga;
            return TelaInclinada::NaTela(Vector2(x, y), q.pose).onde;
        };
        for (int k = 0; k < 4; ++k) {
            const int s = (k + 1) % 4;
            Quadrilatero(renderer, canto(k, dentro), canto(s, dentro), canto(s, fora), canto(k, fora), Luz(cor, k == 0 ? 1.25f : k == 2 ? 0.7f : 1.0f));
        }
    };
    anel(-2.0f, m, SDL_Color{38, 36, 62, 255});
    anel(m, m + 5.0f, SDL_Color{255, 60, 230, 255});
}

void DrawTelaInclinadaComponent::Plano(SDL_Renderer* renderer, const SDL_FRect& area) const {
    const Quadro& q = *mQuadro;
    static std::vector<SDL_Vertex> v;
    static std::vector<int> indices;
    v.clear();
    indices.clear();
    for (int l = 0; l <= kLinhas; ++l) {
        for (int c = 0; c <= kColunas; ++c) {
            const Vector2 p(area.x + area.w * static_cast<float>(c) / kColunas, area.y + area.h * static_cast<float>(l) / kLinhas);
            const TelaInclinada::Ponto t = TelaInclinada::NaTela(p, q.pose);
            const float luz = std::clamp(1.0f - q.neblina * (1.0f - t.perto) * 1.6f, 0.0f, 1.0f);
            const auto b = static_cast<Uint8>(255.0f * luz);
            v.push_back(SDL_Vertex{{t.onde.x, t.onde.y}, {b, b, b, 255}, {p.x / mTelaW, p.y / mTelaH}});
            if (l == kLinhas || c == kColunas) continue;
            const int i = l * (kColunas + 1) + c;
            for (const int k : {i, i + 1, i + kColunas + 1, i + 1, i + kColunas + 1, i + kColunas + 2}) indices.push_back(k);
        }
    }
    SDL_RenderGeometry(renderer, mTextura, v.data(), static_cast<int>(v.size()), indices.data(), static_cast<int>(indices.size()));
}

void DrawTelaInclinadaComponent::Solidos(SDL_Renderer* renderer) const {
    const Quadro& q = *mQuadro;
    // Do fundo para a frente: o de perto cobre o de longe.
    std::vector<std::pair<float, const Solido*>> ordem;
    ordem.reserve(q.solidos.size());
    for (const Solido& s : q.solidos) ordem.emplace_back(Malhas::Longe(s.malha, q.pose), &s);
    std::sort(ordem.begin(), ordem.end(), [](const auto& a, const auto& b) { return a.first > b.first; });
    constexpr float kTransparente = 0.28f;
    constexpr float kMeioCorpo = 15.0f;   // de quem esta a vista, para cada lado
    constexpr float kMeioFio = 0.5f;
    // As faces e os fios, na ordem deles, numa ordem de desenho so: ha quadros com centenas de cada.
    static std::vector<SDL_Vertex> v;
    static std::vector<int> indices;
    v.clear();
    indices.clear();
    const auto por = [&](const std::array<Vector2, 4>& cantos, const SDL_Color cor) {
        const int i = static_cast<int>(v.size());
        for (const Vector2& p : cantos) v.push_back(SDL_Vertex{{p.x, p.y}, cor, {0, 0}});
        for (const int k : {0, 1, 2, 0, 2, 3}) indices.push_back(i + k);
    };
    for (const auto& par : ordem) {
        const float longe = par.first;
        const Solido* s = par.second;
        const float perto = TelaInclinada::NaTela(s->malha.Centro().p, q.pose).perto;
        const float luz = std::clamp(1.0f - s->neblina * q.neblina * (1.0f - perto) * 1.4f, 0.0f, 1.0f);
        const std::vector<Malhas::Face> faces = Malhas::Visiveis(s->malha, q.pose);
        const bool esconde = std::any_of(q.aVista.begin(), q.aVista.end(), [&](const Vector2 p) {
            if (longe > Malhas::Longe(Malhas::Ponto3{p, 0.0f}, q.pose)) return false;
            const TelaInclinada::Ponto t = TelaInclinada::NaTela(p, q.pose);
            const float meio = kMeioCorpo * t.perto;
            for (const Vector2 d : {Vector2(0.0f, 0.0f), Vector2(-meio, 0.0f), Vector2(meio, 0.0f), Vector2(0.0f, -meio)}) {
                if (Malhas::Cobre(faces, t.onde + d)) return true;
            }
            return false;
        });
        SDL_Color cor = s->cor, fio = Daltonizar::NaTela(s->fio);
        if (esconde) cor.a = static_cast<Uint8>(static_cast<float>(cor.a) * kTransparente);
        for (const Malhas::Face& f : faces) {
            por(f.cantos, Daltonizar::NaTela(Luz(cor, f.luz * luz)));
            SDL_Color doFio = fio;
            doFio.a = static_cast<Uint8>(static_cast<float>(fio.a) * luz * (0.25f + 0.75f * f.luz));
            for (std::size_t k = 0; k < f.cantos.size(); ++k) {
                const Vector2 a = f.cantos[k], b = f.cantos[(k + 1) % f.cantos.size()], d = b - a;
                const float longo = d.Length();
                if (longo < 0.5f) continue;
                const Vector2 lado = Vector2(-d.y, d.x) * (kMeioFio / longo);
                por({a - lado, b - lado, b + lado, a + lado}, doFio);
            }
        }
    }
    if (!v.empty()) SDL_RenderGeometry(renderer, nullptr, v.data(), static_cast<int>(v.size()), indices.data(), static_cast<int>(indices.size()));
}

DrawFimDaTelaInclinadaComponent::DrawFimDaTelaInclinadaComponent(Actor* owner, DrawTelaInclinadaComponent* tela, const bool daArea,
                                                                 const int drawOrder)
    : DrawComponent(owner, drawOrder), mTela(tela), mDaArea(daArea) {}

void DrawFimDaTelaInclinadaComponent::Draw(SDL_Renderer* renderer) {
    if (mTela && mTela->mQuadro && mTela->mQuadro->area.has_value() == mDaArea) mTela->Fechar(renderer);
}
