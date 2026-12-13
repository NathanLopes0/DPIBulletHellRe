//
// Os tracos que as previas dividem (Desenho.h).
//

#include "Desenho.h"

#include <algorithm>
#include <cmath>

#include "../../../Motor/Math.h"

namespace Aprendizados {
    namespace Previas {
        float Fase(const float t, const float a, const float b) {
            return std::clamp((t - a) / (b - a), 0.0f, 1.0f);
        }

        void Tracar(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1) {
            q.tracos.push_back({cor, x0, y0, x1, y1});
        }

        void Circulo(Quadro& q, const Marca cor, const float cx, const float cy, const float raio, const int lados) {
            for (int k = 0; k < lados; ++k) {
                const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(lados);
                const float a1 = Math::TwoPi * static_cast<float>(k + 1) / static_cast<float>(lados);
                Tracar(q, cor, cx + raio * std::cos(a0), cy + raio * std::sin(a0), cx + raio * std::cos(a1),
                       cy + raio * std::sin(a1));
            }
        }

        void Retangulo(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1) {
            Tracar(q, cor, x0, y0, x1, y0);
            Tracar(q, cor, x1, y0, x1, y1);
            Tracar(q, cor, x1, y1, x0, y1);
            Tracar(q, cor, x0, y1, x0, y0);
        }

        void Xis(Quadro& q, const Marca cor, const float x, const float y, const float r) {
            Tracar(q, cor, x - r, y - r * kAspecto, x + r, y + r * kAspecto);
            Tracar(q, cor, x - r, y + r * kAspecto, x + r, y - r * kAspecto);
        }

        void Seta(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1) {
            Tracar(q, cor, x0, y0, x1, y1);
            const float dx = x1 - x0;
            const float dy = (y1 - y0) / kAspecto;
            const float n = std::hypot(dx, dy);
            if (n < 1e-4f) return;
            constexpr float kPonta = 0.016f;
            for (const float lado : {-1.0f, 1.0f}) {
                const float c = std::cos(2.6f);
                const float s = std::sin(2.6f) * lado;
                const float wx = (dx * c - dy * s) / n;
                const float wy = (dx * s + dy * c) / n;
                Tracar(q, cor, x1, y1, x1 + wx * kPonta, y1 + wy * kPonta * kAspecto);
            }
        }

        void Tracejado(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1,
                       const float traco) {
            const auto lado = [&](const float ax, const float ay, const float bx, const float by) {
                const float comprimento = std::hypot(bx - ax, (by - ay) / kAspecto);
                if (comprimento < 1e-4f) return;
                for (float d = 0.0f; d < comprimento; d += 2.0f * traco) {
                    const float u0 = d / comprimento;
                    const float u1 = std::min(1.0f, (d + traco) / comprimento);
                    Tracar(q, cor, ax + (bx - ax) * u0, ay + (by - ay) * u0, ax + (bx - ax) * u1, ay + (by - ay) * u1);
                }
            };
            lado(x0, y0, x1, y0);
            lado(x1, y0, x1, y1);
            lado(x1, y1, x0, y1);
            lado(x0, y1, x0, y0);
        }

        void NoCampo(Quadro& q, const Marca marca, const float x, const float y) {
            if (x > 0.02f && x < 0.98f && y > 0.02f && y < 0.98f) q.pontos.push_back({marca, x, y});
        }
    }
}
