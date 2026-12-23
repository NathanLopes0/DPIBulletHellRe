//
// As previas dos poderes da INF 221, a Maria Lucia: o observer, a bala de prata, a sprint, os testes e o
// Kanban. As regras deles estao em Poderes/INF221.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>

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
            q.legenda = notifica ? "ele muda de direção: cada olho atira nele" : "a cada 15 acertos, um olho se inscreve";
            return q;
        }

        Quadro PreviaDaBalaDePrata(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.86f;
            q.pontos.push_back({Marca::Aluno, 0.5f, kY});
            constexpr float kSai = 0.8f;
            if (t >= kSai) {
                const float u = Fase(t, kSai, kSai + 1.4f);
                if (u < 1.0f) {
                    const float y = kY - 0.1f - (kY - 0.22f) * u;
                    q.pontos.push_back({Marca::Duvida, 0.5f, y});
                    Circulo(q, Marca::Efeito, 0.5f, y, 0.05f, 12);
                    q.rotulos.push_back({"x4", 0.6f, y});
                } else {
                    q.rotulos.push_back({"!!!!", 0.5f, 0.22f});
                }
            }
            q.legenda = t < kSai ? "a cada 10 s, a bala de prata" : "quatro Dúvidas juntas, que acertam como quatro";
            return q;
        }

        Quadro PreviaDaSprint(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            constexpr float kLiga = 1.0f;
            const bool correndo = t >= kLiga;
            const float x = 0.5f + 0.3f * std::sin((correndo ? 1.3f : 1.0f) * 1.6f * t);
            q.pontos.push_back({Marca::Aluno, x, kY});
            const float y = kY - 0.1f - 0.6f * std::fmod(t, 0.5f) / 0.5f;
            NoCampo(q, Marca::Duvida, x, y);
            if (correndo) {
                NoCampo(q, Marca::Duvida, x + 0.04f, y);
                const float resta = 1.0f - Fase(t, kLiga, kCicloDaPrevia);
                Retangulo(q, Marca::Apagado, x - 0.08f, kY - 0.1f, x + 0.08f, kY - 0.08f);
                Tracar(q, Marca::Efeito, x - 0.08f, kY - 0.09f, x - 0.08f + 0.16f * resta, kY - 0.09f);
                q.rotulos.push_back({"sprint", x, kY - 0.15f});
            }
            q.legenda = correndo ? "por 3 s, mais rápido, e cada Dúvida sai em dobro" : "a cada 12 s, uma sprint";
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
            q.legenda = t < kChega ? "a cada 8 s sem levar tiro, um teste passa" : "o acerto quebra um teste, e não tira nota";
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
            q.legenda = t < kCorta ? "cada dez acertos concluem um cartão" : "e o cartão cancela os tiros mais velhos";
            return q;
        }
    }
}
