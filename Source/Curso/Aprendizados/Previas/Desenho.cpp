//
// Os tracos que as previas dividem (Desenho.h).
//

#include "Desenho.h"

#include <algorithm>
#include <cmath>
#include <string>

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
            const auto dentro = [](const float x, const float y) {
                return x >= 0.0f && x <= 1.0f && y >= 0.0f && y <= 1.0f;
            };
            for (int k = 0; k < lados; ++k) {
                const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(lados);
                const float a1 = Math::TwoPi * static_cast<float>(k + 1) / static_cast<float>(lados);
                const float x0 = cx + raio * std::cos(a0);
                const float y0 = cy + raio * std::sin(a0);
                const float x1 = cx + raio * std::cos(a1);
                const float y1 = cy + raio * std::sin(a1);
                if (dentro(x0, y0) && dentro(x1, y1)) Tracar(q, cor, x0, y0, x1, y1);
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

        void RetaTracejada(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1,
                           const float traco) {
            const float comprimento = std::hypot(x1 - x0, (y1 - y0) / kAspecto);
            if (comprimento < 1e-4f) return;
            for (float d = 0.0f; d < comprimento; d += 2.0f * traco) {
                const float u0 = d / comprimento;
                const float u1 = std::min(1.0f, (d + traco) / comprimento);
                Tracar(q, cor, x0 + (x1 - x0) * u0, y0 + (y1 - y0) * u0, x0 + (x1 - x0) * u1, y0 + (y1 - y0) * u1);
            }
        }

        void Tracejado(Quadro& q, const Marca cor, const float x0, const float y0, const float x1, const float y1,
                       const float traco) {
            RetaTracejada(q, cor, x0, y0, x1, y0, traco);
            RetaTracejada(q, cor, x1, y0, x1, y1, traco);
            RetaTracejada(q, cor, x1, y1, x0, y1, traco);
            RetaTracejada(q, cor, x0, y1, x0, y0, traco);
        }

        void NoCampo(Quadro& q, const Marca marca, const float x, const float y) {
            if (x > 0.02f && x < 0.98f && y > 0.02f && y < 0.98f) q.pontos.push_back({marca, x, y});
        }

        void Onda(Quadro& q, const float cx, const float cy, const float raio, const Marca cor) {
            if (raio <= 0.0f) return;
            constexpr int kLados = 28;
            const auto ponto = [&](const int k) {
                const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kLados);
                return std::pair<float, float>{cx + raio * std::cos(a), cy + raio * kAspecto * std::sin(a)};
            };
            const auto dentro = [](const std::pair<float, float>& p) {
                return p.first >= 0.0f && p.first <= 1.0f && p.second >= 0.0f && p.second <= 1.0f;
            };
            for (int k = 0; k < kLados; ++k) {
                const auto a = ponto(k);
                const auto b = ponto(k + 1);
                if (dentro(a) && dentro(b)) Tracar(q, cor, a.first, a.second, b.first, b.second);
            }
        }

        void ForaDaOnda(Quadro& q, const std::vector<std::pair<float, float>>& tiros, const float cx, const float cy,
                        const float raio) {
            for (const auto& [x, y] : tiros) {
                if (raio > 0.0f && std::hypot(x - cx, (y - cy) / kAspecto) <= raio) continue;
                q.pontos.push_back({Marca::TiroDoProfessor, x, y});
            }
        }

        int Raspar(Quadro& q, const float x, const float y, const std::vector<Rente>& tiros, const float t) {
            constexpr float kFaixa = 0.052f;
            constexpr float kPassa = 0.066f;
            constexpr float kDesce = 0.75f;
            constexpr float kAcende = 0.22f;
            int passaram = 0;
            float desde = kAcende;
            float lado = 0.0f;
            for (const Rente& r : tiros) {
                const float dy = kDesce * (t - r.quando);
                if (dy > -0.42f) NoCampo(q, Marca::TiroDoProfessor, x + r.lado * kPassa, y + dy);
                if (t < r.quando) continue;
                ++passaram;
                desde = t - r.quando;
                lado = r.lado;
            }
            constexpr int kLados = 16;
            for (int k = 0; k < kLados; ++k) {
                const float a0 = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kLados);
                const float a1 = Math::TwoPi * static_cast<float>(k + 1) / static_cast<float>(kLados);
                const bool acesa = desde < kAcende && std::cos(0.5f * (a0 + a1)) * lado > 0.5f;
                Tracar(q, acesa ? Marca::Efeito : Marca::Apagado, x + kFaixa * std::cos(a0), y + kFaixa * kAspecto * std::sin(a0),
                       x + kFaixa * std::cos(a1), y + kFaixa * kAspecto * std::sin(a1));
            }
            q.pontos.push_back({Marca::Aluno, x, y});
            return passaram;
        }

        void Contar(Quadro& q, const float x, const float y, const int raspoes, const int precisa) {
            q.rotulos.push_back({std::to_string(std::min(raspoes, precisa)) + "/" + std::to_string(precisa), x, y + 0.16f});
        }

        void Focar(Quadro& q, const float x, const float y, const bool segurando) {
            q.pontos.push_back({Marca::Aluno, x, y});
            if (!segurando) return;
            constexpr float kLado = 0.05f;
            constexpr float kBraco = 0.022f;
            for (const float sx : {-1.0f, 1.0f}) {
                for (const float sy : {-1.0f, 1.0f}) {
                    const float cx = x + sx * kLado;
                    const float cy = y + sy * kLado * kAspecto;
                    Tracar(q, Marca::Foco, cx, cy, cx - sx * kBraco, cy);
                    Tracar(q, Marca::Foco, cx, cy, cx, cy - sy * kBraco * kAspecto);
                }
            }
        }

        const std::vector<std::pair<float, float>>& CampoCheio() {
            static const std::vector<std::pair<float, float>> kTiros = {
                {0.12f, 0.34f}, {0.26f, 0.44f}, {0.38f, 0.31f}, {0.62f, 0.38f}, {0.74f, 0.30f}, {0.88f, 0.42f}, {0.18f, 0.58f},
                {0.34f, 0.56f}, {0.46f, 0.50f}, {0.58f, 0.57f}, {0.70f, 0.52f}, {0.84f, 0.62f}, {0.28f, 0.72f}, {0.68f, 0.74f}};
            return kTiros;
        }
    }
}
