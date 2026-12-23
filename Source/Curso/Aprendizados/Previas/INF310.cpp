//
// As previas dos poderes da INF 310, o Vitor: o fork(), o RPC, o balanceamento de carga, a condicao de
// corrida e o semaforo. As regras deles estao em Poderes/INF310.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "../../../Motor/Math.h"
#include "../Poderes/INF310.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {

        Quadro PreviaDoFork(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.84f;
            constexpr float kNasce = 0.6f;
            constexpr float kSai = 2.8f;
            // O aluno anda de um lado para o outro; o filho faz o mesmo caminho meio segundo atras.
            const auto x = [](const float s) { return 0.5f + 0.25f * std::sin(std::max(0.0f, s) * 1.8f); };
            const float alunoX = x(t);
            q.pontos.push_back({Marca::Aluno, alunoX, kY});
            NoCampo(q, Marca::Duvida, alunoX, kY - 0.1f - 0.6f * std::fmod(t, 0.8f));
            if (t >= kNasce && t < kSai) {
                const float filhoX = x(t - 0.5f);
                q.pontos.push_back({Marca::Apagado, filhoX, kY});
                NoCampo(q, Marca::Duvida, filhoX, kY - 0.1f - 0.6f * std::fmod(t - kNasce, 0.8f));
                // O traco fino do pai ao filho.
                Tracar(q, Marca::Efeito, alunoX, kY + 0.05f, filhoX, kY + 0.05f);
                q.rotulos.push_back({"pid 2", filhoX, kY - 0.09f});
            }
            if (t >= kSai) q.rotulos.push_back({"exit(0)", x(t - 0.5f), kY - 0.09f});
            q.legenda = t < kNasce ? "a cada 10 s, fork()"
                        : t < kSai ? "o filho repete o seu caminho e atira junto"
                                   : "depois de 6 s, exit(0)";
            return q;
        }

        Quadro PreviaDoRpc(const float t) {
            Quadro q;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, 0.5f, kProfY});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.86f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            constexpr float kChama = 1.0f;
            constexpr float kPerto = kProfY + 0.24f;
            // As comuns sobem do aluno; a remota some e aparece perto do professor, ja voando para ele.
            NoCampo(q, Marca::Duvida, kX - 0.08f, kY - 0.1f - 0.6f * std::fmod(t, 0.9f));
            if (t < kChama) {
                q.pontos.push_back({Marca::Duvida, kX, kY - 0.1f - 0.08f * Fase(t, 0.6f, kChama)});
            } else {
                const float u = Fase(t, kChama, kChama + 0.6f);
                if (u < 1.0f) q.pontos.push_back({Marca::Duvida, kX, kPerto - (kPerto - kProfY - 0.06f) * u});
                if (t < kChama + Rpc::kRede * 2.0f) {
                    // A rede: o tracejado de onde ela sumiu ate onde apareceu.
                    for (float y = kY - 0.16f; y > kPerto + 0.04f; y -= 0.06f) Tracar(q, Marca::Efeito, kX, y, kX, y - 0.03f);
                    q.rotulos.push_back({"rpc()", kX + 0.1f, kY - 0.14f});
                    q.rotulos.push_back({"200 OK", kX + 0.12f, kPerto});
                }
            }
            q.legenda = t < kChama ? "uma Dúvida em cada seis é remota" : "ela aparece perto do professor";
            return q;
        }

        Quadro PreviaDoBalanceamento(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.82f;
            constexpr float kMigra = 1.6f;
            // O no da esquerda carrega de tiros; o da direita fica leve.
            for (int k = 0; k < 5; ++k) {
                const float x = 0.12f + 0.06f * static_cast<float>(k);
                const float y = 0.5f + 0.06f * static_cast<float>(k % 3) + 0.08f * t;
                NoCampo(q, Marca::TiroDoProfessor, x, y);
            }
            NoCampo(q, Marca::TiroDoProfessor, 0.8f, 0.55f + 0.08f * t);
            // As barras de carga embaixo.
            Retangulo(q, Marca::Efeito, 0.06f, 0.95f, 0.06f + 0.3f, 0.97f);
            Retangulo(q, Marca::Efeito, 0.64f, 0.95f, 0.64f + 0.06f, 0.97f);
            const float x = t < kMigra ? 0.3f : 0.7f;
            if (t >= kMigra) {
                Seta(q, Marca::Efeito, 0.34f, kY, 0.66f, kY);
                q.pontos.push_back({Marca::Apagado, 0.3f, kY});
                q.rotulos.push_back({"migrate", 0.5f, kY - 0.07f});
            } else {
                q.rotulos.push_back({"nó 0: 5", 0.17f, 0.9f});
                q.rotulos.push_back({"nó 1: 1", 0.8f, 0.9f});
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kMigra ? "o seu lado do campo carrega de tiros" : "o balanceador migra você para o outro";
            return q;
        }

        Quadro PreviaDaCorrida(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            constexpr float kCorre = 1.0f;
            constexpr float kEncontra = 1.6f;
            // Quatro tiros chegam perto; em pares, correm para o meio de cada par e se destroem.
            struct Par {
                float ax, ay, bx, by;
            };
            const Par pares[2]{{0.32f, 0.6f, 0.42f, 0.7f}, {0.6f, 0.62f, 0.7f, 0.72f}};
            const float desce = 0.06f * Fase(t, 0.0f, kCorre);
            for (const Par& p : pares) {
                const float mx = (p.ax + p.bx) / 2.0f;
                const float my = (p.ay + p.by) / 2.0f + desce;
                if (t < kEncontra) {
                    const float u = Fase(t, kCorre, kEncontra);
                    const float ax = p.ax + (mx - p.ax) * u;
                    const float ay = p.ay + desce + (my - p.ay - desce) * u;
                    const float bx = p.bx + (mx - p.bx) * u;
                    const float by = p.by + desce + (my - p.by - desce) * u;
                    q.pontos.push_back({Marca::TiroDoProfessor, ax, ay});
                    q.pontos.push_back({Marca::TiroDoProfessor, bx, by});
                    if (t >= kCorre) {
                        Seta(q, Marca::Efeito, ax, ay, mx, my);
                        Seta(q, Marca::Efeito, bx, by, mx, my);
                    }
                } else {
                    Xis(q, Marca::Efeito, mx, my, 0.025f);
                }
            }
            if (t >= kEncontra) q.rotulos.push_back({"race", kX, 0.5f});
            q.legenda = t < kCorre      ? "a cada 6 s, os quatro tiros mais perto"
                        : t < kEncontra ? "correm em pares para o mesmo lugar"
                                        : "e se destroem";
            return q;
        }

        Quadro PreviaDoSemaforo(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.86f;
            constexpr float kPorta = 0.6f;
            constexpr float kFecha = 0.5f;
            constexpr float kAbre = 2.6f;
            q.pontos.push_back({Marca::Aluno, 0.5f, kY});
            const bool fechada = t >= kFecha && t < kAbre;
            if (fechada) {
                // A faixa da secao critica, de parede a parede.
                Retangulo(q, Marca::Efeito, 0.02f, kPorta - 0.012f, 0.98f, kPorta + 0.012f);
                q.rotulos.push_back({"P(s)", 0.1f, kPorta - 0.05f});
            }
            // Tres tiros descem; com a porta fechada, fazem fila e passam um de cada vez.
            for (int k = 0; k < 3; ++k) {
                const float x = 0.35f + 0.15f * static_cast<float>(k);
                // Passa um a cada 0,7 s; o terceiro ainda espera no V(s).
                const float passa = kFecha + Semaforo::kVez * static_cast<float>(k + 1);
                float y = 0.25f + 0.5f * t;
                if (fechada && y > kPorta && t < passa) y = kPorta;
                if (t >= passa && k < 2) y = kPorta + 0.5f * (t - passa);
                if (k == 2 && t >= kAbre) {
                    Xis(q, Marca::Apagado, x, kPorta, 0.02f);
                    continue;
                }
                NoCampo(q, Marca::TiroDoProfessor, x, std::min(y, 0.99f));
            }
            if (t >= kAbre) q.rotulos.push_back({"V(s)", 0.1f, kPorta - 0.05f});
            q.legenda = t < kFecha ? "a cada 15 s, P(s)"
                        : fechada  ? "os tiros fazem fila e passam um de cada vez"
                                   : "no V(s), quem esperava morre de inanição";
            return q;
        }
    }
}
