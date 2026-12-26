//
// As previas dos poderes da INF 310, o Vitor: o fork(), o RPC, o deadlock, a condicao de corrida e o
// semaforo. As regras deles estao em Poderes/INF310.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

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
            return q;
        }

        Quadro PreviaDoDeadlock(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.74f;
            constexpr float kFecha = 1.3f;
            constexpr float kMorre = 2.6f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            const int passaram = Raspar(q, kX, kY, {{0.15f, -1.0f}, {0.4f, 1.0f}, {0.65f, 1.0f}, {0.9f, -1.0f}, {1.2f, 1.0f}}, t);
            // Os tiros descem, travam e morrem juntos.
            const float desce = 0.12f * (std::min(t, kFecha) - kFecha);
            std::vector<Vector2> onde;
            for (const auto& [x, y] : {std::pair<float, float>{0.26f, 0.50f}, {0.38f, 0.34f}, {0.60f, 0.32f}, {0.76f, 0.46f}, {0.52f, 0.52f}}) {
                onde.emplace_back(x, y + desce);
            }
            const std::vector<std::size_t> ciclo = Deadlock::Ciclo(onde);
            for (std::size_t k = 0; k < ciclo.size(); ++k) {
                const Vector2& de = onde[ciclo[k]];
                if (t >= kMorre) {
                    if (t < kMorre + 0.3f) Xis(q, Marca::Efeito, de.x, de.y, 0.016f);
                    continue;
                }
                NoCampo(q, Marca::TiroDoProfessor, de.x, de.y);
                if (t < kFecha) continue;
                const Vector2& ate = onde[ciclo[(k + 1) % ciclo.size()]];
                Seta(q, Marca::Efeito, de.x + 0.2f * (ate.x - de.x), de.y + 0.2f * (ate.y - de.y), de.x + 0.8f * (ate.x - de.x),
                     de.y + 0.8f * (ate.y - de.y));
            }
            Contar(q, kX, kY, passaram, Deadlock::kRaspoes);
            return q;
        }

        Quadro PreviaDaCorrida(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            q.pontos.push_back({Marca::Aluno, 0.5f, 0.86f});
            // Dois pares: cada um vem de um lado, e os dois chegam ao mesmo lugar na mesma hora.
            struct Par {
                float quando, x, y;
            };
            constexpr Par kPares[2]{{1.2f, 0.4f, 0.6f}, {2.2f, 0.62f, 0.68f}};
            constexpr float kVx = 0.22f;
            constexpr float kVy = 0.28f;
            constexpr float kVida = 0.8f;
            bool chocou = false;
            for (const Par& p : kPares) {
                const float falta = p.quando - t;
                if (falta > 0.0f) {
                    for (const float lado : {-1.0f, 1.0f}) {
                        const float x = p.x + lado * kVx * falta;
                        const float y = p.y - kVy * falta;
                        if (y < 0.16f) continue;
                        NoCampo(q, Marca::TiroDoProfessor, x, y);
                        if (falta < 0.45f) Seta(q, Marca::Efeito, x, y, p.x, p.y);
                    }
                } else if (falta > -kVida) {
                    chocou = true;
                    Xis(q, Marca::Efeito, p.x, p.y, 0.025f);
                    Circulo(q, Marca::Efeito, p.x, p.y, 0.03f + 0.08f * (-falta / kVida), 14);
                    q.rotulos.push_back({"race", p.x, p.y - 0.09f});
                }
            }
            // O que vem sozinho segue.
            NoCampo(q, Marca::TiroDoProfessor, 0.86f, 0.3f + 0.15f * t);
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
            return q;
        }

        Quadro PreviaDoProdutor(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.72f;
            constexpr float kCheio = 1.6f;
            constexpr float kAbre = 2.5f;
            q.pontos.push_back({Marca::Professor, 0.62f, 0.14f});
            // O buffer, ao lado do professor, e a esteira ate ele.
            constexpr float kVx = 0.3f;
            constexpr float kVy = 0.14f;
            Retangulo(q, Marca::Efeito, kVx - 0.04f, kVy - 0.056f, kVx + 0.04f, kVy + 0.056f);
            const bool cheio = t >= kCheio;
            const float passo = cheio ? 0.08f : 0.3f;
            for (int k = 0; k < 4; ++k) {
                const float x = 0.57f - std::fmod(0.06f * static_cast<float>(k) + passo * t, 0.22f);
                Tracar(q, cheio ? Marca::Apagado : Marca::Efeito, x, kVy, x - 0.02f, kVy);
            }
            int noBolso = 0;
            if (!cheio) {
                // Vazio: uma atras da outra.
                for (const float sai : {0.1f, 0.6f, 1.1f}) {
                    const float u = Fase(t, sai, sai + 0.45f);
                    if (t >= sai && u < 1.0f) q.pontos.push_back({Marca::Estrela, kVx + (kX - kVx) * u, kVy + (kY - kVy) * u});
                    if (u >= 1.0f) ++noBolso;
                }
            } else {
                // Cheio: a que ficou pronta espera a vaga.
                noBolso = t < kAbre ? 3 : 2;
                const float u = Fase(t, kAbre, kAbre + 0.5f);
                if (u < 1.0f) q.pontos.push_back({Marca::Estrela, kVx + (kX - kVx) * u, kVy + (kY - kVy) * u});
                else noBolso = 3;
                if (t >= kAbre && t < kAbre + 0.45f) Onda(q, 0.62f, 0.14f, 0.3f * Fase(t, kAbre, kAbre + 0.3f));
                q.rotulos.push_back({t < kAbre ? "wait()" : "signal()", kVx, kVy + 0.12f});
            }
            for (int k = 0; k < 3; ++k) {
                const float x = kX - 0.08f + 0.08f * static_cast<float>(k);
                Retangulo(q, Marca::Efeito, x - 0.035f, kY + 0.09f, x + 0.035f, kY + 0.19f);
                if (k < noBolso) q.pontos.push_back({Marca::Estrela, x, kY + 0.14f});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoMutex(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.76f;
            constexpr float kSegura = 0.3f;
            constexpr float kTranca = 1.0f;
            constexpr float kBate = 2.0f;
            constexpr float kRaio = 0.075f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            const bool trancado = t >= kTranca && t < kBate;
            // O cadeado em cima do aluno: o arco levantado, aberto; trancado, encaixado no corpo.
            constexpr float kCx = kX;
            constexpr float kCy = kY - 0.2f;
            constexpr float kMeia = 0.024f;
            const Marca cor = trancado ? Marca::Efeito : Marca::Apagado;
            Retangulo(q, cor, kCx - kMeia, kCy, kCx + kMeia, kCy + 0.05f);
            Tracar(q, cor, kCx, kCy + 0.018f, kCx, kCy + 0.034f);
            const float sobe = trancado ? 0.0f : 0.018f;
            constexpr float kArco = 0.016f;
            constexpr int kLados = 6;
            for (int k = 0; k < kLados; ++k) {
                const float a0 = Math::Pi * static_cast<float>(k) / static_cast<float>(kLados);
                const float a1 = Math::Pi * static_cast<float>(k + 1) / static_cast<float>(kLados);
                Tracar(q, cor, kCx + kArco * std::cos(a0), kCy - 0.016f - sobe - kArco * kAspecto * std::sin(a0),
                       kCx + kArco * std::cos(a1), kCy - 0.016f - sobe - kArco * kAspecto * std::sin(a1));
            }
            Tracar(q, cor, kCx - kArco, kCy - 0.016f - sobe, kCx - kArco, kCy);
            Tracar(q, cor, kCx + kArco, kCy - 0.016f - sobe, kCx + kArco, trancado ? kCy : kCy - sobe);
            if (trancado) Onda(q, kX, kY, kRaio, Marca::Efeito);
            // O tiro que ia acertar para no cadeado.
            const float falta = kBate - t;
            if (falta > 0.0f) NoCampo(q, Marca::TiroDoProfessor, kX - 0.05f - 0.12f * falta, kY - 0.08f - 0.24f * falta);
            else if (falta > -0.4f) Xis(q, Marca::Efeito, kX - 0.05f, kY - 0.08f, 0.02f);
            if (trancado) q.rotulos.push_back({"lock()", kX + 0.15f, kCy + 0.02f});
            else if (t >= kBate && t < kBate + 0.8f) q.rotulos.push_back({"unlock()", kX + 0.16f, kCy + 0.02f});
            Focar(q, kX, kY, t >= kSegura && t < 3.0f);
            return q;
        }
    }
}
