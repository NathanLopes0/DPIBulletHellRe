//
// As previas dos poderes da INF 321: o CSS responsivo, a Promise, a transition, o 404 e o 301. As
// regras deles estao em Poderes/INF321.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>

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
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = media == Css::Media::Parado    ? "@media (parado)"
                        : media == Css::Media::Andando ? "@media (andando)"
                                                       : "@media (foco)";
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
            q.legenda = t < kPara      ? "uma Dúvida em cada quatro é uma promessa"
                        : t < kResolve ? "pendente, ela já derruba o que encostar"
                                       : "resolvida, sai duas vezes mais rápida";
            return q;
        }

        Quadro PreviaDaTransition(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.8f;
            constexpr float kVira = 1.2f;
            constexpr float kImpulsoP = 0.6f;
            constexpr float kRapidez = 0.3f;
            // Vai para a direita, vira; a meia-volta e um impulso que acaba em ease-out.
            float x = 0.2f + kRapidez * std::min(t, kVira);
            if (t > kVira) {
                const float s = t - kVira;
                const float rapido = std::min(s, kImpulsoP);
                x -= kRapidez * Transition::kFator * rapido + kRapidez * std::max(0.0f, s - kImpulsoP);
                x = std::max(0.08f, x);
            }
            if (t >= kVira && t < kVira + 0.7f) {
                // A curva do ease-out atras do aluno.
                const float x0 = 0.2f + kRapidez * kVira;
                for (int k = 0; k < 6; ++k) {
                    const float a = static_cast<float>(k) / 6.0f;
                    const float b = static_cast<float>(k + 1) / 6.0f;
                    const auto ease = [](const float u) { return 1.0f - (1.0f - u) * (1.0f - u); };
                    Tracar(q, Marca::Efeito, x0 + 0.04f - 0.12f * a, kY + 0.08f - 0.08f * ease(a), x0 + 0.04f - 0.12f * b,
                           kY + 0.08f - 0.08f * ease(b));
                }
                q.rotulos.push_back({"transition", x0, kY - 0.12f});
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kVira               ? "andando para um lado"
                        : t < kVira + kImpulsoP ? "a meia-volta não freia: é impulso"
                                                : "no máximo uma a cada 1 s";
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
            q.legenda = t < kComeca ? "os tiros vêm em você"
                        : fora      ? "404 Not Found: eles passam sem achar ninguém"
                                    : "a cada 15 s, por 1,5 s";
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
            q.legenda = t < kRedireciona          ? "os tiros vêm perto de você"
                        : t < kRedireciona + 0.6f ? "301 Moved Permanently"
                                                  : "eles dão meia-volta e sobem";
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
            q.legenda = nova ? "na prova seguinte, elas já estão no bolso" : "acabou a prova: as que sobraram ficam";
            return q;
        }
    }
}
