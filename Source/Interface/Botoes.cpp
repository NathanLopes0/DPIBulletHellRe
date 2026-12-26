//
// Os botoes do painel desenhados com linhas.
//

#include "Botoes.h"

#include <cmath>

namespace Botoes {

    std::vector<Segmento> Algarismo(const char d, const Vector2 centro, const float altura) {
        const float h = altura / 2.0f, w = altura * 0.3f;
        // Os seis cantos dos sete segmentos: em cima, no meio e embaixo, a esquerda e a direita.
        const Vector2 a(centro.x - w, centro.y - h), b(centro.x + w, centro.y - h);
        const Vector2 c(centro.x - w, centro.y), e(centro.x + w, centro.y);
        const Vector2 f(centro.x - w, centro.y + h), g(centro.x + w, centro.y + h);
        std::vector<Segmento> tracos;
        const auto grosso = [&](const Vector2 p, const Vector2 q) {
            for (float s = -1.0f; s <= 1.0f; s += 1.0f) {
                const Vector2 off = std::fabs(p.x - q.x) < 0.5f ? Vector2(s, 0.0f) : Vector2(0.0f, s);
                tracos.emplace_back(p + off, q + off);
            }
        };
        switch (d) {
            case '1':
                grosso(b, g);
                tracos.emplace_back(b, b + Vector2(-w, w * 0.8f));
                break;
            case '2':
                grosso(a, b);
                grosso(b, e);
                grosso(e, c);
                grosso(c, f);
                grosso(f, g);
                break;
            case '3':
                grosso(a, b);
                grosso(b, g);
                grosso(c, e);
                grosso(f, g);
                break;
            case '4':
                grosso(a, c);
                grosso(c, e);
                grosso(b, g);
                break;
            default:
                break;
        }
        return tracos;
    }

    std::vector<Segmento> Tracos(const char simbolo, const Vector2 centro, const float altura) {
        const float h = altura / 2.0f, w = altura * 0.32f;
        std::vector<Segmento> tracos;
        // Um traco grosso: tres paralelos, como os do algarismo.
        const auto grosso = [&](const float x0, const float y0, const float x1, const float y1) {
            for (float s = -1.0f; s <= 1.0f; s += 1.0f) {
                const Vector2 off = std::fabs(y1 - y0) > std::fabs(x1 - x0) ? Vector2(s, 0.0f) : Vector2(0.0f, s);
                tracos.emplace_back(centro + Vector2(x0, y0) + off, centro + Vector2(x1, y1) + off);
            }
        };
        switch (simbolo) {
            case 'B':
                grosso(-w, -h, -w, h);
                grosso(-w, -h, w * 0.6f, -h);
                grosso(-w, 0.0f, w * 0.6f, 0.0f);
                grosso(-w, h, w * 0.6f, h);
                // As duas barrigas, com o canto cortado: e o que a separa de um 8.
                grosso(w, -h * 0.75f, w, -h * 0.25f);
                grosso(w, h * 0.25f, w, h * 0.75f);
                break;
            case 'E':
            case 'F':
                grosso(-w, -h, -w, h);
                grosso(-w, -h, w, -h);
                grosso(-w, 0.0f, w * 0.6f, 0.0f);
                if (simbolo == 'E') grosso(-w, h, w, h);
                break;
            case 'H':
                grosso(-w, -h, -w, h);
                grosso(w, -h, w, h);
                grosso(-w, 0.0f, w, 0.0f);
                break;
            case 'N':
                grosso(-w, -h, -w, h);
                grosso(w, -h, w, h);
                grosso(-w, -h, w, h);
                break;
            case 'A':
                grosso(-w, h, 0.0f, -h);
                grosso(w, h, 0.0f, -h);
                grosso(-w * 0.6f, h * 0.3f, w * 0.6f, h * 0.3f);
                break;
            case 'X':
                grosso(-w, -h, w, h);
                grosso(-w, h, w, -h);
                break;
            case 'Y':
                grosso(-w, -h, 0.0f, 0.0f);
                grosso(w, -h, 0.0f, 0.0f);
                grosso(0.0f, 0.0f, 0.0f, h);
                break;
            case 'x':
                grosso(-h * 0.8f, -h * 0.8f, h * 0.8f, h * 0.8f);
                grosso(-h * 0.8f, h * 0.8f, h * 0.8f, -h * 0.8f);
                break;
            case 'o': {
                constexpr int kLados = 16;
                for (int k = 0; k < kLados; ++k) {
                    const float a = Math::TwoPi * static_cast<float>(k) / kLados, b = Math::TwoPi * static_cast<float>(k + 1) / kLados;
                    grosso(h * Math::Cos(a), h * Math::Sin(a), h * Math::Cos(b), h * Math::Sin(b));
                }
                break;
            }
            case 'q':
                grosso(-h * 0.8f, -h * 0.8f, h * 0.8f, -h * 0.8f);
                grosso(-h * 0.8f, h * 0.8f, h * 0.8f, h * 0.8f);
                grosso(-h * 0.8f, -h * 0.8f, -h * 0.8f, h * 0.8f);
                grosso(h * 0.8f, -h * 0.8f, h * 0.8f, h * 0.8f);
                break;
            case 't':
                grosso(0.0f, -h, -h, h * 0.7f);
                grosso(0.0f, -h, h, h * 0.7f);
                grosso(-h, h * 0.7f, h, h * 0.7f);
                break;
            case '_':
                grosso(-altura * 0.5f, 0.0f, -altura * 0.5f, h * 0.6f);
                grosso(altura * 0.5f, 0.0f, altura * 0.5f, h * 0.6f);
                grosso(-altura * 0.5f, h * 0.6f, altura * 0.5f, h * 0.6f);
                break;
            default:
                return Algarismo(simbolo, centro, altura);
        }
        return tracos;
    }
}
