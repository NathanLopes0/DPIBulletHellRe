//
// O desenho da festa de uma materia que abre ou de uma melhoria comprada.
//

#include "DesenhoDaFesta.h"

#include <algorithm>

#include <SDL_pixels.h>

#include "../Components/DrawComponents/DrawLinhasComponent.h"
#include "../Curso/FestaDaMatricula.h"

namespace {
    constexpr SDL_Color kOuro{255, 205, 90, 255};
    constexpr SDL_Color kClaro{255, 246, 196, 255};
    constexpr SDL_Color kEscuro{150, 96, 20, 255};

    /// A ficha 'k' de 'n': a moeda girando, com o rastro dela, e o brilho de quando chega.
    void DesenharAFicha(DrawLinhasComponent& linhas, const int k, const int n, const float t, const Vector2& de,
                        const Vector2& base) {
        using namespace FestaDaMatricula;
        const Ficha f = FichaEm(k, n, t, de, base);
        const float chega = static_cast<float>(k) * kEntreFichas + kVooDaFicha;
        if (t >= chega) {
            if (t < chega + 0.15f) {
                const float r = 6.0f + 60.0f * (t - chega);
                linhas.Acrescentar(base + Vector2(-r, 0.0f), base + Vector2(r, 0.0f), kClaro);
                linhas.Acrescentar(base + Vector2(0.0f, -r * 0.5f), base + Vector2(0.0f, r * 0.5f), kClaro);
            }
            return;
        }
        // O rastro: tres brilhos pelo caminho que ela acabou de fazer, cada um menor e mais apagado.
        if (f.voando) {
            for (int r = 1; r <= 3; ++r) {
                const Ficha antes = FichaEm(k, n, t - 0.035f * static_cast<float>(r), de, base);
                if (!antes.voando) continue;
                const float lado = 5.0f - static_cast<float>(r);
                linhas.Preencher(antes.onde - Vector2(lado, lado), antes.onde + Vector2(lado, lado),
                                 SDL_Color{kClaro.r, kClaro.g, kClaro.b, static_cast<Uint8>(200 - 55 * r)});
            }
        }
        // A moeda girando: a largura vai e volta, e o brilho fica do lado de cima.
        const float meiaLargura = 10.0f * std::max(0.18f, f.largura), meiaAltura = 10.0f;
        linhas.Preencher(f.onde - Vector2(meiaLargura, meiaAltura), f.onde + Vector2(meiaLargura, meiaAltura), kOuro);
        linhas.Preencher(f.onde - Vector2(meiaLargura * 0.5f, meiaAltura * 0.6f),
                         f.onde + Vector2(meiaLargura * 0.2f, -meiaAltura * 0.1f), kClaro);
        linhas.Acrescentar(f.onde + Vector2(-meiaLargura, meiaAltura), f.onde + Vector2(meiaLargura, meiaAltura), kEscuro);
    }
}

float DesenharAFesta(DrawLinhasComponent& linhas, const Vector2& base, const Vector2& de, const int fichas, const float t,
                     const float raio) {
    using namespace FestaDaMatricula;
    for (int k = 0; k < fichas; ++k) DesenharAFicha(linhas, k, fichas, t, de, base);

    // O carimbo: o anel abre, se ha um, e as faiscas espirram.
    const float d = t - Carimbo(fichas);
    if (d < 0.0f) return 0.0f;
    const Anel a = AnelEm(d, raio);
    if (raio > 0.0f && a.opacidade > 0.0f) {
        const SDL_Color cor{kOuro.r, kOuro.g, kOuro.b, static_cast<Uint8>(255.0f * a.opacidade)};
        // O anel tem a forma do losango: duas vezes mais largo que alto.
        const Vector2 pontas[4] = {base + Vector2(a.raio, 0.0f), base + Vector2(0.0f, a.raio * 0.5f),
                                   base + Vector2(-a.raio, 0.0f), base + Vector2(0.0f, -a.raio * 0.5f)};
        for (int k = 0; k < 4; ++k) {
            linhas.Acrescentar(pontas[k], pontas[(k + 1) % 4], cor);
            linhas.Acrescentar(pontas[k] + Vector2(0.0f, 2.0f), pontas[(k + 1) % 4] + Vector2(0.0f, 2.0f), cor);
        }
    }
    int k = 0;
    for (const Faisca& f : Faiscas(base, d, kFaiscas)) {
        const SDL_Color c = (k++ % 3 == 0) ? kClaro : kOuro;
        const float lado = k % 2 == 0 ? 3.0f : 2.0f;
        linhas.Preencher(f.onde - Vector2(lado, lado), f.onde + Vector2(lado, lado),
                         SDL_Color{c.r, c.g, c.b, static_cast<Uint8>(255.0f * f.opacidade)});
    }
    return Pulo(d);
}
