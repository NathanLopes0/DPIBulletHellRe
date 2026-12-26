//
// As previas dos poderes da INF 221, a Maria Lucia: o observer, a bala de prata, o caso de borda, os
// testes e o Kanban. As regras deles estao em Poderes/INF221.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Poderes/INF221.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {

        Quadro PreviaDoObserver(const float t) {
            Quadro q;
            // O professor vai e volta: cada volta e um notify().
            constexpr float kVolta = 1.6f;
            const float fase = std::fmod(t, kVolta) / kVolta;
            const float profX = 0.3f + 0.4f * (fase < 0.5f ? fase * 2.0f : 2.0f - fase * 2.0f);
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, profX, kProfY});
            q.pontos.push_back({Marca::Aluno, 0.5f, 0.86f});
            static constexpr float kOlhos[2][2] = {{0.2f, 0.62f}, {0.8f, 0.58f}};
            const bool notifica = t >= kVolta * 0.5f && std::fmod(t, kVolta * 0.5f) < 0.3f;
            for (const auto& o : kOlhos) {
                Retangulo(q, Marca::Efeito, o[0] - 0.03f, o[1] - 0.015f, o[0] + 0.03f, o[1] + 0.015f);
                for (float u = 0.1f; u < 0.9f; u += 0.12f) {
                    const float x = o[0] + (profX - o[0]) * u;
                    const float y = o[1] + (kProfY - o[1]) * u;
                    Tracar(q, Marca::Apagado, x, y, x + (profX - o[0]) * 0.03f, y + (kProfY - o[1]) * 0.03f);
                }
                if (notifica) {
                    const float u = std::fmod(t, kVolta * 0.5f) / 0.3f;
                    q.pontos.push_back({Marca::Duvida, o[0] + (profX - o[0]) * u, o[1] + (kProfY - o[1]) * u});
                }
            }
            if (notifica) q.rotulos.push_back({"notify()", profX, kProfY + 0.1f});
            return q;
        }

        Quadro PreviaDaBalaDePrata(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.86f;
            q.pontos.push_back({Marca::Aluno, 0.5f, kY});
            constexpr float kSai = 1.2f;
            if (t < kSai) {
                // Os acertos enchem o anel em volta dele.
                NoCampo(q, Marca::Duvida, 0.5f, kY - 0.12f - 0.55f * std::fmod(t, 0.3f) / 0.3f);
                Circulo(q, Marca::Apagado, 0.5f, kY, 0.08f, 12);
                Circulo(q, Marca::Efeito, 0.5f, kY, 0.08f * Fase(t, 0.0f, kSai), 12);
            } else {
                const float u = Fase(t, kSai, kSai + 1.4f);
                if (u < 1.0f) {
                    const float y = kY - 0.1f - (kY - 0.22f) * u;
                    q.pontos.push_back({Marca::Duvida, 0.5f, y});
                    Circulo(q, Marca::Efeito, 0.5f, y, 0.05f, 12);
                    q.rotulos.push_back({"x5", 0.6f, y});
                } else {
                    q.rotulos.push_back({"!!!!!", 0.5f, 0.22f});
                }
            }
            return q;
        }

        Quadro PreviaDoCasoDeBorda(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.76f;
            constexpr float kProfY = 0.12f;
            constexpr float kSobe = 1.3f;
            constexpr float kEntre = 0.2f;
            constexpr float kPrimeira = 0.05f;
            constexpr float kAcha = 1.2f;
            q.pontos.push_back({Marca::Professor, kX, kProfY});
            const int passaram = Raspar(q, kX, kY, {{0.3f, 1.0f}, {0.75f, -1.0f}, {kAcha, 1.0f}}, t);
            // Achado o defeito, as Duvidas seguintes sobem com o anel.
            int carregadas = 0;
            bool dobrando = false;
            for (int n = 0; kPrimeira + kEntre * static_cast<float>(n) <= t; ++n) {
                const float sai = kPrimeira + kEntre * static_cast<float>(n);
                const bool carregada = sai > kAcha && carregadas < CasoDeBorda::kDuvidas;
                if (carregada) ++carregadas;
                const float y = kY - 0.07f - kSobe * (t - sai);
                if (y < kProfY + 0.04f) {
                    if (carregada && y > kProfY - 0.2f) {
                        dobrando = true;
                        Circulo(q, Marca::Efeito, kX, kProfY, 0.06f, 14);
                    }
                    continue;
                }
                q.pontos.push_back({Marca::Duvida, kX, y});
                if (carregada) Circulo(q, Marca::Efeito, kX, y, 0.026f, 10);
            }
            for (int k = 0; t >= kAcha && k < CasoDeBorda::kDuvidas - carregadas; ++k) {
                const float x = kX + 0.022f * (static_cast<float>(k) - 0.5f * static_cast<float>(CasoDeBorda::kDuvidas - carregadas - 1));
                Tracar(q, Marca::Efeito, x, kY + 0.1f, x, kY + 0.13f);
            }
            if (passaram > 0 && t < kAcha + 0.4f) q.rotulos.push_back({CasoDeBorda::Teste(passaram), 0.68f, kY});
            if (dobrando) q.rotulos.push_back({"×2", 0.62f, kProfY});
            return q;
        }

        Quadro PreviaDosTestes(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.82f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            constexpr float kChega = 2.0f;
            const int passando = t < kChega ? std::min(3, 1 + static_cast<int>(t / 0.6f)) : 2;
            for (int k = 0; k < passando; ++k) {
                const float x = kX - 0.06f + 0.06f * static_cast<float>(k);
                Retangulo(q, Marca::Efeito, x - 0.02f, kY - 0.13f, x + 0.02f, kY - 0.1f);
                // O visto de quem passou.
                Tracar(q, Marca::Efeito, x - 0.012f, kY - 0.115f, x - 0.003f, kY - 0.106f);
                Tracar(q, Marca::Efeito, x - 0.003f, kY - 0.106f, x + 0.012f, kY - 0.124f);
            }
            if (t < kChega) {
                NoCampo(q, Marca::TiroDoProfessor, kX, 0.25f + (kY - 0.25f) * t / kChega);
                q.rotulos.push_back({"testes passando", kX, kY - 0.2f});
            } else {
                Xis(q, Marca::Efeito, kX + 0.06f, kY - 0.115f, 0.02f);
                q.rotulos.push_back({"teste quebrou", kX, kY - 0.2f});
            }
            return q;
        }

        Quadro PreviaDoKanban(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            q.pontos.push_back({Marca::Aluno, 0.5f, 0.86f});
            // As Duvidas acertam e concluem um cartao; com ele, os mais velhos (os de baixo) sao riscados.
            constexpr float kCorta = 1.2f;
            for (int k = 0; k < 12; ++k) {
                const float x = 0.12f + 0.07f * static_cast<float>(k % 11);
                const float y = 0.25f + 0.05f * static_cast<float>(k % 5) + 0.1f * static_cast<float>(k / 6) + 0.03f * t;
                const bool velho = k >= 8;
                if (velho && t >= kCorta + 0.3f) continue;
                q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                if (velho && t >= kCorta) Tracar(q, Marca::Efeito, x - 0.02f, y + 0.02f, x + 0.02f, y - 0.02f);
            }
            Retangulo(q, Marca::Efeito, 0.64f, 0.08f, 0.9f, 0.16f);
            q.rotulos.push_back({t < kCorta ? "WIP 12/8" : "WIP 8/8", 0.77f, 0.12f});
            if (t < kCorta) {
                const float feito = t / kCorta;
                q.pontos.push_back({Marca::Duvida, 0.5f, 0.8f - 0.6f * std::fmod(feito * 3.0f, 1.0f)});
                Tracar(q, Marca::Efeito, 0.64f, 0.18f, 0.64f + 0.26f * feito, 0.18f);
            }
            return q;
        }

        Quadro PreviaDaEntregaContinua(const float t) {
            Quadro q;
            constexpr float kEntrega = 2.0f;
            constexpr float kPega = 2.8f;
            constexpr float kY = 0.7f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // Ele desvia de tudo; o pipeline anda por cima dele.
            const float ax = 0.42f + 0.1f * std::sin(Math::TwoPi * t / kEntrega) * (t < kEntrega ? 1.0f : 0.0f);
            for (int k = 0; k < 5; ++k) {
                const float y = std::fmod(0.2f + 0.16f * static_cast<float>(k) + 0.25f * t, 0.8f) + 0.12f;
                const float x = 0.1f + 0.19f * static_cast<float>(k);
                if (std::fabs(x - ax) > 0.1f || std::fabs(y - kY) > 0.2f) q.pontos.push_back({Marca::TiroDoProfessor, x, y});
            }
            const float feito = t < kEntrega ? static_cast<float>(EntregaContinua::kEtapas) * t / kEntrega : 0.0f;
            for (int k = 0; k < EntregaContinua::kEtapas; ++k) {
                const float x = 0.3f + 0.15f * static_cast<float>(k);
                constexpr float kTopo = 0.88f;
                Retangulo(q, Marca::Efeito, x, kTopo, x + 0.11f, kTopo + 0.05f);
                const float cheio = std::clamp(feito - static_cast<float>(k), 0.0f, 1.0f);
                for (float d = 0.01f; d < 0.11f * cheio; d += 0.014f) Tracar(q, Marca::Efeito, x + d, kTopo, x + d, kTopo + 0.05f);
                if (k + 1 < EntregaContinua::kEtapas) Tracar(q, Marca::Efeito, x + 0.11f, kTopo + 0.025f, x + 0.15f, kTopo + 0.025f);
            }
            const int etapa = std::min(EntregaContinua::kEtapas - 1, static_cast<int>(feito));
            q.rotulos.push_back({t < kEntrega ? EntregaContinua::Etapa(etapa) : "deploy", 0.16f, 0.905f});
            if (t >= kEntrega && t < kPega) {
                q.pontos.push_back({Marca::Estrela, ax + 0.14f * (1.0f - Fase(t, kEntrega + 0.3f, kPega)), kY - 0.1f + 0.1f * Fase(t, kEntrega, kPega)});
            }
            q.pontos.push_back({Marca::Aluno, ax, kY});
            return q;
        }

        Quadro PreviaDoCodeFreeze(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.72f;
            constexpr float kCongela = 0.7f;
            constexpr float kQuebra = kCongela + CodeFreeze::kDura;
            constexpr float kSolta = 2.8f;
            constexpr float kDesce = 0.42f;
            constexpr float kRaio = kPorPixel * CodeFreeze::kRaio;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            const auto cristal = [&](const float x, const float y, const float tamanho) {
                for (int r = 0; r < 3; ++r) {
                    const float a = Math::Pi * static_cast<float>(r) / 3.0f;
                    const float dx = tamanho * std::cos(a);
                    const float dy = tamanho * kAspecto * std::sin(a);
                    Tracar(q, Marca::Efeito, x - dx, y - dy, x + dx, y + dy);
                }
            };
            const auto aberta = [](const float quando) { return Fase(quando, kCongela, kCongela + CodeFreeze::kAbre); };
            const float ate = std::min(t, kQuebra);
            constexpr float kPasso = 0.04f;
            for (int n = 0; n < 9; ++n) {
                const float x = 0.14f + 0.72f * std::fmod(0.37f * static_cast<float>(n), 1.0f);
                float y = 0.4f - 0.224f * static_cast<float>(n % 5);
                // Os que estao na area, e os que entram nela, param: a conta anda em passos curtos.
                bool parado = false;
                for (float s = 0.0f; s < ate; s += kPasso) {
                    parado = std::hypot(x - kX, (y - kY) / kAspecto) < kRaio * aberta(s);
                    if (!parado) y += kDesce * std::min(kPasso, ate - s);
                }
                // No lancamento, os parados quebram, e os outros seguem.
                const float depois = std::max(0.0f, t - kQuebra);
                if (parado && t >= kQuebra) {
                    if (depois < 0.3f) cristal(x, y, 0.03f + 0.12f * depois);
                    continue;
                }
                y += kDesce * depois;
                if (y <= 0.18f) continue;
                NoCampo(q, Marca::TiroDoProfessor, x, y);
                if (parado) cristal(x, y, 0.03f);
            }
            if (t < kQuebra) Onda(q, kX, kY, kRaio * aberta(t), Marca::Efeito);
            if (t >= kCongela && t < kSolta) q.rotulos.push_back({t < kQuebra ? "freeze" : "release", kX, kY + 0.16f});
            Focar(q, kX, kY, t >= kCongela && t < kSolta);
            return q;
        }
    }
}
