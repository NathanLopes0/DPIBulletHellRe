//
// As previas dos poderes da INF 451 (o Goulart): o snapshot. As regras deles estao em
// Poderes/INF451.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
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

            q.legenda = t < kTirou             ? "5 s sem levar tiro: a VM tira um snapshot"
                        : t < kAcerto          ? "o snapshot fica onde você estava"
                        : t < kChegou          ? "o acerto é desfeito: de volta, sem perder nota"
                        : t < kChegou + 0.8f   ? "reboot: os tiros em volta somem"
                                               : "outro snapshot em 8 s";
            return q;
        }
    }
}
