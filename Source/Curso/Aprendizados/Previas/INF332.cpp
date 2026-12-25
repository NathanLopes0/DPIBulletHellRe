//
// As previas dos poderes da INF 332: a divisao e conquista, o algoritmo guloso, o fecho convexo, as
// n-rainhas e a particao. As regras deles estao em Poderes/INF332.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Poderes/INF332.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        Quadro PreviaDaDivisao(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            constexpr float kSai = 0.2f;
            constexpr float kSobe = 0.32f;
            constexpr float kPrimeira = 0.9f;
            constexpr float kSegunda = 1.7f;
            constexpr float kAbre = 0.16f;
            constexpr float kNoTopo = kSai + (kY - 0.06f) / kSobe;   // quando os ramos chegam ao alto do campo
            const auto altura = [&](const float s) { return kY - 0.06f - kSobe * (s - kSai); };
            if (t >= kSai && t < kPrimeira) NoCampo(q, Marca::Duvida, kX, altura(t));
            if (t >= kPrimeira) {
                // A primeira divisao: o traco da recursao ate as filhas, e cada filha se divide de novo.
                const float y1 = altura(kPrimeira);
                q.rotulos.push_back({"÷", kX, y1 + 0.05f});
                for (const float lado : {-1.0f, 1.0f}) {
                    const float ate = std::min(t, kSegunda);
                    const float x1 = kX + lado * kAbre * (ate - kPrimeira);
                    Tracar(q, Marca::Efeito, kX, y1, x1, altura(ate));
                    if (t < kSegunda) {
                        NoCampo(q, Marca::Duvida, x1, altura(t));
                        continue;
                    }
                    for (const float lado2 : {-1.0f, 1.0f}) {
                        const float ramo = std::min(t, kNoTopo);
                        const float x2 = x1 + lado2 * kAbre * 0.6f * (ramo - kSegunda);
                        Tracar(q, Marca::Efeito, x1, altura(kSegunda), x2, altura(ramo));
                        NoCampo(q, Marca::Duvida, x2, altura(t));
                    }
                }
                if (t >= kSegunda) q.rotulos.push_back({"n/4", kX, altura(kSegunda) + 0.05f});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoGuloso(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            // Tres derrubaveis; a gulosa vai sempre no mais perto dela: o A, o C, o B e o professor.
            const float alvos[4][2] = {{0.3f, 0.5f}, {0.42f, 0.24f}, {0.66f, 0.36f}, {kProfX, kProfY + 0.05f}};
            constexpr float kPerna = 0.6f;
            constexpr float kSai = 0.3f;
            const int perna = std::clamp(static_cast<int>((t - kSai) / kPerna), 0, 3);
            for (int k = 0; k < 3; ++k) {
                if (t < kSai + kPerna * static_cast<float>(k + 1)) {
                    q.pontos.push_back({Marca::TiroDoProfessor, alvos[k][0], alvos[k][1]});
                }
            }
            if (t >= kSai) {
                const float u = std::min(1.0f, (t - kSai - kPerna * static_cast<float>(perna)) / kPerna);
                const float x0 = perna == 0 ? kX : alvos[perna - 1][0];
                const float y0 = perna == 0 ? kY - 0.06f : alvos[perna - 1][1];
                const float x = x0 + (alvos[perna][0] - x0) * u;
                const float y = y0 + (alvos[perna][1] - y0) * u;
                if (u < 1.0f || perna < 3) {
                    NoCampo(q, Marca::Duvida, x, y);
                    RetaTracejada(q, Marca::Efeito, x, y, alvos[perna][0], alvos[perna][1], 0.015f);
                    q.rotulos.push_back({"min", x + 0.09f, y});
                }
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoFechoConvexo(const float t) {
            Quadro q;
            constexpr float kFecha = 1.75f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            // O aluno anda e marca um ponto em cada raspao.
            const std::vector<Vector2> kPontos = {Vector2(0.24f, 0.80f), Vector2(0.20f, 0.46f), Vector2(0.50f, 0.30f),
                                                  Vector2(0.80f, 0.48f), Vector2(0.74f, 0.82f)};
            constexpr float kPasso = 0.4f;
            constexpr float kPrimeiro = 0.1f;
            const float anda = std::clamp((t - kPrimeiro) / kPasso, 0.0f, static_cast<float>(kPontos.size() - 1));
            const auto k0 = static_cast<std::size_t>(anda);
            const std::size_t k1 = std::min(k0 + 1, kPontos.size() - 1);
            const Vector2 aluno = kPontos[k0] + (kPontos[k1] - kPontos[k0]) * (anda - static_cast<float>(k0));
            std::vector<Vector2> marcados;
            for (std::size_t k = 0; k < kPontos.size(); ++k) {
                const float quando = kPrimeiro + kPasso * static_cast<float>(k);
                if (t < quando) break;
                marcados.push_back(kPontos[k]);
                // O tiro que passou rente ali.
                if (t < quando + 0.25f) NoCampo(q, Marca::TiroDoProfessor, kPontos[k].x + 0.066f, kPontos[k].y + 0.75f * (t - quando));
            }
            const std::vector<Vector2> fecho = FechoConvexo::Fecho(marcados);
            const bool fechou = t >= kFecha;
            for (const auto& [x, y] : CampoCheio()) {
                if (fechou && FechoConvexo::Dentro(fecho, Vector2(x, y), 0.02f)) {
                    if (t < kFecha + 0.35f) Xis(q, Marca::Efeito, x, y, 0.014f);
                    continue;
                }
                q.pontos.push_back({Marca::TiroDoProfessor, x, y});
            }
            if (t < kFecha + 0.8f) {
                for (const Vector2& p : marcados) Circulo(q, Marca::Efeito, p.x, p.y, 0.012f, 8);
                const Marca cor = fechou ? Marca::Efeito : Marca::Apagado;
                for (std::size_t k = 0; k < fecho.size(); ++k) {
                    const Vector2& a = fecho[k];
                    const Vector2& b = fecho[(k + 1) % fecho.size()];
                    Tracar(q, cor, a.x, a.y, b.x, b.y);
                }
            }
            q.pontos.push_back({Marca::Aluno, aluno.x, aluno.y});
            q.rotulos.push_back({std::to_string(marcados.size()) + "/" + std::to_string(FechoConvexo::kRaspoes), 0.5f, 0.94f});
            return q;
        }

        Quadro PreviaDasRainhas(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.68f;
            constexpr float kCasaP = 0.09f;
            constexpr float kAgem = 1.3f;
            constexpr float kApaga = 0.7f;
            const float lado = kCasaP * static_cast<float>(NRainhas::kN);
            const float x0 = kX - lado / 2.0f;
            const float y0 = kY - lado / 2.0f;
            const NRainhas::Tabuleiro rainhas = NRainhas::Solucao(0);
            const bool agindo = t >= kAgem;
            // Os tiros caindo; com as rainhas, os que estao nas linhas delas viram x.
            const float xs[7] = {0.33f, 0.41f, 0.47f, 0.56f, 0.62f, 0.68f, 0.38f};
            for (int k = 0; k < 7; ++k) {
                const float y = 0.22f + 0.1f * static_cast<float>(k % 4) + 0.15f * std::min(t, kAgem);
                const Vector2 noTabuleiro((xs[k] - x0) / kCasaP * NRainhas::kCasa, (y - y0) / kCasaP * NRainhas::kCasa);
                const bool naMira = NRainhas::NaMira(rainhas, noTabuleiro, 0.22f * NRainhas::kCasa);
                if (agindo && naMira) {
                    if (t < kAgem + kApaga) Xis(q, Marca::Efeito, xs[k], y, 0.014f);
                    continue;
                }
                NoCampo(q, Marca::TiroDoProfessor, xs[k], y);
            }
            if (agindo) {
                // O tabuleiro em pontilhado, as rainhas e, por um instante, as linhas delas.
                for (int k = 0; k <= NRainhas::kN; ++k) {
                    const float a = static_cast<float>(k) * kCasaP;
                    Tracejado(q, Marca::Efeito, x0 + a, y0, x0 + a, y0 + lado, 0.012f);
                    Tracejado(q, Marca::Efeito, x0, y0 + a, x0 + lado, y0 + a, 0.012f);
                }
                for (int linha = 0; linha < NRainhas::kN; ++linha) {
                    const float cx = x0 + (static_cast<float>(rainhas[static_cast<std::size_t>(linha)]) + 0.5f) * kCasaP;
                    const float cy = y0 + (static_cast<float>(linha) + 0.5f) * kCasaP;
                    // A coroa: tres pontas.
                    Tracar(q, Marca::Aluno, cx - 0.02f, cy + 0.02f, cx + 0.02f, cy + 0.02f);
                    Tracar(q, Marca::Aluno, cx - 0.02f, cy + 0.02f, cx - 0.02f, cy - 0.02f);
                    Tracar(q, Marca::Aluno, cx + 0.02f, cy + 0.02f, cx + 0.02f, cy - 0.02f);
                    Tracar(q, Marca::Aluno, cx - 0.02f, cy - 0.02f, cx, cy);
                    Tracar(q, Marca::Aluno, cx + 0.02f, cy - 0.02f, cx, cy);
                    if (t < kAgem + kApaga) Tracar(q, Marca::Efeito, x0, cy, x0 + lado, cy);
                }
            }
            q.pontos.push_back({Marca::Aluno, kX, kY + 0.01f});
            return q;
        }

        Quadro PreviaDaParticao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.1f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            constexpr float kAge = 1.1f;
            constexpr float kCorredorP = 0.1f;
            const bool agindo = t >= kAge;
            const float xs[8] = {0.42f, 0.47f, 0.52f, 0.57f, 0.36f, 0.64f, 0.5f, 0.45f};
            for (int k = 0; k < 8; ++k) {
                const float y = 0.35f + 0.06f * static_cast<float>(k);
                float x = xs[k];
                if (agindo && std::fabs(x - kX) < kCorredorP) {
                    const float lado = x > kX ? 1.0f : -1.0f;
                    x = lado > 0.0f ? std::min(x + 0.4f * (t - kAge), kX + kCorredorP)
                                    : std::max(x - 0.4f * (t - kAge), kX - kCorredorP);
                }
                NoCampo(q, Marca::TiroDoProfessor, x, y);
            }
            if (agindo) {
                // A linha do pivo sobe do aluno, e as bordas do corredor.
                const float topo = kY - (kY - 0.3f) * Fase(t, kAge, kAge + 0.3f);
                Tracar(q, Marca::Aluno, kX, kY - 0.04f, kX, topo);
                Tracejado(q, Marca::Efeito, kX - kCorredorP, kY - 0.04f, kX - kCorredorP, 0.3f, 0.015f);
                Tracejado(q, Marca::Efeito, kX + kCorredorP, kY - 0.04f, kX + kCorredorP, 0.3f, 0.015f);
                q.rotulos.push_back({"pivô", kX, 0.26f});
            }
            for (int n = 0; agindo && n < 6; ++n) {
                const float sai = kAge + 0.35f + 0.25f * static_cast<float>(n);
                if (t >= sai) NoCampo(q, Marca::Duvida, kX, kY - 0.06f - 0.7f * (t - sai));
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDaMochila(const float t) {
            Quadro q;
            constexpr float kX = 0.42f;
            constexpr float kY = 0.74f;
            constexpr float kGasta = 0.7f;
            constexpr float kEntrou = 1.2f;
            constexpr float kVolta = 1.5f;
            const Vector2 aluno(kX, kY / kAspecto);
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // Os mais perto entram; os outros a onda leva.
            std::vector<Vector2> onde;
            for (const auto& [x, y] : CampoCheio()) onde.emplace_back(x, y / kAspecto);
            std::vector<std::size_t> dentro = Mochila::Encher(aluno, onde);
            constexpr std::size_t kNaPrevia = 6;
            if (dentro.size() > kNaPrevia) dentro.resize(kNaPrevia);
            constexpr float kMx = 0.66f;
            constexpr float kMy = 0.74f;
            const float vai = Fase(t, kGasta, kEntrou);
            for (std::size_t i = 0; i < onde.size(); ++i) {
                const auto& [x, y] = CampoCheio()[i];
                const auto em = std::find(dentro.begin(), dentro.end(), i);
                if (em == dentro.end()) {
                    if (t < kEntrou) q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                    continue;
                }
                const auto k = static_cast<float>(em - dentro.begin());
                if (t < kVolta) {
                    const float cx = kMx - 0.03f + 0.03f * std::fmod(k, 3.0f);
                    const float cy = kMy + 0.02f - 0.045f * std::floor(k / 3.0f);
                    q.pontos.push_back({Marca::TiroDoProfessor, x + (cx - x) * vai, y + (cy - y) * vai});
                    continue;
                }
                const float sobe = Fase(t, kVolta + 0.12f * k, kVolta + 0.12f * k + 0.7f);
                if (sobe < 1.0f) q.pontos.push_back({Marca::Duvida, kMx + (0.5f - kMx) * sobe, kMy - 0.05f + (0.17f - kMy) * sobe});
            }
            if (t >= kGasta) {
                Retangulo(q, Marca::Efeito, kMx - 0.055f, kMy - 0.07f, kMx + 0.055f, kMy + 0.07f);
                Tracar(q, Marca::Efeito, kMx - 0.025f, kMy - 0.07f, kMx - 0.025f, kMy - 0.11f);
                Tracar(q, Marca::Efeito, kMx - 0.025f, kMy - 0.11f, kMx + 0.025f, kMy - 0.11f);
                Tracar(q, Marca::Efeito, kMx + 0.025f, kMy - 0.11f, kMx + 0.025f, kMy - 0.07f);
                q.rotulos.push_back({std::to_string(Mochila::kCabem) + "/" + std::to_string(Mochila::kCabem), kMx + 0.15f, kMy});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDaBuscaBinaria(const float t) {
            Quadro q;
            constexpr float kX = 0.41f;
            constexpr float kY = 0.82f;
            constexpr float kPrimeiro = 0.7f;
            constexpr float kEntre = 0.75f;
            constexpr float kRisca = 0.35f;
            constexpr float kTopo = 0.22f;
            constexpr float kPe = 0.92f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // A cada passo, a metade em que o aluno nao esta e riscada, e os tiros dela somem.
            BuscaBinaria::Busca busca;
            BuscaBinaria::Trecho resta{0.0f, 1.0f};
            for (int k = 0; k < 3; ++k) {
                const float quando = kPrimeiro + kEntre * static_cast<float>(k);
                if (t < quando) break;
                const BuscaBinaria::Trecho fora = busca.Passo(kX, 0.0f, 1.0f);
                resta = busca.Resta();
                const float meio = kX < fora.lo ? fora.lo : fora.hi;
                Tracar(q, Marca::Efeito, meio, kTopo, meio, kPe);
                if (t >= quando + kRisca) continue;
                const float largura = fora.hi - fora.lo;
                for (int linha = 0; linha < 5; ++linha) {
                    const float y = kTopo + 0.06f + 0.14f * static_cast<float>(linha);
                    Tracar(q, Marca::Efeito, fora.lo + 0.1f * largura, y + 0.05f, fora.hi - 0.1f * largura, y);
                }
            }
            for (const auto& [x, y] : CampoCheio()) {
                if (resta.Tem(x)) q.pontos.push_back({Marca::TiroDoProfessor, x, y});
            }
            q.rotulos.push_back({"lo", std::clamp(resta.lo, 0.05f, 0.95f), 0.96f});
            q.rotulos.push_back({"hi", std::clamp(resta.hi, 0.05f, 0.95f), 0.96f});
            Focar(q, kX, kY, t >= 0.2f && t < 3.0f);
            return q;
        }
    }
}
