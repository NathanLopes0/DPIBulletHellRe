//
// As previas dos poderes da INF 420 (o Julio): os agentes, a retropropagacao, o neuronio, os
// guardrails e a alucinacao. As regras deles estao em Poderes/INF420.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>

#include "../../../Motor/Math.h"
#include "../Poderes/INF420.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        Quadro PreviaDosAgentes(const float t) {
            Quadro q;
            constexpr float kProfX = 0.64f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.44f;
            constexpr float kAlunoY = 0.82f;
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});

            // A vez dos agentes, apertada no ciclo: nascem, voam com ele, atiram e somem.
            constexpr float kNascem = 0.35f;
            constexpr float kSomem = 2.85f;
            constexpr float kEntreTiros = 0.36f;
            constexpr float kVoo = 0.5f;
            // O da direita defende: mira no derrubavel que desce para o aluno.
            const float caiY = 0.3f + 0.1f * std::fmod(t, 1.8f);
            constexpr float kCaiX = 0.84f;
            q.pontos.push_back({Marca::TiroDoProfessor, kCaiX, caiY});
            const auto alvoX = [&](const int k) { return k == Agentes::kDefensor ? kCaiX : kProfX; };
            const auto alvoY = [&](const int k) { return k == Agentes::kDefensor ? caiY : kProfY + 0.04f; };
            const float vida = t - kNascem;
            const float tamanho = Agentes::Tamanho(vida, kSomem - kNascem);
            for (int k = 0; k < Agentes::kQuantos; ++k) {
                const float lado = (k == 0) ? -1.0f : 1.0f;
                const float ax = kAlunoX + lado * 0.13f + 0.008f * std::sin(t * 2.1f + static_cast<float>(k) * 3.1f);
                const float ay = kAlunoY - 0.05f + 0.012f * std::sin(t * 3.3f + static_cast<float>(k) * 3.1f);
                if (vida >= 0.0f && t < kSomem) {
                    // O agente: o losango do token, crescendo ao nascer e encolhendo ao sair, e o fio
                    // fino ate o professor.
                    Circulo(q, Marca::Efeito, ax, ay, 0.03f * tamanho, 8);
                    q.pontos.push_back({Marca::Efeito, ax, ay});
                    Tracar(q, Marca::Apagado, ax, ay, alvoX(k), alvoY(k));
                    // Pensa (...) e atira.
                    const float desde = std::fmod(vida + 0.13f * static_cast<float>(k), kEntreTiros);
                    const int pontos = std::clamp(static_cast<int>(desde / kEntreTiros * 4.0f), 0, 3);
                    if (pontos > 0) q.rotulos.push_back({std::string(static_cast<size_t>(pontos), '.'), ax, ay - 0.07f});
                }
                // As Duvidas de cada um, voando ate o alvo dele.
                for (int n = 0; n < 8; ++n) {
                    const float sai = kNascem + kEntreTiros * static_cast<float>(n + 1) - 0.13f * static_cast<float>(k);
                    if (sai >= kSomem || t < sai) continue;
                    const float u = (t - sai) / kVoo;
                    if (u >= 1.0f) continue;
                    q.pontos.push_back({Marca::Duvida, ax + (alvoX(k) - ax) * u, ay + (alvoY(k) - ay) * u});
                }
            }
            return q;
        }

        Quadro PreviaDaRetropropagacao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.66f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.38f;
            constexpr float kAlunoY = 0.8f;

            // O tiro do professor desce ate o aluno, e acerta.
            constexpr float kAcerto = 0.85f;
            const float vindo = Fase(t, 0.15f, kAcerto);
            if (vindo > 0.0f && t < kAcerto) {
                q.pontos.push_back({Marca::TiroDoProfessor, kProfX + (kAlunoX - kProfX) * vindo,
                                    kProfY + 0.06f + (kAlunoY - 0.05f - kProfY - 0.06f) * vindo});
            }

            // O erro volta pelo fio tracejado, que corre para o professor e some (os 0,6 s, esticados).
            const float idade = t - kAcerto;
            const float x0 = kAlunoX;
            const float y0 = kAlunoY - 0.05f;
            const float dx = kProfX - x0;
            const float dy = kProfY + 0.05f - y0;
            constexpr float kFio = 1.2f;
            if (idade >= 0.0f && idade < 0.25f) Circulo(q, Marca::TiroDoProfessor, kAlunoX, kAlunoY, 0.05f + 0.1f * idade, 10);
            if (idade >= 0.0f && idade < kFio) {
                const Marca cor = idade < kFio * 0.65f ? Marca::Efeito : Marca::Apagado;
                constexpr float kTraco = 0.05f;
                constexpr float kVao = 0.035f;
                const float comprimento = std::hypot(dx, dy);
                const float correu = std::fmod(idade * 0.12f, kTraco + kVao);
                for (float s = correu - kTraco; s < comprimento; s += kTraco + kVao) {
                    const float a = std::max(0.0f, s) / comprimento;
                    const float b = std::min(comprimento, s + kTraco) / comprimento;
                    if (b > a) Tracar(q, cor, x0 + dx * a, y0 + dy * a, x0 + dx * b, y0 + dy * b);
                }
                if (idade < 0.8f) q.rotulos.push_back({"backward()", kAlunoX - 0.12f, kAlunoY - 0.17f});
            }
            // As tres Duvidas sobem pelo fio, uma depois da outra, e o professor sente cada uma.
            constexpr float kEntre = 0.18f;
            constexpr float kSubida = 0.55f;
            for (int n = 0; n < Retropropagacao::kDuvidas; ++n) {
                const float u = (idade - kEntre * static_cast<float>(n)) / kSubida;
                if (u >= 0.0f && u < 1.0f) q.pontos.push_back({Marca::Duvida, x0 + dx * u, y0 + dy * u});
                const float chegou = idade - kEntre * static_cast<float>(n) - kSubida;
                if (chegou >= 0.0f && chegou < 0.2f) Circulo(q, Marca::Efeito, kProfX, kProfY, 0.05f + 0.15f * chegou, 10);
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            return q;
        }

        Quadro PreviaDoNeuronio(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.74f;
            constexpr float kDispara = 1.5f;
            constexpr float kPulso = 0.45f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kX, kProfY});
            const std::vector<Rente> kTiros = {{0.25f, -1.0f}, {0.8f, 1.0f}, {kDispara, -1.0f}};
            constexpr int kPesos[] = {2, 3, 3};
            const int passaram = Raspar(q, kX, kY, kTiros, t);
            int soma = 0;
            for (int k = 0; k < passaram; ++k) {
                soma += kPesos[k];
                // O dendrito de cada raspao, com um traco por ponto de peso.
                const auto i = static_cast<std::size_t>(k);
                const float desde = t - kTiros[i].quando;
                if (desde > 0.45f) continue;
                for (int p = 0; p < kPesos[k]; ++p) {
                    const float y = kY + 0.018f * (static_cast<float>(p) - 0.5f * static_cast<float>(kPesos[k] - 1));
                    Tracar(q, Marca::Efeito, kX + kTiros[i].lado * 0.09f, y, kX + kTiros[i].lado * 0.15f, y);
                }
            }
            q.rotulos.push_back({std::to_string(soma) + "/" + std::to_string(Neuronio::kLimiar), kX, kY + 0.16f});
            if (passaram > 0 && t < kDispara) {
                q.rotulos.push_back({"+" + std::to_string(kPesos[passaram - 1]), kX + 0.2f * kTiros[static_cast<std::size_t>(passaram - 1)].lado, kY});
            }
            // O disparo: o axonio ondulado, com o pulso correndo ate o professor.
            if (t >= kDispara) {
                const float corre = Fase(t, kDispara, kDispara + kPulso);
                constexpr int kTrechos = 20;
                const auto ponto = [&](const float u) {
                    return Vector2(kX + 0.03f * std::sin(2.0f * Math::TwoPi * u) * std::sin(Math::Pi * u), kY - 0.08f + (kProfY + 0.05f - kY + 0.08f) * u);
                };
                for (int k = 0; k < kTrechos; ++k) {
                    const float u = static_cast<float>(k) / kTrechos;
                    if (u > corre) break;
                    const Vector2 a = ponto(u);
                    const Vector2 b = ponto(u + 1.0f / kTrechos);
                    Tracar(q, corre - u < 0.2f && corre < 1.0f ? Marca::Duvida : Marca::Efeito, a.x, a.y, b.x, b.y);
                }
                if (corre >= 1.0f && t < kDispara + kPulso + 0.5f) {
                    Circulo(q, Marca::Efeito, kX, kProfY, 0.05f + 0.1f * (t - kDispara - kPulso), 14);
                }
            }
            return q;
        }

        Quadro PreviaDosGuardrails(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.14f});
            constexpr float kAlunoX = 0.5f;
            constexpr float kAlunoY = 0.78f;
            constexpr float kRaio = 0.12f;
            constexpr float kSobe = 0.25f;
            // Os tres tiros chegam na grade nestes tempos, cada um de um lado.
            constexpr float kChegam[Guardrails::kBarreiras] = {0.8f, 1.35f, 1.9f};
            constexpr float kDe[Guardrails::kBarreiras] = {-0.75f, 0.0f, 0.75f};   // o angulo, do alto
            constexpr float kCai = 0.3f;

            int barrados = 0;
            for (int k = 0; k < Guardrails::kBarreiras; ++k) {
                const float a = kDe[k] - Math::Pi / 2.0f;
                const float dx = std::cos(a);
                const float dy = std::sin(a);
                const float bate = kRaio + 0.015f;
                const float falta = kChegam[k] - t;
                if (falta > 0.0f) {
                    // O tiro vindo: do alto, na direcao do aluno.
                    const float d = bate + falta * 0.6f;
                    const float x = kAlunoX + dx * d;
                    const float y = kAlunoY + dy * d;
                    if (y > 0.2f && x > 0.02f && x < 0.98f) q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                    continue;
                }
                ++barrados;
                // O trecho que barra acende, e sai o carimbo.
                if (-falta < 0.3f) {
                    const float a0 = a - 0.3f;
                    const float a1 = a + 0.3f;
                    Tracar(q, Marca::Aluno, kAlunoX + std::cos(a0) * kRaio, kAlunoY + std::sin(a0) * kRaio,
                           kAlunoX + std::cos(a1) * kRaio, kAlunoY + std::sin(a1) * kRaio);
                }
                if (-falta < 0.45f) q.rotulos.push_back({"bloqueado", kAlunoX + dx * 0.2f, kAlunoY + dy * 0.2f - 0.03f});
            }

            // A grade: sobe, e cai depois do terceiro.
            const float caiu = Fase(t, kChegam[Guardrails::kBarreiras - 1], kChegam[Guardrails::kBarreiras - 1] + kCai);
            const float altura = Fase(t, 0.1f, 0.1f + kSobe) * (1.0f - caiu);
            if (altura > 0.0f) {
                const float r = kRaio * (0.7f + 0.3f * altura);
                Circulo(q, Marca::Efeito, kAlunoX, kAlunoY, r, 20);
                Circulo(q, Marca::Efeito, kAlunoX, kAlunoY, r - 0.016f, 20);
                for (int p = 0; p < 10; ++p) {
                    const float a = Math::TwoPi * static_cast<float>(p) / 10.0f;
                    Tracar(q, Marca::Efeito, kAlunoX + std::cos(a) * (r - 0.024f), kAlunoY + std::sin(a) * (r - 0.024f),
                           kAlunoX + std::cos(a) * (r + 0.008f), kAlunoY + std::sin(a) * (r + 0.008f));
                }
                // O contador: tres contas na faixa, no alto da grade, como na luta; cada tiro barrado
                // apaga uma, que fica um traco cinza.
                for (int k = 0; k < Guardrails::kBarreiras; ++k) {
                    const float a = -Math::Pi / 2.0f + 0.35f * static_cast<float>(k - 1);
                    const float x = kAlunoX + std::cos(a) * (r - 0.008f);
                    const float y = kAlunoY + std::sin(a) * (r - 0.008f);
                    if (k < Guardrails::kBarreiras - barrados) {
                        q.pontos.push_back({Marca::Efeito, x, y});
                    } else {
                        Tracar(q, Marca::Apagado, x - 0.014f, y, x + 0.014f, y);
                    }
                }
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            return q;
        }

        Quadro PreviaDaAlucinacao(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAlunoX = 0.5f;
            constexpr float kAlunoY = 0.82f;
            // A alucinacao, apertada no ciclo.
            constexpr float kComeca = 0.45f;
            constexpr float kAcaba = 2.6f;
            if (t >= kComeca && t < kComeca + 0.6f) q.rotulos.push_back({"alucinação", kProfX, kProfY - 0.08f});

            // Seis tiros em leque; os que vao no aluno sao os falsos: um em cada tres.
            constexpr float kRapidez = 0.5f;
            for (int n = 0; n < 6; ++n) {
                const float sai = 0.15f + 0.3f * static_cast<float>(n);
                if (t < sai) continue;
                const bool falso = Alucinacao::Falso(n) && sai + 0.6f >= kComeca && sai < kAcaba;
                const float rumoX = falso ? (kAlunoX - kProfX) : (n % 3 == 1 ? -0.32f : 0.32f);
                const float rumoY = kAlunoY - kProfY;
                const float norma = std::hypot(rumoX, rumoY);
                const float d = (t - sai) * kRapidez;
                const float x = kProfX + rumoX / norma * d;
                const float y = kProfY + 0.05f + rumoY / norma * d;
                if (y > 0.98f || x < 0.02f || x > 0.98f) continue;
                if (!falso || t < kComeca) {
                    q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                    continue;
                }
                // O falso treme e se desdobra em duas copias fantasmas, com um '?'.
                const float desdobra = 0.03f * Alucinacao::Desdobrado((t - std::max(sai, kComeca)) / 0.6f);
                const float treme = 0.004f * std::sin(t * 60.0f + static_cast<float>(n));
                q.pontos.push_back({Marca::TiroDoProfessor, x + treme, y});
                q.pontos.push_back({Marca::Apagado, x - desdobra, y - 0.01f});
                q.pontos.push_back({Marca::Apagado, x + desdobra, y - 0.01f});
                q.rotulos.push_back({"?", x + 0.04f, y - 0.04f});
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            if (q.rotulos.size() > static_cast<size_t>(kRotulos)) q.rotulos.resize(static_cast<size_t>(kRotulos));
            return q;
        }

        Quadro PreviaDoReforco(const float t) {
            Quadro q;
            constexpr float kX = 0.42f;
            constexpr float kY = 0.76f;
            constexpr float kGasta = 0.8f;
            constexpr float kFecha = 1.8f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            const int recompensa = Reforco::Recompensa(static_cast<int>(CampoCheio().size()));
            const float raio = 0.0012f * Reforco::Onda(recompensa) * Fase(t, kGasta, kGasta + 0.3f);
            ForaDaOnda(q, CampoCheio(), kX, kY, raio);
            if (t >= kGasta && t < kGasta + 0.5f) Onda(q, kX, kY, raio);
            // A conta da proxima estrela, ao lado: cada tiro que havia a adianta.
            constexpr float kBx = 0.86f;
            constexpr float kPe = 0.86f;
            constexpr float kAlto = 0.36f;
            Retangulo(q, Marca::Efeito, kBx - 0.025f, kPe - kAlto, kBx + 0.025f, kPe);
            const float conta = t < kGasta ? 0.2f : t < kFecha ? 0.2f + 0.8f * Fase(t, kGasta + 0.2f, kFecha) : 0.0f;
            for (float y = 0.0f; y < kAlto * conta; y += 0.028f) Tracar(q, Marca::Estrela, kBx - 0.025f, kPe - y, kBx + 0.025f, kPe - y);
            if (t >= kGasta && t < kFecha) q.rotulos.push_back({"r = +" + std::to_string(recompensa), kBx - 0.13f, kPe - kAlto});
            // Encheu: a estrela cai.
            if (t >= kFecha) q.pontos.push_back({Marca::Estrela, 0.5f + (kX - 0.5f) * Fase(t, kFecha, 3.0f), 0.17f + (kY - 0.17f) * Fase(t, kFecha, 3.0f)});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoLote(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.82f;
            constexpr float kProfY = 0.12f;
            constexpr float kSolta = 2.0f;
            constexpr float kAte = 0.7f;
            constexpr float kMatrizY = kY - 0.2f;
            constexpr float kCelula = 0.022f / Lote::kCelula;
            q.pontos.push_back({Marca::Professor, 0.5f, kProfY});
            // No foco nao sai tiro nenhum: a matriz do lote enche, casa por casa.
            const int cheias = t < kSolta ? Lote::Quantas(t / (0.9f * kSolta)) : 0;
            for (int k = 0; k < cheias; ++k) {
                const Vector2 lugar = Lote::Lugar(k) * kCelula;
                const float x = kX + lugar.x, y = kMatrizY + lugar.y * kAspecto;
                for (const float dy : {-0.004f, 0.004f}) Tracar(q, Marca::Efeito, x - 0.007f, y + dy, x + 0.007f, y + dy);
            }
            if (t < kSolta) {
                constexpr float kMeiaL = 0.5f * static_cast<float>(Lote::kColunas) * 0.022f + 0.004f;
                constexpr float kMeiaA = 0.5f * static_cast<float>(Lote::kMaximo / Lote::kColunas) * 0.022f * kAspecto + 0.006f;
                Retangulo(q, Marca::Apagado, kX - kMeiaL, kMatrizY - kMeiaA, kX + kMeiaL, kMatrizY + kMeiaA);
            } else {
                // Ao soltar, o lote inteiro vai de uma vez.
                for (int k = 0; k < 16; ++k) {
                    const float u = Fase(t, kSolta + 0.02f * static_cast<float>(k), kSolta + 0.02f * static_cast<float>(k) + kAte);
                    if (u <= 0.0f || u >= 1.0f) continue;
                    const Vector2 lugar = Lote::Lugar(2 * k) * kCelula;
                    const float x = kX + lugar.x, y = kMatrizY + lugar.y * kAspecto;
                    q.pontos.push_back({Marca::Duvida, x + (0.5f - x) * 0.6f * u, y + (kProfY + 0.05f - y) * u});
                }
            }
            if (t < kSolta + 0.7f) {
                const int n = t < kSolta ? cheias : Lote::kMaximo;
                q.rotulos.push_back({"batch = " + std::to_string(n), kX + 0.22f, kY});
            }
            Focar(q, kX, kY, t < kSolta);
            return q;
        }
    }
}
