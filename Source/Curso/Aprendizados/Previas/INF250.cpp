//
// As previas dos poderes da INF 250 (o Ricardo): o pipeline, a predicao de desvio, o overclock, o
// ECC e o HLT. As regras deles estao em Poderes/INF250.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>

#include "../../../Motor/Math.h"
#include "../Poderes/INF250.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        namespace {
            /// A onda quadrada de 'x0' a 'x1' em volta de 'y': 'ciclos' ciclos, com 'altura' de pico a pico.
            void OndaQuadrada(Quadro& q, const float x0, const float x1, const float y, const float ciclos,
                              const float altura) {
                const int meios = std::max(1, static_cast<int>(std::lround(ciclos * 2.0f)));
                const float passo = (x1 - x0) / static_cast<float>(meios);
                float yAgora = y - altura / 2.0f;
                for (int k = 0; k < meios; ++k) {
                    const float xa = x0 + passo * static_cast<float>(k);
                    Tracar(q, Marca::Efeito, xa, yAgora, xa + passo, yAgora);
                    if (k + 1 < meios) {
                        const float yDepois = (yAgora < y) ? y + altura / 2.0f : y - altura / 2.0f;
                        Tracar(q, Marca::Efeito, xa + passo, yAgora, xa + passo, yDepois);
                        yAgora = yDepois;
                    }
                }
            }
        }

        Quadro PreviaDoPipeline(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.45f, 0.12f});
            constexpr float kX = 0.45f;
            constexpr float kY = 0.82f;
            constexpr float kEntre = 0.24f;
            constexpr float kHazard = 2.3f;
            // As Duvidas de sempre, uma a cada tanto; cada uma enche um estagio, e o tiro esvazia.
            int estagios = 0;
            bool cheio = false;
            for (int n = 0; n < 14; ++n) {
                const float sai = 0.1f + kEntre * static_cast<float>(n);
                if (t < sai) break;
                if (sai >= kHazard && estagios > 0 && sai - kEntre < kHazard) estagios = 0;
                cheio = estagios >= Pipeline::kEstagios;
                const float y = kY - 0.06f - (t - sai) * 1.1f;
                NoCampo(q, Marca::Duvida, kX, y);
                // Cheio: uma a mais a cada duas, logo depois.
                if (cheio && n % Pipeline::kCadaQuantas == 0 && t >= sai + 0.08f) {
                    NoCampo(q, Marca::Duvida, kX, kY - 0.06f - (t - sai - 0.08f) * 1.1f);
                }
                estagios = Pipeline::Encher(estagios);
            }
            if (t >= kHazard) {
                // O hazard: o tiro que acertou, e o flush.
                if (t < kHazard + 0.3f) Circulo(q, Marca::TiroDoProfessor, kX, kY, 0.03f + 0.1f * (t - kHazard), 10);
            } else if (t >= kHazard - 0.6f) {
                NoCampo(q, Marca::TiroDoProfessor, kX, kY - (kHazard - t) * 1.0f);
            }
            int aceso = estagios;
            if (t >= kHazard) {
                aceso = 0;
                for (int n = 0; n < 14; ++n) {
                    const float sai = 0.1f + kEntre * static_cast<float>(n);
                    if (sai >= kHazard && sai <= t) aceso = Pipeline::Encher(aceso);
                }
            }
            // Os cinco estagios, empilhados do lado dele.
            for (int k = 0; k < Pipeline::kEstagios; ++k) {
                const float y = kY - 0.2f + 0.065f * static_cast<float>(k);
                const Marca cor = k < aceso ? Marca::Efeito : Marca::Apagado;
                Retangulo(q, cor, kX + 0.08f, y, kX + 0.16f, y + 0.05f);
                if (k < aceso) Tracar(q, cor, kX + 0.09f, y + 0.025f, kX + 0.15f, y + 0.025f);
            }
            if (t >= kHazard && t < kHazard + 0.6f) q.rotulos.push_back({"flush", kX + 0.28f, kY - 0.24f});
            else if (aceso >= Pipeline::kEstagios) q.rotulos.push_back({"cheio: 1,5x", kX + 0.3f, kY - 0.24f});
            else if (aceso > 0) q.rotulos.push_back({Pipeline::Estagio(aceso - 1), kX + 0.22f, kY - 0.2f + 0.065f * static_cast<float>(aceso - 1) + 0.025f});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < 1.1f     ? "cada Dúvida enche um estágio"
                        : t < kHazard ? "cheio: 1,5 vez mais Dúvidas"
                                      : "levar tiro é um hazard: flush";
            return q;
        }

        Quadro PreviaDaPredicao(const float t) {
            Quadro q;
            constexpr float kProfY = 0.12f;
            constexpr float kRapidezDoProf = 0.2f;
            const auto profX = [kRapidezDoProf](const float s) { return 0.18f + kRapidezDoProf * s; };
            q.pontos.push_back({Marca::Professor, profX(t), kProfY});
            constexpr float kAlunoX = 0.32f;
            constexpr float kAlunoY = 0.84f;
            constexpr float kRapidez = 0.85f;
            for (int n = 0; n < 5; ++n) {
                const float sai = 0.15f + 0.5f * static_cast<float>(n);
                if (t < sai) break;
                const Vector2 de(kAlunoX, kAlunoY - 0.05f);
                const Vector2 agora(profX(sai), kProfY);
                const bool preve = Predicao::Preve(n);
                const Vector2 alvo = preve ? Predicao::Encontro(de, agora, Vector2(kRapidezDoProf, 0.0f), kRapidez) : agora;
                Vector2 rumo = alvo - de;
                const float distancia = rumo.Length();
                if (distancia < 1e-4f) continue;
                rumo = rumo * (1.0f / distancia);
                const float voo = (t - sai) * kRapidez;
                if (preve && voo >= distancia) {
                    if (voo < distancia + 0.25f) Circulo(q, Marca::Efeito, alvo.x, alvo.y, 0.03f + 0.3f * (voo - distancia), 10);
                    continue;
                }
                const Vector2 p = de + rumo * voo;
                NoCampo(q, Marca::Duvida, p.x, p.y);
                if (preve) {
                    // A previsao: o rumo tracejado e a mira onde ele vai estar.
                    for (float d = voo; d < distancia; d += 0.06f) {
                        const Vector2 a = de + rumo * d;
                        const Vector2 b = de + rumo * std::min(distancia, d + 0.03f);
                        Tracar(q, Marca::Efeito, a.x, a.y, b.x, b.y);
                    }
                    Circulo(q, Marca::Efeito, alvo.x, alvo.y, 0.025f, 10);
                    Tracar(q, Marca::Efeito, alvo.x - 0.04f, alvo.y, alvo.x + 0.04f, alvo.y);
                    Tracar(q, Marca::Efeito, alvo.x, alvo.y - 0.05f, alvo.x, alvo.y + 0.05f);
                    q.rotulos.push_back({"previsto", alvo.x, alvo.y + 0.1f});
                }
            }
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            q.legenda = t < 1.65f ? "a Dúvida reta chega onde ele estava"
                        : t < 2.6f ? "uma em quatro mira onde ele vai estar"
                                   : "e chega junto com ele";
            return q;
        }

        Quadro PreviaDoOverclock(const float t) {
            Quadro q;
            constexpr float kProfX = 0.3f;
            constexpr float kProfY = 0.14f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kDe = 0.3f;
            constexpr float kAte = 0.76f;
            constexpr float kLonge = 0.8f;
            constexpr float kY = 0.44f;
            // Os 8 s da subida e o 1,5 s do arranque, apertados no ciclo da previa: ate kSobe longe do
            // professor, e depois perto dele, duas vezes mais depressa.
            constexpr float kSobe = 0.7f;
            constexpr float kPertinho = 1.0f;
            constexpr float kCarga = 1.7f;
            constexpr float kFimDoArranque = 2.4f;
            const float andado = std::min(t, kPertinho) + Overclock::kQuente * std::max(0.0f, std::min(t, kCarga) - kPertinho);
            const float inteiro = kPertinho + Overclock::kQuente * (kCarga - kPertinho);

            const float u = Fase(t, kCarga, kFimDoArranque);
            const float x = kDe + (kAte - kDe) * (1.0f - (1.0f - u) * (1.0f - u));
            const float xAgora = t < kCarga ? kDe + 0.02f * std::sin(t * 4.0f) : x;
            const float yAgora = kLonge + (kY - kLonge) * Fase(t, kSobe, kPertinho);

            if (t < kCarga) {
                // A onda quadrada embaixo dele acelera com o clock, e o mostrador diz quanto; perto do
                // professor, o anel dele.
                if (t >= kSobe) Circulo(q, Marca::Efeito, kProfX, kProfY, 0.24f, 24);
                const float clock = Overclock::kClockMinimo +
                                    (Overclock::kClockMaximo - Overclock::kClockMinimo) * andado / inteiro;
                OndaQuadrada(q, xAgora - 0.1f, xAgora + 0.1f, yAgora + 0.1f, clock / 2.0f, 0.035f);
                q.rotulos.push_back({std::to_string(static_cast<int>(std::floor(clock))) + " GHz", xAgora + 0.2f, yAgora + 0.1f});
                q.legenda = t < kPertinho ? "o clock sobe sozinho, até 8 GHz" : "perto do professor, duas vezes mais depressa";
            } else if (t < kFimDoArranque) {
                // O arranque: o rastro e a propria onda, e o ar treme em cima dele.
                if (x - kDe > 0.02f) OndaQuadrada(q, kDe, x, kY, (x - kDe) * 18.0f, 0.03f);
                for (int k = -1; k <= 1; ++k) {
                    const float bx = x + 0.025f * static_cast<float>(k);
                    const float onda = 0.006f * std::sin(t * 30.0f + static_cast<float>(k));
                    Tracar(q, Marca::Efeito, bx + onda, kY - 0.05f, bx - onda, kY - 0.09f);
                }
                q.rotulos.push_back({"8 GHz", x, kY + 0.12f});
                q.legenda = "em 8 GHz, correr arranca e solta Dúvidas";
            } else {
                // De novo na subida, levar tiro o corta pela metade.
                const float cai = Fase(t, kFimDoArranque, 2.8f);
                if (cai < 1.0f) {
                    q.pontos.push_back({Marca::TiroDoProfessor, kAte, kProfY + (kY - kProfY) * cai});
                } else {
                    Xis(q, Marca::Efeito, kAte, kY, 0.03f);
                }
                OndaQuadrada(q, kAte - 0.1f, kAte + 0.1f, kY + 0.1f, cai < 1.0f ? 2.0f : 1.0f, 0.035f);
                q.rotulos.push_back({cai < 1.0f ? "4 GHz" : "2 GHz", kAte, kY + 0.17f});
                q.legenda = "levar tiro o corta pela metade";
            }
            // Uma Duvida em cada borda do arranque: as que ja sairam do rastro sobem.
            for (int b = 1; b <= 5; ++b) {
                const float ub = static_cast<float>(b) / 6.0f;
                const float tb = kCarga + (1.0f - std::sqrt(1.0f - ub)) * (kFimDoArranque - kCarga);
                if (t < tb) continue;
                const float y = kY - (t - tb) * 1.6f;
                if (y > 0.05f) q.pontos.push_back({Marca::Duvida, kDe + (kAte - kDe) * ub, y});
            }
            q.pontos.push_back({Marca::Aluno, xAgora, yAgora});
            return q;
        }

        Quadro PreviaDoEcc(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.82f;
            q.pontos.push_back({Marca::Professor, kX, 0.12f});
            constexpr float kAcerto = 1.2f;
            constexpr float kCorrige = 0.6f;
            constexpr float kVolta = 2.0f;
            if (t >= 0.5f && t < kAcerto) NoCampo(q, Marca::TiroDoProfessor, kX, 0.2f + (t - 0.5f) / (kAcerto - 0.5f) * (kY - 0.2f));
            if (t >= kAcerto && t < kAcerto + 0.3f) Circulo(q, Marca::TiroDoProfessor, kX, kY, 0.03f + 0.1f * (t - kAcerto), 10);

            // O byte em cima dele, e o bit de paridade: o acerto vira um bit, e o ECC desvira.
            constexpr int kValor[Ecc::kBits] = {1, 0, 1, 1, 0, 0, 1, 0};
            constexpr int kVira = 3;
            constexpr float kCasa = 0.036f;
            const float x0 = kX - kCasa * (static_cast<float>(Ecc::kBits) + 1.5f) / 2.0f;
            constexpr float kTopo = kY - 0.2f;
            const bool armado = t < kAcerto;
            const bool virado = t >= kAcerto && t < kAcerto + kCorrige;
            for (int k = 0; k <= Ecc::kBits; ++k) {
                const bool paridade = k == Ecc::kBits;
                const float xa = x0 + kCasa * (static_cast<float>(k) + (paridade ? 0.5f : 0.0f));
                Marca cor = armado || t < kVolta ? Marca::Efeito : Marca::Apagado;
                int bit = paridade ? 0 : kValor[k];
                if (k == kVira && virado) {
                    cor = Marca::TiroDoProfessor;
                    bit = 1 - bit;
                }
                Retangulo(q, cor, xa + 0.004f, kTopo, xa + kCasa - 0.004f, kTopo + 0.06f);
                const float mx = xa + kCasa / 2.0f;
                if (bit == 1) Tracar(q, cor, mx, kTopo + 0.012f, mx, kTopo + 0.048f);
                else Circulo(q, cor, mx, kTopo + 0.03f, 0.007f, 6);
            }
            // Usado, ele enche de novo: a barra embaixo dos bits.
            if (t >= kVolta) {
                const float cheia = Fase(t, kVolta, kCicloDaPrevia + 0.6f);
                const float xFim = x0 + kCasa * (static_cast<float>(Ecc::kBits) + 1.5f);
                Tracar(q, Marca::Apagado, x0, kTopo + 0.085f, xFim, kTopo + 0.085f);
                Tracar(q, Marca::Efeito, x0, kTopo + 0.085f, x0 + (xFim - x0) * cheia, kTopo + 0.085f);
            }
            if (t >= kAcerto && t < kVolta) q.rotulos.push_back({virado ? "bit virado" : "ECC: corrigido", kX, kTopo - 0.07f});
            q.rotulos.push_back({"nota 80", kX + 0.3f, kY});

            q.pontos.push_back({Marca::Aluno, kX, kY});
            q.legenda = t < kAcerto ? "armado, o ECC guarda o próximo acerto"
                        : t < kVolta ? "o acerto vira um bit, e o ECC desvira"
                                     : "sem perder nota; arma de novo em 15 s";
            return q;
        }

        Quadro PreviaDoHlt(const float t) {
            Quadro q;
            constexpr float kParou = 1.0f;
            constexpr float kVoltou = 2.3f;
            // O relogio do professor para no HLT; o do aluno, nao.
            const float relogio = t < kParou ? t : (t < kVoltou ? kParou : t - (kVoltou - kParou));
            const auto profX = [](const float s) { return 0.5f + 0.15f * std::sin(s * 2.0f); };
            constexpr float kProfY = 0.16f;
            q.pontos.push_back({Marca::Professor, profX(relogio), kProfY});
            const bool parado = t >= kParou && t < kVoltou;

            // O clock em cima dele: a onda, que fica reta no HLT.
            if (parado) {
                Tracar(q, Marca::Efeito, 0.3f, 0.05f, 0.7f, 0.05f);
                q.rotulos.push_back({"HLT", 0.82f, 0.05f});
                Retangulo(q, Marca::Apagado, 0.01f, 0.01f, 0.99f, 0.99f);
            } else {
                OndaQuadrada(q, 0.3f, 0.7f, 0.05f, 4.0f, 0.04f);
            }

            // Os tiros em leque, no relogio dele: param onde estao.
            for (int n = 0; n < 16; ++n) {
                const float nasce = 0.12f * static_cast<float>(n);
                if (relogio < nasce) break;
                const float a = Math::Pi / 2.0f + 0.8f * std::sin(static_cast<float>(n) * 2.3f);
                const float d = (relogio - nasce) * 0.3f;
                NoCampo(q, Marca::TiroDoProfessor, profX(nasce) + std::cos(a) * d, kProfY + 0.05f + std::sin(a) * d * kAspecto);
            }

            q.pontos.push_back({Marca::Aluno, 0.5f + 0.22f * std::sin(Math::TwoPi * t / kCicloDaPrevia), 0.84f});
            q.legenda = t < kParou ? "a cada 18 s, HLT: o clock para"
                        : parado   ? "ele e os tiros dele congelam; você não"
                                   : "por 1,5 s, e o clock volta";
            return q;
        }

        Quadro PreviaDoDma(const float t) {
            Quadro q;
            constexpr float kNasce = 0.4f;
            constexpr float kChega = 2.2f;
            q.pontos.push_back({Marca::Professor, 0.62f, 0.12f});
            // O aluno fica no canto dele, desviando do que cai.
            const float ax = 0.2f + 0.05f * std::sin(Math::TwoPi * t / kCicloDaPrevia);
            constexpr float kY = 0.78f;
            for (int k = 0; k < 6; ++k) {
                const float y = std::fmod(0.18f + 0.17f * static_cast<float>(k) + 0.22f * t, 0.86f) + 0.08f;
                q.pontos.push_back({Marca::TiroDoProfessor, 0.32f + 0.11f * static_cast<float>(k), y});
            }
            if (t >= kNasce && t < kChega) {
                // Ela pula, e vira para ele numa curva.
                const float u = Fase(t, kNasce, kChega);
                const float w = 1.0f - u;
                const float x = w * w * 0.62f + 2.0f * w * u * 0.72f + u * u * ax;
                const float y = w * w * 0.16f + 2.0f * w * u * 0.62f + u * u * kY;
                RetaTracejada(q, Marca::Efeito, x, y, ax, kY, 0.022f);
                q.pontos.push_back({Marca::Estrela, x, y});
                q.rotulos.push_back({"DMA", x + 0.09f, y - 0.03f});
            }
            q.pontos.push_back({Marca::Aluno, ax, kY});
            if (t >= kChega) Circulo(q, Marca::Efeito, ax, kY, 0.05f + 0.04f * Fase(t, kChega, kCicloDaPrevia), 14);
            q.legenda = t < kChega ? "a estrela vem sozinha pelo barramento" : "chegou ao bolso, e você não parou";
            return q;
        }
    }
}
