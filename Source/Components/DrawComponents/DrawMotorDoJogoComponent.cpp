//
// O cenario da Fase Final: o editor do motor do jogo.
//

#include "DrawMotorDoJogoComponent.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../../Motor/Daltonizar.h"
#include "../../Motor/Math.h"

namespace {
    using MotorDoJogo::Ato;

    void Pintar(SDL_Renderer* renderer, const SDL_Color cor) {
        const SDL_Color c = Daltonizar::NaTela(cor);
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
    }

    Uint8 Byte(const float x) {
        return static_cast<Uint8>(std::lround(std::clamp(x, 0.0f, 1.0f) * 255.0f));
    }

    struct Ponto3 {
        float x, y, z;
    };

    /// O ponto girado nos dois eixos e projetado na tela, em volta de 'centro'.
    SDL_FPoint Projetar(const Ponto3 p, const float giro, const float inclina, const SDL_FPoint centro, const float tamanho) {
        const float c = Math::Cos(giro), s = Math::Sin(giro);
        const float x = p.x * c - p.z * s, z = p.x * s + p.z * c;
        const float ci = Math::Cos(inclina), si = Math::Sin(inclina);
        const float y = p.y * ci - z * si, fundo = p.y * si + z * ci;
        const float perto = 1.0f / (1.0f + 0.22f * fundo);
        return {centro.x + x * tamanho * perto, centro.y + y * tamanho * perto};
    }
}

DrawMotorDoJogoComponent::DrawMotorDoJogoComponent(Actor* owner, const SDL_FRect campo, const int drawOrder)
    : DrawComponent(owner, drawOrder), mCampo(campo) {}

DrawMotorDoJogoComponent::Cor DrawMotorDoJogoComponent::CorDo(const Ato ato) {
    switch (ato) {
        case Ato::Entrada:     return {0.20f, 0.72f, 0.88f};   // o ciano do cursor
        case Ato::Atualizacao: return {0.98f, 0.52f, 0.16f};   // o laranja da casa do passo
        case Ato::Desenho:     return {0.62f, 0.62f, 0.30f};   // quase nada: a tela nao foi desenhada
        case Ato::Laco:        return {0.98f, 0.18f, 0.42f};
        case Ato::Nenhum:      break;
    }
    return {0.24f, 0.62f, 0.80f};
}

void DrawMotorDoJogoComponent::Mostrar(const float montado, const Ato ato, const float tempo, const float batida,
                                       const float corre, const float dt) {
    mMontado = std::clamp(montado, 0.0f, 1.0f);
    mAto = ato;
    mTempo = tempo;
    mBatida = std::clamp(batida, 0.0f, 1.0f);
    mAndou += dt * corre;
    const Cor alvo = CorDo(ato);
    const float u = std::clamp(dt * 2.5f, 0.0f, 1.0f);
    mCor.r += (alvo.r - mCor.r) * u;
    mCor.g += (alvo.g - mCor.g) * u;
    mCor.b += (alvo.b - mCor.b) * u;
}

SDL_Color DrawMotorDoJogoComponent::Na(const float luz, const float alfa) const {
    return SDL_Color{Byte(mCor.r * luz), Byte(mCor.g * luz), Byte(mCor.b * luz), Byte(alfa)};
}

void DrawMotorDoJogoComponent::Draw(SDL_Renderer* renderer) {
    if (!IsVisible() || mMontado <= 0.0f) return;
    SDL_BlendMode mistura = SDL_BLENDMODE_NONE;
    SDL_GetRenderDrawBlendMode(renderer, &mistura);
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_Rect recorteDeAntes;
    const SDL_bool tinhaRecorte = SDL_RenderIsClipEnabled(renderer);
    SDL_RenderGetClipRect(renderer, &recorteDeAntes);
    // Montando-se, a cena sobe do pe do campo ate o alto.
    const float topo = mCampo.y + mCampo.h * (1.0f - mMontado);
    const SDL_Rect recorte{static_cast<int>(mCampo.x), static_cast<int>(topo), static_cast<int>(mCampo.w),
                           static_cast<int>(std::ceil(mCampo.y + mCampo.h - topo))};
    SDL_RenderSetClipRect(renderer, &recorte);

    // O ceu e o chao: escuros, com a cor do ato so perto do horizonte. No ato do desenho, quase preto.
    const float apagado = mAto == Ato::Desenho ? 0.35f : 1.0f;
    const float horizonte = mCampo.y + mCampo.h * 0.40f;
    const SDL_Color alto = Daltonizar::NaTela({9, 7, 22, 255});
    const SDL_Color meio = Daltonizar::NaTela(Na((0.25f + 0.06f * mBatida) * apagado, 1.0f));
    const SDL_Color baixo = Daltonizar::NaTela({7, 6, 16, 255});
    const float x0 = mCampo.x, x1 = mCampo.x + mCampo.w;
    const SDL_Vertex v[6] = {{{x0, mCampo.y}, alto, {0, 0}}, {{x1, mCampo.y}, alto, {0, 0}}, {{x0, horizonte}, meio, {0, 0}},
                             {{x1, horizonte}, meio, {0, 0}}, {{x0, mCampo.y + mCampo.h}, baixo, {0, 0}},
                             {{x1, mCampo.y + mCampo.h}, baixo, {0, 0}}};
    constexpr int indices[12] = {0, 1, 2, 1, 2, 3, 2, 3, 4, 3, 4, 5};
    SDL_RenderGeometry(renderer, nullptr, v, 6, indices, 12);

    Solidos(renderer);
    Chao(renderer, horizonte);
    Eixos(renderer);

    // As linhas do monitor.
    Pintar(renderer, SDL_Color{0, 0, 0, 34});
    for (float y = mCampo.y; y < mCampo.y + mCampo.h; y += 4.0f) SDL_RenderDrawLineF(renderer, x0, y, x1, y);
    // A beirada de quem ainda esta se montando.
    if (mMontado < 1.0f) {
        Pintar(renderer, SDL_Color{180, 250, 255, 230});
        const SDL_FRect fio{x0, topo, mCampo.w, 3.0f};
        SDL_RenderFillRectF(renderer, &fio);
    }

    SDL_RenderSetClipRect(renderer, tinhaRecorte ? &recorteDeAntes : nullptr);
    SDL_SetRenderDrawBlendMode(renderer, mistura);
}

void DrawMotorDoJogoComponent::Chao(SDL_Renderer* renderer, const float horizonte) const {
    const float cx = mCampo.x + mCampo.w / 2.0f, pe = mCampo.y + mCampo.h;
    const float altura = pe - horizonte;
    const float forca = (mAto == Ato::Desenho ? 0.30f : 1.0f) * (1.0f + 0.6f * mBatida);
    // As linhas que vem do ponto de fuga.
    for (int k = -14; k <= 14; ++k) {
        Pintar(renderer, Na(0.95f, 0.25f * forca));
        SDL_RenderDrawLineF(renderer, cx + static_cast<float>(k) * 26.0f, horizonte, cx + static_cast<float>(k) * 210.0f, pe);
    }
    // E as que correm para quem joga: cada uma mais perto, mais embaixo e mais acesa.
    const float resto = mAndou * 0.55f - std::floor(mAndou * 0.55f);
    for (int k = 0; k < 14; ++k) {
        const float z = (static_cast<float>(k) + 1.0f - resto) * 0.42f + 1.0f;
        const float y = horizonte + altura / z;
        if (y > pe) continue;
        Pintar(renderer, Na(1.0f, std::clamp(0.46f / z, 0.07f, 0.40f) * forca));
        SDL_RenderDrawLineF(renderer, mCampo.x, y, mCampo.x + mCampo.w, y);
    }
    Pintar(renderer, Na(1.0f, 0.55f * forca));
    SDL_RenderDrawLineF(renderer, mCampo.x, horizonte, mCampo.x + mCampo.w, horizonte);
    Pintar(renderer, Na(1.0f, 0.18f * forca));
    SDL_RenderDrawLineF(renderer, mCampo.x, horizonte + 1.0f, mCampo.x + mCampo.w, horizonte + 1.0f);
}

void DrawMotorDoJogoComponent::Solidos(SDL_Renderer* renderer) const {
    using Aresta = std::array<int, 2>;
    static const std::vector<Ponto3> cubo = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                                             {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
    static const std::vector<Aresta> doCubo = {{0, 1}, {1, 2}, {2, 3}, {3, 0}, {4, 5}, {5, 6}, {6, 7}, {7, 4}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    static const std::vector<Ponto3> octaedro = {{0, -1.4f, 0}, {1, 0, 1}, {1, 0, -1}, {-1, 0, -1}, {-1, 0, 1}, {0, 1.4f, 0}};
    static const std::vector<Aresta> doOctaedro = {{0, 1}, {0, 2}, {0, 3}, {0, 4}, {5, 1}, {5, 2}, {5, 3}, {5, 4}, {1, 2}, {2, 3}, {3, 4}, {4, 1}};
    const auto desenhar = [&](const std::vector<Ponto3>& pontos, const std::vector<Aresta>& arestas, const float fx, const float fy,
                              const float tamanho, const float giro, const float alfa) {
        const SDL_FPoint centro{mCampo.x + mCampo.w * fx, mCampo.y + mCampo.h * fy + 8.0f * Math::Sin(mTempo * 0.7f + fx * 9.0f)};
        Pintar(renderer, Na(1.0f, alfa));
        for (const Aresta& a : arestas) {
            const SDL_FPoint p = Projetar(pontos[static_cast<size_t>(a[0])], giro, 0.5f, centro, tamanho);
            const SDL_FPoint q = Projetar(pontos[static_cast<size_t>(a[1])], giro, 0.5f, centro, tamanho);
            SDL_RenderDrawLineF(renderer, p.x, p.y, q.x, q.y);
        }
    };
    const float alfa = mAto == Ato::Desenho ? 0.12f : 0.46f;
    desenhar(cubo, doCubo, 0.12f, 0.27f, 34.0f, mTempo * 0.55f, alfa);
    desenhar(octaedro, doOctaedro, 0.88f, 0.28f, 38.0f, -mTempo * 0.7f, alfa);
    desenhar(octaedro, doOctaedro, 0.27f, 0.14f, 17.0f, mTempo * 0.9f, alfa * 0.7f);
    desenhar(cubo, doCubo, 0.74f, 0.13f, 15.0f, -mTempo * 0.8f, alfa * 0.7f);
}

void DrawMotorDoJogoComponent::Eixos(SDL_Renderer* renderer) const {
    // Os tres eixos, no canto, girando de leve com a camera do editor.
    const SDL_FPoint o{mCampo.x + mCampo.w - 54.0f, mCampo.y + mCampo.h - 46.0f};
    const float giro = 0.6f + 0.25f * Math::Sin(mTempo * 0.4f);
    const std::array<Ponto3, 3> pontas = {{{1, 0, 0}, {0, -1, 0}, {0, 0, 1}}};
    const std::array<SDL_Color, 3> cores = {{{235, 80, 90, 150}, {100, 230, 120, 150}, {90, 140, 255, 150}}};
    for (size_t k = 0; k < pontas.size(); ++k) {
        const SDL_FPoint p = Projetar(pontas[k], giro, 0.5f, o, 30.0f);
        Pintar(renderer, cores[k]);
        for (int g = 0; g < 2; ++g) {
            SDL_RenderDrawLineF(renderer, o.x + static_cast<float>(g), o.y, p.x + static_cast<float>(g), p.y);
        }
        const SDL_FRect ponta{p.x - 3.0f, p.y - 3.0f, 6.0f, 6.0f};
        SDL_RenderFillRectF(renderer, &ponta);
    }
}
