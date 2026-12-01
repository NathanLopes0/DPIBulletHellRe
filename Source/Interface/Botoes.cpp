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
}
