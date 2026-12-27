//
// O neon, a tela de tubo e o glitch da INF 216.
//

#include "QuadroGamer.h"

#include <algorithm>
#include <cmath>

#include "../Components/DrawComponents/DrawLinhasComponent.h"

namespace QuadroGamer {

namespace {
    constexpr float kEntreGlitches = 2.2f;
    constexpr float kDuracaoDoGlitch = 0.14f;

    SDL_Color ComAlfa(SDL_Color cor, const Uint8 alfa) {
        cor.a = alfa;
        return cor;
    }
}

SDL_Color Neon(const float t, const Uint8 alfa) {
    static const SDL_Color cores[3] = {{255, 60, 230, 255}, {60, 230, 255, 255}, {255, 220, 80, 255}};
    const float u = std::fmod(std::max(0.0f, t), 3.0f);
    const int k = static_cast<int>(u);
    const float f = u - static_cast<float>(k);
    const SDL_Color& a = cores[k % 3];
    const SDL_Color& b = cores[(k + 1) % 3];
    const auto mistura = [&](const Uint8 x, const Uint8 y) {
        return static_cast<Uint8>(static_cast<float>(x) + (static_cast<float>(y) - static_cast<float>(x)) * f);
    };
    return SDL_Color{mistura(a.r, b.r), mistura(a.g, b.g), mistura(a.b, b.b), alfa};
}

SDL_Color DaMoldura(const float t, const Uint8 alfa) { return Neon(t * 0.6f, alfa); }

float Sorte(const float k) {
    const float x = std::sin(k * 12.9898f) * 43758.5453f;
    return x - std::floor(x);
}

bool Glitch(const float t) { return std::fmod(t, kEntreGlitches) < kDuracaoDoGlitch; }

float Aberracao(const float t) { return Glitch(t) ? 7.0f : 3.0f; }

void Contorno(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, const SDL_Color cor) {
    onde.Acrescentar(de, Vector2(ate.x, de.y), cor);
    onde.Acrescentar(Vector2(ate.x, de.y), ate, cor);
    onde.Acrescentar(ate, Vector2(de.x, ate.y), cor);
    onde.Acrescentar(Vector2(de.x, ate.y), de, cor);
}

void Brilho(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, const float t) {
    for (int k = 1; k <= 3; ++k) {
        const Vector2 folga(3.0f * static_cast<float>(k), 3.0f * static_cast<float>(k));
        Contorno(onde, de - folga, ate + folga, DaMoldura(t, static_cast<Uint8>(150 / k)));
    }
}

void Mira(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, const float braco) {
    const Vector2 meio = (de + ate) * 0.5f;
    for (const Vector2& canto : {de, Vector2(ate.x, de.y), ate, Vector2(de.x, ate.y)}) {
        const float sx = canto.x < meio.x ? 1.0f : -1.0f, sy = canto.y < meio.y ? 1.0f : -1.0f;
        const Vector2 c = canto + Vector2(-sx * 8.0f, -sy * 8.0f);
        onde.Preencher(c, c + Vector2(sx * braco, sy * 4.0f), SDL_Color{255, 255, 255, 230});
        onde.Preencher(c, c + Vector2(sx * 4.0f, sy * braco), SDL_Color{255, 255, 255, 230});
    }
}

void Varredura(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, const float t) {
    for (float y = de.y + 2.0f; y < ate.y; y += 4.0f) {
        onde.Acrescentar(Vector2(de.x + 2.0f, y), Vector2(ate.x - 2.0f, y), SDL_Color{0, 0, 0, 70});
    }
    const float barra = de.y + std::fmod(t, 2.4f) / 2.4f * (ate.y - de.y);
    onde.Preencher(Vector2(de.x + 2.0f, barra), Vector2(ate.x - 2.0f, std::min(ate.y, barra + 3.0f)), DaMoldura(t, 46));
}

void Fatias(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, const float t) {
    if (!Glitch(t)) return;
    const float vez = std::floor(t / kEntreGlitches);
    for (int k = 0; k < 3; ++k) {
        const float y = de.y + 10.0f + Sorte(vez * 7.0f + static_cast<float>(k)) * (ate.y - de.y - 30.0f);
        const float h = 4.0f + 8.0f * Sorte(vez * 11.0f + static_cast<float>(k));
        const float dx = (Sorte(vez * 13.0f + static_cast<float>(k)) - 0.5f) * 28.0f;
        onde.Preencher(Vector2(de.x + 4.0f + dx, y), Vector2(ate.x - 4.0f + dx, y + h), ComAlfa(k % 2 == 0 ? kMagenta : kCiano, 90));
    }
}

void Faiscas(DrawLinhasComponent& onde, const Vector2& de, const Vector2& ate, const float t, const int quantas) {
    const float largura = ate.x - de.x, altura = ate.y - de.y;
    const float perimetro = 2.0f * (largura + altura);
    for (int k = 0; k < quantas; ++k) {
        float s = std::fmod(Sorte(static_cast<float>(k) + 1.0f) * perimetro + t * 60.0f, perimetro);
        Vector2 p;
        const float fora = 16.0f;
        if (s < largura) p = Vector2(de.x + s, de.y - fora);
        else if ((s -= largura) < altura) p = Vector2(ate.x + fora, de.y + s);
        else if ((s -= altura) < largura) p = Vector2(ate.x - s, ate.y + fora);
        else p = Vector2(de.x - fora, ate.y - (s - largura));
        const float brilho = 0.5f + 0.5f * std::sin(t * 6.0f + static_cast<float>(k) * 1.7f);
        const float lado = 2.0f + 3.0f * brilho;
        onde.Preencher(p - Vector2(lado, lado) * 0.5f, p + Vector2(lado, lado) * 0.5f,
                       Neon(t * 0.6f + static_cast<float>(k) * 0.25f, static_cast<Uint8>(120 + 135 * brilho)));
    }
}

}
