//
// As previas dos poderes da INF 451 (o Goulart): o snapshot, o swap, o chmod, o kill -9 e o Round
// Robin. As regras deles estao em Poderes/INF451.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <tuple>
#include <utility>

#include "../Poderes/INF451.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        Quadro PreviaDoSnapshot(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            // O aluno anda da esquerda para a direita; o snapshot fica onde ele estava aos 0,35 s.
            const auto andando = [](const float s) {
                const float u = std::clamp(s / 1.3f, 0.0f, 1.0f);
                return std::pair<float, float>{0.25f + 0.45f * u, 0.82f - 0.12f * u};
            };
            constexpr float kTirou = 0.35f;
            constexpr float kAcerto = 1.3f;
            constexpr float kChegou = kAcerto + Snapshot::kRestaurar;
            const auto [sx, sy] = andando(kTirou);

            // O aluno: andando, depois puxado de volta pelo mesmo caminho.
            float ax = 0.0f;
            float ay = 0.0f;
            if (t < kAcerto) {
                std::tie(ax, ay) = andando(t);
            } else {
                const float volta = Fase(t, kAcerto, kChegou);
                std::tie(ax, ay) = andando(kAcerto - volta * (kAcerto - kTirou));
            }

            // O tiro que acertaria: desce ate o aluno e some no acerto.
            if (t < kAcerto) {
                const auto [hx, hy] = andando(kAcerto);
                const float y = hy - (kAcerto - t) * 0.5f;
                if (y > 0.2f) q.pontos.push_back({Marca::TiroDoProfessor, hx, y});
            }
            // Os tiros que chegam perto do snapshot, e o reboot apaga.
            const float reboot = Fase(t, kChegou, kChegou + 0.3f);
            for (const auto& [dx, dy] : {std::pair<float, float>{0.09f, -0.05f}, {-0.08f, -0.07f}}) {
                const float raio = std::hypot(dx, dy);
                if (reboot * 0.13f >= raio) continue;
                const float y = sy + dy + std::max(0.0f, t - 0.8f) * 0.04f;
                if (t > 0.8f) q.pontos.push_back({Marca::TiroDoProfessor, sx + dx, y});
            }
            if (reboot > 0.0f && reboot < 1.0f) Circulo(q, Marca::Efeito, sx, sy, 0.13f * reboot, 16);

            // A janela da VM, com o aluno em contorno dentro, enquanto o snapshot existe. Restaurando,
            // a barra de titulo enche, como a de progresso, e o titulo diz quanto - como na batalha.
            if (t >= kTirou && t < kChegou) {
                const float w = 0.075f;
                const float topo = sy - 0.09f;
                const float baixo = sy + 0.06f;
                Tracar(q, Marca::Efeito, sx - w, topo, sx + w, topo);
                Tracar(q, Marca::Efeito, sx + w, topo, sx + w, baixo);
                Tracar(q, Marca::Efeito, sx + w, baixo, sx - w, baixo);
                Tracar(q, Marca::Efeito, sx - w, baixo, sx - w, topo);
                Tracar(q, Marca::Efeito, sx - w, topo + 0.025f, sx + w, topo + 0.025f);
                q.pontos.push_back({Marca::Apagado, sx, sy});
                if (t >= kAcerto) {
                    const float p = Fase(t, kAcerto, kChegou);
                    for (int k = 1; k <= 3; ++k) {
                        const float y = topo + 0.00625f * static_cast<float>(k);
                        Tracar(q, Marca::Efeito, sx - w, y, sx - w + 2.0f * w * p, y);
                    }
                    q.rotulos.push_back({"restaurando... " + std::to_string(static_cast<int>(p * 100.0f)) + "%", sx, topo - 0.04f});
                } else {
                    q.rotulos.push_back({"snapshot 1", sx, topo - 0.04f});
                }
            } else if (t >= kChegou && t < kChegou + 0.8f) {
                q.rotulos.push_back({"restaurado", sx, sy - 0.14f});
            }
            q.pontos.push_back({Marca::Aluno, ax, ay});

            return q;
        }

        Quadro PreviaDoSwap(const float t) {
            Quadro q;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, 0.5f, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.78f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            constexpr float kDiscoY = 0.95f;
            Retangulo(q, Marca::Efeito, kX - 0.04f, kDiscoY - 0.025f, kX + 0.04f, kDiscoY + 0.025f);
            // O tiro raspa o aluno e encolhe ate o disco; 2 s depois, volta como Duvida no professor.
            constexpr float kRaspa = 0.85f;
            constexpr float kVolta = kRaspa + 1.2f;
            if (t < kRaspa) {
                q.pontos.push_back({Marca::TiroDoProfessor, kX + 0.06f, 0.3f + (kY + 0.08f - 0.3f) * t / kRaspa});
            } else if (t < kVolta) {
                const float u = Fase(t, kRaspa, kRaspa + 0.3f);
                if (u < 1.0f) Tracar(q, Marca::Efeito, kX + 0.06f, kY + 0.08f + (kDiscoY - kY - 0.08f) * u, kX, kDiscoY);
                q.rotulos.push_back({"swap 1", kX + 0.12f, kDiscoY});
            } else {
                const float u = Fase(t, kVolta, kVolta + 1.0f);
                if (u < 1.0f) q.pontos.push_back({Marca::Duvida, kX, kDiscoY - (kDiscoY - kProfY) * u});
            }
            return q;
        }

        Quadro PreviaDoChmod(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.78f;
            constexpr float kFecha = 1.1f;
            constexpr float kSobe = 1.4f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            const int passaram = Raspar(q, kX, kY, {{0.15f, -1.0f}, {0.45f, 1.0f}, {0.8f, -1.0f}, {kFecha, 1.0f}}, t);
            // Os tiros na frente do aluno: fechados, as Duvidas passam; abertos, elas os derrubam, um a um.
            const std::pair<float, float> kTiros[] = {{0.5f, 0.52f}, {0.5f, 0.38f}, {0.5f, 0.24f}, {0.24f, 0.42f}, {0.76f, 0.36f}};
            const bool aberto = t >= kFecha;
            float paraEm = 0.0f;
            for (int k = 0; k < 5; ++k) {
                const auto& [x, y] = kTiros[k];
                const float cai = kFecha + 0.45f + 0.35f * static_cast<float>(k);
                if (k < 3 && t >= cai) {
                    if (t < cai + 0.25f) Xis(q, Marca::Efeito, x, y, 0.016f);
                    continue;
                }
                NoCampo(q, Marca::TiroDoProfessor, x, y);
                if (k < 3 && aberto) paraEm = std::max(paraEm, y);
                if (!aberto) continue;
                Retangulo(q, Marca::Efeito, x - 0.03f, y - 0.03f * kAspecto, x + 0.03f, y + 0.03f * kAspecto);
            }
            for (int n = 0; n < 12; ++n) {
                const float y = kY - 0.07f - kSobe * (t - 0.3f * static_cast<float>(n));
                if (y > kY - 0.07f || y < std::max(0.14f, paraEm + 0.03f)) continue;
                q.pontos.push_back({Marca::Duvida, kX, y});
            }
            if (aberto && t < kFecha + 1.4f) q.rotulos.push_back({"rwxrwxrwx", 0.76f, 0.5f});
            Contar(q, kX, kY, passaram, Chmod::kRaspoes);
            return q;
        }

        Quadro PreviaDoKill9(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.82f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            constexpr float kMata = 1.2f;
            // O mais perto passa do lado; o que vem nele e o outro.
            NoCampo(q, Marca::TiroDoProfessor, kX - 0.12f, 0.42f + 0.22f * t);
            const float vemX = kX + 0.14f - 0.09f * std::min(t, kMata);
            const float vemY = 0.22f + 0.33f * std::min(t, kMata);
            if (t < kMata) {
                NoCampo(q, Marca::TiroDoProfessor, vemX, vemY);
                RetaTracejada(q, Marca::Apagado, vemX, vemY, kX, kY, 0.025f);
                Circulo(q, Marca::Efeito, vemX, vemY, 0.04f + 0.04f * (1.0f - t / kMata), 12);
            } else if (t < kMata + 0.9f) {
                // O sinal que sai do aluno, e o X de quem o recebeu.
                if (t < kMata + 0.2f) Tracar(q, Marca::Efeito, kX, kY - 0.05f, vemX, vemY);
                Xis(q, Marca::Efeito, vemX, vemY, 0.03f);
                q.rotulos.push_back({"kill -9", vemX + 0.06f, vemY - 0.08f});
            }
            return q;
        }

        Quadro PreviaDoRoundRobin(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            q.pontos.push_back({Marca::Aluno, 0.5f, 0.86f});
            constexpr float kLiga = 0.8f;
            // Oito tiros descendo; no rodizio, so os do grupo da vez andam.
            const float quantum = 0.4f;
            const int daVez = t < kLiga ? -1 : static_cast<int>((t - kLiga) / quantum) % RoundRobin::kGrupos;
            for (int k = 0; k < 8; ++k) {
                const int grupo = k % RoundRobin::kGrupos;
                float andou;
                if (t < kLiga) {
                    andou = t;
                } else {
                    // Andou ate o rodizio, e depois so nas vezes dele.
                    const float desde = t - kLiga;
                    const int voltas = static_cast<int>(desde / (quantum * RoundRobin::kGrupos));
                    const float resto = desde - static_cast<float>(voltas) * quantum * RoundRobin::kGrupos;
                    const float naVez = std::clamp(resto - quantum * static_cast<float>(grupo), 0.0f, quantum);
                    andou = kLiga + static_cast<float>(voltas) * quantum + naVez;
                }
                const float x = 0.12f + 0.1f * static_cast<float>(k);
                const float y = 0.25f + 0.12f * andou;
                q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                if (daVez < 0) continue;
                if (grupo == daVez) {
                    Circulo(q, Marca::Efeito, x, y, 0.03f, 10);
                    continue;
                }
                // Parado, o arco da fatia dele no relogio.
                constexpr int kPedacos = 3;
                const float fatia = Math::TwoPi / static_cast<float>(RoundRobin::kGrupos);
                for (int p = 0; p < kPedacos; ++p) {
                    const float a0 = fatia * (static_cast<float>(grupo) + static_cast<float>(p) / kPedacos) - Math::Pi / 2.0f;
                    const float a1 = fatia * (static_cast<float>(grupo) + static_cast<float>(p + 1) / kPedacos) - Math::Pi / 2.0f;
                    Tracar(q, Marca::Apagado, x + 0.03f * std::cos(a0), y + 0.03f * kAspecto * std::sin(a0),
                           x + 0.03f * std::cos(a1), y + 0.03f * kAspecto * std::sin(a1));
                }
            }
            if (daVez >= 0) q.rotulos.push_back({"grupo " + std::to_string(daVez + 1), 0.78f, 0.8f});
            return q;
        }

        Quadro PreviaDoOvercommit(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.7f;
            constexpr float kGasta = 0.8f;
            constexpr float kPaga = 2.5f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // O OOM killer leva os mais perto; aqui ha menos tiros que na luta, e ele leva menos.
            ForaDaOnda(q, CampoCheio(), kX, kY, t < kGasta ? 0.0f : 0.3f);
            if (t >= kGasta && t < kGasta + 0.7f) q.rotulos.push_back({"oom-killer", kX + 0.26f, kY});
            // O bolso vazio, e a divida embaixo dele.
            for (int k = 0; k < 3; ++k) {
                const float x = kX - 0.08f + 0.08f * static_cast<float>(k);
                Retangulo(q, Marca::Efeito, x - 0.035f, kY + 0.09f, x + 0.035f, kY + 0.19f);
            }
            if (t >= kGasta && t < kPaga) {
                Tracejado(q, Marca::TiroDoProfessor, kX - 0.195f, kY + 0.09f, kX - 0.125f, kY + 0.19f, 0.014f);
                q.rotulos.push_back({"-" + std::to_string(Overcommit::kDivida), kX - 0.16f, kY + 0.14f});
            }
            // A proxima que chega paga.
            if (t >= kGasta + 0.7f && t < kPaga) {
                const float u = Fase(t, kGasta + 0.7f, kPaga);
                q.pontos.push_back({Marca::Estrela, 0.5f, 0.17f + (kY - 0.17f) * u});
            }
            if (t >= kPaga) q.rotulos.push_back({"pago", kX - 0.16f, kY + 0.14f});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoSleep(const float t) {
            Quadro q;
            constexpr float kY = 0.80f;
            constexpr float kDorme = 0.24f;
            constexpr float kAcorda = 1.5f;
            constexpr float kPara = 2.6f;
            constexpr float kCorre = 0.52f;
            constexpr float kBarra = 0.1f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            const auto lugar = [](const float quando) { return kDorme + kCorre * Fase(quando, kAcorda, kPara); };
            const float x = lugar(t);
            // Dormindo, os segundos se guardam na barra embaixo do aluno; acordado, ele os gasta correndo.
            const float guardado = t < kAcorda ? t / kAcorda : 1.0f - Fase(t, kAcorda, kPara);
            Tracar(q, Marca::Apagado, x - 0.5f * kBarra, kY + 0.12f, x + 0.5f * kBarra, kY + 0.12f);
            if (guardado > 0.0f) Tracar(q, Marca::Efeito, x - 0.5f * kBarra, kY + 0.11f, x + (guardado - 0.5f) * kBarra, kY + 0.11f);
            if (t < kAcorda) {
                q.rotulos.push_back({"zzz", x + 0.09f, kY - 0.1f - 0.03f * std::fmod(t, 0.75f)});
            } else {
                for (int k = 1; k <= 2 && t < kPara; ++k) q.pontos.push_back({Marca::Apagado, lugar(t - 0.09f * static_cast<float>(k)), kY});
                // Em dobro, enquanto dura.
                for (int n = 0; n < 8; ++n) {
                    const float sai = kAcorda + 0.14f * static_cast<float>(n);
                    const float y = kY - 0.1f - 0.75f * (t - sai);
                    if (t < sai || sai >= kPara || y < 0.18f) continue;
                    for (const float dx : {-0.02f, 0.02f}) NoCampo(q, Marca::Duvida, lugar(sai) + dx, y);
                }
                if (t < kAcorda + 0.7f) q.rotulos.push_back({"wake()", x, kY - 0.15f});
            }
            Focar(q, x, kY, t < kAcorda);
            return q;
        }
    }
}
