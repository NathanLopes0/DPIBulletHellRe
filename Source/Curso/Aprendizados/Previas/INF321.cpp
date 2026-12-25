//
// As previas dos poderes da INF 321: o CSS responsivo, a Promise, o event bubbling, o 404 e o 301. As
// regras deles estao em Poderes/INF321.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>

#include "../../../Motor/Math.h"
#include "../Poderes/INF321.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        Quadro PreviaDoCss(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            const float terco = kCicloDaPrevia / 3.0f;
            const auto media = static_cast<Css::Media>(std::min(2, static_cast<int>(t / terco)));
            const float desde = t - terco * static_cast<float>(static_cast<int>(media));
            const float x = media == Css::Media::Andando ? 0.3f + 0.35f * desde / terco : 0.5f;
            for (int n = 0; n < 4; ++n) {
                const float sai = 0.25f * static_cast<float>(n);
                if (desde < sai) break;
                const float y = kY - 0.06f - 0.55f * (desde - sai);
                if (media == Css::Media::Parado) {
                    // display: grid - quatro em bloco.
                    for (const float dx : {-0.012f, 0.012f}) {
                        for (const float dy : {-0.012f, 0.012f}) NoCampo(q, Marca::Duvida, x + dx, y + dy);
                    }
                } else if (media == Css::Media::Foco) {
                    // width: 200% - largas.
                    NoCampo(q, Marca::Duvida, x - 0.015f, y);
                    NoCampo(q, Marca::Duvida, x + 0.015f, y);
                } else if (desde - sai < 0.45f) {
                    // transform: rotate - uma volta em torno do aluno.
                    const float a = -Math::Pi / 2.0f + Math::TwoPi * (desde - sai) / 0.45f;
                    NoCampo(q, Marca::Duvida, x + 0.07f * std::cos(a), kY + 0.07f * kAspecto * std::sin(a));
                } else {
                    NoCampo(q, Marca::Duvida, x, kY - 0.1f - 0.55f * (desde - sai - 0.45f));
                }
            }
            q.rotulos.push_back({Css::Regra(media), x, kY - 0.13f});
            Focar(q, x, kY, media == Css::Media::Foco);
            return q;
        }

        Quadro PreviaDaPromise(const float t) {
            Quadro q;
            constexpr float kProfX = 0.6f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.4f;
            constexpr float kY = 0.86f;
            constexpr float kPara = 0.6f;
            constexpr float kResolve = 1.9f;
            constexpr float kParadaY = 0.5f;
            if (t < kPara) {
                NoCampo(q, Marca::Duvida, kX, kY - 0.06f - (kY - 0.06f - kParadaY) * t / kPara);
            } else if (t < kResolve) {
                q.pontos.push_back({Marca::Duvida, kX, kParadaY});
                q.rotulos.push_back({"pending", kX + 0.12f, kParadaY});
            } else {
                const float u = std::min(1.0f, (t - kResolve) / 0.35f);
                if (u < 1.0f) q.pontos.push_back({Marca::Duvida, kX + (kProfX - kX) * u, kParadaY + (kProfY + 0.05f - kParadaY) * u});
                if (t < kResolve + 0.8f) q.rotulos.push_back({".then()", kX, kParadaY - 0.08f});
            }
            // O derrubavel que encosta na pendente cai.
            constexpr float kEncosta = 1.3f;
            const float dx = 0.25f * (1.0f - Fase(t, 0.3f, kEncosta));
            if (t < kEncosta) q.pontos.push_back({Marca::TiroDoProfessor, kX + dx, kParadaY});
            else if (t < kEncosta + 0.35f) Xis(q, Marca::Efeito, kX + 0.02f, kParadaY, 0.016f);
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDaBolha(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.78f;
            constexpr float kProfY = 0.12f;
            constexpr float kSai = 1.0f;
            constexpr float kChega = 2.6f;
            q.pontos.push_back({Marca::Professor, kX, kProfY});
            const int passaram = Raspar(q, kX, kY, {{0.15f, -1.0f}, {0.4f, 1.0f}, {0.65f, 1.0f}, {0.9f, -1.0f}}, t);
            // Os tiros no caminho estouram quando ela encosta.
            const float u = Fase(t, kSai, kChega);
            const float raio = 0.05f * Bolha::Raio(u) / Bolha::kRaio;
            const float y = kY + (kProfY - kY) * u;
            const std::pair<float, float> kTiros[] = {{0.46f, 0.60f}, {0.56f, 0.50f}, {0.44f, 0.38f}, {0.55f, 0.28f}, {0.22f, 0.42f}, {0.8f, 0.36f}};
            for (const auto& [x, yDoTiro] : kTiros) {
                const bool noCaminho = std::fabs(x - kX) < 0.1f;
                if (noCaminho && u > 0.0f && y - raio * kAspecto <= yDoTiro) {
                    if (y - raio * kAspecto > yDoTiro - 0.06f) Xis(q, Marca::Efeito, x, yDoTiro, 0.014f);
                    continue;
                }
                NoCampo(q, Marca::TiroDoProfessor, x, yDoTiro);
            }
            if (u > 0.0f && u < 1.0f) {
                Onda(q, kX, y, raio, Marca::Efeito);
                q.rotulos.push_back({std::string("<") + Bolha::Elemento(u) + ">", kX + 0.2f, y});
            }
            if (t >= kChega && t < kChega + 0.4f) Circulo(q, Marca::Efeito, kX, kProfY, 0.05f + 0.1f * (t - kChega), 14);
            Contar(q, kX, kY, passaram, Bolha::kRaspoes);
            return q;
        }

        Quadro PreviaDo404(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.8f;
            constexpr float kComeca = 0.9f;
            constexpr float kAcaba = 2.4f;
            const bool fora = t >= kComeca && t < kAcaba;
            // Os tiros vem no aluno; no 404, passam por ele.
            for (int n = 0; n < 8; ++n) {
                const float sai = 0.35f * static_cast<float>(n) - 0.6f;
                const float y = kProfY + 0.05f + 0.55f * (t - sai);
                const bool chegou = y >= kY - 0.03f;
                if (chegou && !(sai + (kY - kProfY - 0.08f) / 0.55f >= kComeca && sai + (kY - kProfY - 0.08f) / 0.55f < kAcaba)) continue;
                NoCampo(q, Marca::TiroDoProfessor, kX + 0.01f * static_cast<float>(n % 3 - 1), y);
            }
            if (fora) {
                // O lugar vazio em volta dele, tracejado, girando.
                constexpr int kTracos = 8;
                for (int k = 0; k < kTracos; ++k) {
                    const float a0 = 1.6f * t + Math::TwoPi * static_cast<float>(k) / static_cast<float>(kTracos);
                    const float a1 = a0 + 0.55f * Math::TwoPi / static_cast<float>(kTracos);
                    Tracar(q, Marca::Efeito, kX + 0.06f * std::cos(a0), kY + 0.06f * kAspecto * std::sin(a0),
                           kX + 0.06f * std::cos(a1), kY + 0.06f * kAspecto * std::sin(a1));
                }
                q.rotulos.push_back({"404", kX, kY - 0.14f});
                q.rotulos.push_back({"?", kX + 0.07f, kY + 0.06f});
            }
            q.pontos.push_back({fora ? Marca::Apagado : Marca::Aluno, kX, kY});
            if (fora) q.pontos.push_back({Marca::Aluno, kX, kY + 0.002f});
            return q;
        }

        Quadro PreviaDo301(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            constexpr float kRedireciona = 1.3f;
            const float xs[5] = {0.36f, 0.45f, 0.55f, 0.63f, 0.2f};
            for (int k = 0; k < 5; ++k) {
                const float desce = 0.3f + 0.3f * std::min(t, kRedireciona) + 0.05f * static_cast<float>(k % 2);
                const bool perto = std::fabs(xs[k] - kX) < 0.16f;
                if (t < kRedireciona || !perto) {
                    NoCampo(q, Marca::TiroDoProfessor, xs[k], desce);
                    continue;
                }
                // Meia-volta: para o outro lado e para cima.
                const float s = t - kRedireciona;
                const float lado = xs[k] < kX ? -1.0f : 1.0f;
                const float x = xs[k] + lado * 0.15f * s;
                const float y = desce - 0.4f * s;
                NoCampo(q, Marca::TiroDoProfessor, x, y);
                if (s < 0.5f) Tracar(q, Marca::Efeito, xs[k], desce, x, y);
            }
            if (t >= kRedireciona && t < kRedireciona + 0.9f) q.rotulos.push_back({"301", kX, kY - 0.2f});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoLocalStorage(const float t) {
            Quadro q;
            constexpr float kY = 0.72f;
            constexpr float kMuda = 1.6f;
            const bool nova = t >= kMuda;
            const float ax = nova ? 0.5f : 0.36f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // A gaveta do navegador, que fica de uma prova para a outra.
            constexpr float kGx = 0.82f;
            constexpr float kGy = 0.5f;
            Retangulo(q, Marca::Efeito, kGx - 0.09f, kGy - 0.09f, kGx + 0.09f, kGy + 0.09f);
            Tracar(q, Marca::Efeito, kGx - 0.09f, kGy - 0.03f, kGx + 0.09f, kGy - 0.03f);
            for (int k = 0; k < 2; ++k) {
                const float bx = ax - 0.05f + 0.1f * static_cast<float>(k);
                constexpr float kBy = kY + 0.13f;
                const float gx = kGx - 0.04f + 0.08f * static_cast<float>(k);
                constexpr float kDentro = kGy + 0.03f;
                const float u = nova ? 1.0f - Fase(t, kMuda + 0.2f, kMuda + 0.8f) : Fase(t, 0.5f, 1.1f);
                q.pontos.push_back({Marca::Estrela, bx + (gx - bx) * u, kBy + (kDentro - kBy) * u});
            }
            if (!nova) q.rotulos.push_back({"setItem()", kGx, kGy - 0.16f});
            else q.rotulos.push_back({"getItem()", kGx, kGy - 0.16f});
            q.pontos.push_back({Marca::Aluno, ax, kY});
            // A prova nova chega com os tiros dela.
            if (nova) {
                for (int k = 0; k < 5; ++k) {
                    NoCampo(q, Marca::TiroDoProfessor, 0.14f + 0.12f * static_cast<float>(k), 0.18f + 0.22f * (t - kMuda));
                }
            }
            return q;
        }

        Quadro PreviaDoPolling(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.74f;
            constexpr float kBate[2] = {0.7f, 2.3f};
            constexpr float kPergunta = 0.45f;
            constexpr float kAbre = 0.22f;
            constexpr float kDesce = 0.16f;
            constexpr float kRaio = kPorPixel * Polling::kAlcance;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // Os tiros descem em volta do aluno; a onda de cada pergunta apaga os que ja chegaram perto.
            constexpr float kTiros[][2] = {{0.44f, 0.54f}, {0.57f, 0.60f}, {0.61f, 0.50f}, {0.40f, 0.32f}, {0.53f, 0.36f},
                                           {0.60f, 0.26f}, {0.20f, 0.46f}, {0.82f, 0.40f}};
            for (const auto& [x, y0] : kTiros) {
                bool apagado = false;
                for (const float bate : kBate) {
                    const float dy = (y0 + kDesce * bate - kY) / kAspecto;
                    apagado = apagado || (t >= bate + 0.5f * kAbre && std::hypot(x - kX, dy) <= kRaio);
                }
                if (!apagado) NoCampo(q, Marca::TiroDoProfessor, x, y0 + kDesce * t);
            }
            for (const float bate : kBate) {
                if (t >= bate - kPergunta && t < bate) q.rotulos.push_back({"GET /", kX, kY - 0.13f});
                if (t >= bate && t < bate + 0.6f) q.rotulos.push_back({Polling::Resposta(1), kX, kY - 0.13f});
                if (t >= bate && t < bate + 2.0f * kAbre) Onda(q, kX, kY, kRaio * Fase(t, bate, bate + kAbre), Marca::Efeito);
            }
            Focar(q, kX, kY, t >= 0.2f && t < 3.0f);
            return q;
        }
    }
}
