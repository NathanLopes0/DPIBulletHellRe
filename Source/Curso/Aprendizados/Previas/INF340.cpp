//
// As previas dos poderes da INF 340, o Luizinho: a avaliacao preguicosa, o duck typing, o
// try/catch, o coletor de lixo e o escopo. As regras deles estao em Poderes/INF340.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Poderes/INF340.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {
        namespace {
            /// A chave de um bloco em (x, y), de meia altura 'meia': '{' com 'lado' 1 (abre para a direita),
            /// '}' com -1.
            void Chave(Quadro& q, const Marca cor, const float x, const float y, const float meia, const float lado) {
                const float aba = 0.014f * lado;
                Tracar(q, cor, x + aba, y - meia, x, y - meia + 0.012f);
                Tracar(q, cor, x, y - meia + 0.012f, x, y - 0.012f);
                Tracar(q, cor, x, y - 0.012f, x - aba, y);
                Tracar(q, cor, x - aba, y, x, y + 0.012f);
                Tracar(q, cor, x, y + 0.012f, x, y + meia - 0.012f);
                Tracar(q, cor, x, y + meia - 0.012f, x + aba, y + meia);
            }
        }

        Quadro PreviaDaPreguicosa(const float t) {
            Quadro q;
            // O professor atravessa o alto, da esquerda para a direita.
            constexpr float kProfY = 0.12f;
            const float profX = 0.15f + 0.7f * t / kCicloDaPrevia;
            q.pontos.push_back({Marca::Professor, profX, kProfY});
            constexpr float kX = 0.62f;
            constexpr float kY = 0.86f;
            constexpr float kThunkY = kY - 0.1f;
            // A quarta Duvida sai e nao e avaliada; o professor passa em cima dela em kForca.
            constexpr float kAdia = 0.45f;
            constexpr float kForca = (kX - 0.15f) / 0.7f * kCicloDaPrevia;
            // As tres de antes, avaliadas, sobem.
            for (int n = 0; n < 3; ++n) {
                const float sai = kAdia - 0.15f * static_cast<float>(3 - n);
                if (t >= sai) NoCampo(q, Marca::Duvida, kX, kY - 0.06f - 0.9f * (t - sai));
            }
            if (t >= kAdia && t < kForca + 0.35f) {
                // O thunk: o lambda numa caixinha, e o pontilhado ate o alto.
                const float pulsa = 0.004f * std::sin(t * 4.0f);
                const float r = 0.024f + pulsa;
                Retangulo(q, Marca::Efeito, kX - r, kThunkY - r * kAspecto, kX + r, kThunkY + r * kAspecto);
                if (t < kForca) {
                    for (float y = kThunkY - 0.06f; y > kProfY + 0.08f; y -= 0.05f) {
                        Tracar(q, Marca::Apagado, kX, y, kX, y - 0.02f);
                    }
                }
                q.rotulos.push_back({t < kForca ? "λ" : "!", kX + 0.08f, kThunkY});
                if (t < kForca) q.pontos.push_back({Marca::Duvida, kX, kThunkY});
            }
            if (t >= kForca) {
                // Forcado: a rajada sobe em leque.
                const float s = t - kForca;
                for (int k = 0; k < Preguicosa::kRajada; ++k) {
                    const Vector2 rumo = Preguicosa::Rumo(k);
                    NoCampo(q, Marca::Duvida, kX + rumo.x * 2.2f * s, kThunkY + rumo.y * 0.8f * s);
                }
            }
            const float alunoX = kX - 0.26f * Fase(t, 0.7f, 1.4f);
            q.pontos.push_back({Marca::Aluno, alunoX, kY});
            return q;
        }

        Quadro PreviaDoPato(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.74f;
            constexpr float kFecha = 1.4f;
            constexpr float kChega = 2.7f;
            constexpr float kProfY = 0.12f;
            q.pontos.push_back({Marca::Professor, kX, kProfY});
            const int passaram = Raspar(q, kX, kY, {{0.3f, -1.0f}, {0.85f, 1.0f}, {kFecha, -1.0f}}, t);
            const std::pair<float, float> kTiros[] = {{0.28f, 0.56f}, {0.40f, 0.44f}, {0.62f, 0.47f}, {0.74f, 0.58f}};
            const float u = Fase(t, kFecha + 0.1f, kChega);
            for (const auto& [x0, y0] : kTiros) {
                if (t < kFecha) {
                    NoCampo(q, Marca::TiroDoProfessor, x0, y0 + 0.03f * (t - kFecha));
                    continue;
                }
                if (u >= 1.0f) continue;
                // O pato: a cabeca, o bico, o corpo e a asa que bate.
                const float x = x0 + (kX - x0) * u * u;
                const float y = y0 + (kProfY - y0) * u;
                const float lado = x0 < kX ? 1.0f : -1.0f;
                Circulo(q, Marca::Efeito, x + 0.016f * lado, y - 0.022f, 0.011f, 8);
                Tracar(q, Marca::Duvida, x + 0.027f * lado, y - 0.024f, x + 0.042f * lado, y - 0.018f);
                Tracar(q, Marca::Efeito, x - 0.032f * lado, y - 0.008f, x + 0.014f * lado, y);
                Tracar(q, Marca::Efeito, x + 0.014f * lado, y, x, y + 0.026f);
                Tracar(q, Marca::Efeito, x, y + 0.026f, x - 0.032f * lado, y - 0.008f);
                const float bate = 0.035f * std::sin(t * 22.0f);
                Tracar(q, Marca::Efeito, x - 0.004f * lado, y + 0.004f, x - 0.02f * lado, y - bate);
            }
            if (t >= kChega) Circulo(q, Marca::Efeito, kX, kProfY, 0.05f + 0.1f * (t - kChega), 14);
            if (passaram > 0 && t < kFecha + 0.5f) q.rotulos.push_back({DuckTyping::Metodo(passaram), kX, kY + 0.16f});
            return q;
        }

        Quadro PreviaDoTryCatch(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kAbre = 0.5f;
            constexpr float kPega = 1.4f;
            if (t >= kAbre && t < kPega) {
                // O bloco try aberto em volta do aluno.
                Chave(q, Marca::Efeito, kX - 0.07f, kY, 0.08f, 1.0f);
                Chave(q, Marca::Efeito, kX + 0.07f, kY, 0.08f, -1.0f);
                q.rotulos.push_back({"try", kX - 0.13f, kY - 0.1f});
            }
            if (t < kPega) {
                NoCampo(q, Marca::TiroDoProfessor, kX + 0.01f, 0.2f + (kY - 0.24f) * Fase(t, 0.3f, kPega));
            } else {
                if (t < kPega + 0.3f) Xis(q, Marca::Efeito, kX + 0.01f, kY - 0.04f, 0.016f);
                if (t < kPega + 0.9f) q.rotulos.push_back({"catch", kX, kY - 0.12f});
                // O finally: o leque sobe do aluno.
                const float s = t - kPega;
                for (int k = 0; k < TryCatch::kDuvidas; ++k) {
                    const Vector2 rumo = TryCatch::Rumo(k);
                    NoCampo(q, Marca::Duvida, kX + rumo.x * 0.5f * s, kY - 0.06f + rumo.y * 0.7f * s);
                }
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoColetor(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // Os tiros no ar: quanto mais baixo, mais velho.
            const float xs[8] = {0.15f, 0.3f, 0.45f, 0.6f, 0.75f, 0.25f, 0.55f, 0.85f};
            const float ys[8] = {0.62f, 0.4f, 0.66f, 0.3f, 0.58f, 0.28f, 0.45f, 0.35f};
            const std::vector<float> idades(ys, ys + 8);
            const std::vector<std::size_t> marcados = ColetorDeLixo::Marcados(idades);
            constexpr float kMarca = 0.8f;
            constexpr float kVarre = 1.4f;
            constexpr float kVarreu = 2.4f;
            const float linha = Fase(t, kVarre, kVarreu);
            for (std::size_t k = 0; k < 8; ++k) {
                const float y = ys[k] + 0.03f * t;
                const bool marcado = std::find(marcados.begin(), marcados.end(), k) != marcados.end();
                const bool levado = marcado && t >= kVarre && xs[k] <= linha;
                if (levado) {
                    if (t < kVarre + (kVarreu - kVarre) * xs[k] + 0.25f) Xis(q, Marca::Efeito, xs[k], y, 0.014f);
                    continue;
                }
                NoCampo(q, Marca::TiroDoProfessor, xs[k], y);
                if (marcado && t >= kMarca) Circulo(q, Marca::Efeito, xs[k], y, 0.025f, 10);
            }
            if (t >= kVarre && t < kVarreu) {
                Tracar(q, Marca::Efeito, linha, 0.2f, linha, 0.95f);
                q.rotulos.push_back({"sweep", std::clamp(linha, 0.08f, 0.92f), 0.18f});
            } else if (t >= kMarca && t < kVarre) {
                q.rotulos.push_back({"mark", 0.5f, 0.75f});
            } else if (t >= kVarreu && t < kVarreu + 0.6f) {
                q.rotulos.push_back({"GC", 0.5f, 0.75f});
            }
            q.pontos.push_back({Marca::Aluno, 0.5f, 0.86f});
            return q;
        }

        Quadro PreviaDoEscopo(const float t) {
            Quadro q;
            constexpr float kProfX = 0.5f;
            constexpr float kProfY = 0.15f;
            q.pontos.push_back({Marca::Professor, kProfX, kProfY});
            constexpr float kAbre = 0.7f;
            constexpr float kFecha = 2.5f;
            constexpr float kTopo = 0.04f;
            constexpr float kFundo = 0.3f;
            constexpr float kRapidez = 0.4f;
            const bool aberto = t >= kAbre && t < kFecha;
            if (aberto) {
                Tracejado(q, Marca::Apagado, 0.36f, kTopo, 0.64f, kFundo, 0.02f);
                Chave(q, Marca::Efeito, 0.35f, (kTopo + kFundo) / 2.0f, 0.1f, 1.0f);
                Chave(q, Marca::Efeito, 0.65f, (kTopo + kFundo) / 2.0f, 0.1f, -1.0f);
            }
            // Um tiro a cada 0,3 s: o que nasce no bloco aberto morre ao sair dele, e no } morre dentro.
            float ultimaMorte = -1.0f;
            float morteX = 0.0f;
            for (int n = -4; n < 11; ++n) {
                const float sai = 0.3f * static_cast<float>(n);
                if (t < sai) break;
                const float x = kProfX + (n % 2 == 0 ? -0.04f : 0.04f);
                const float y = kProfY + 0.05f + kRapidez * (t - sai);
                const bool noEscopo = sai >= kAbre && sai < kFecha;
                if (noEscopo) {
                    const float sairia = sai + (kFundo - kProfY - 0.05f) / kRapidez;
                    const float morre = std::min(sairia, kFecha);
                    if (t >= morre) {
                        const float onde = kProfY + 0.05f + kRapidez * (morre - sai);
                        if (t < morre + 0.3f) Xis(q, Marca::Efeito, x, onde, 0.012f);
                        if (morre > ultimaMorte) {
                            ultimaMorte = morre;
                            morteX = x;
                        }
                        continue;
                    }
                }
                NoCampo(q, Marca::TiroDoProfessor, x, y);
            }
            if (ultimaMorte >= 0.0f && t < ultimaMorte + 0.3f) q.rotulos.push_back({"~", morteX + 0.04f, kFundo + 0.02f});
            if (t >= kFecha && t < kFecha + 0.6f) q.rotulos.push_back({"}", 0.66f, kFundo});
            q.pontos.push_back({Marca::Aluno, 0.5f, 0.86f});
            return q;
        }

        Quadro PreviaDaSobrecarga(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.78f;
            constexpr float kGasta = 0.9f;
            constexpr float kPara = 2.7f;
            constexpr float kEntre = 0.22f;
            constexpr float kSobe = 0.85f;
            q.pontos.push_back({Marca::Professor, kX, 0.12f});
            // Um tiro a cada tanto; no leque, cada um sai com mais dois.
            for (float sai = 0.0f; sai <= t; sai += kEntre) {
                const float anda = (t - sai) * kSobe;
                if (anda > 0.62f) continue;
                const bool leque = sai >= kGasta && sai < kPara;
                q.pontos.push_back({Marca::Duvida, kX, kY - 0.05f - anda});
                if (!leque) continue;
                for (const Vector2& r : Sobrecarga::Leque(Vector2(0.0f, -1.0f))) {
                    NoCampo(q, Marca::Duvida, kX + r.x * anda / kAspecto, kY - 0.05f + r.y * anda);
                }
            }
            if (t >= kGasta && t < kPara) {
                for (int k = 0; k < 2; ++k) {
                    const float y = kY - 0.12f - 0.035f * static_cast<float>(k);
                    Tracar(q, Marca::Efeito, kX - 0.035f, y + 0.035f, kX, y);
                    Tracar(q, Marca::Efeito, kX, y, kX + 0.035f, y + 0.035f);
                }
                q.rotulos.push_back({"operator<<", kX + 0.24f, kY - 0.08f});
            }
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDoGerador(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.82f;
            constexpr float kPrimeiro = 0.25f;
            constexpr float kEntre = 0.36f;
            constexpr float kSobe = 0.8f;
            // No meio da sequencia ele solta o foco, e o gerador lembra onde parou.
            constexpr int kAntesDeSoltar = 3;
            constexpr float kSolta = 1.15f;
            constexpr float kSolto = 0.45f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // Um termo da sequencia por vez, aberto em leque.
            for (int n = 0; n < Gerador::kTermos; ++n) {
                const float sai = kPrimeiro + kEntre * static_cast<float>(n) + (n >= kAntesDeSoltar ? kSolto : 0.0f);
                if (t < sai) break;
                const int quantas = Gerador::Termo(n);
                const float d = 0.1f + kSobe * (t - sai);
                for (int k = 0; k < quantas; ++k) {
                    const float graus = Gerador::kGraus * (static_cast<float>(k) - 0.5f * static_cast<float>(quantas - 1));
                    const float a = graus * Math::Pi / 180.0f;
                    const float y = kY - d * std::cos(a);
                    if (y > 0.18f) NoCampo(q, Marca::Duvida, kX + d * std::sin(a), y);
                }
                if (t < sai + kEntre) q.rotulos.push_back({"yield " + std::to_string(quantas), kX + 0.18f, kY});
            }
            Focar(q, kX, kY, t < kSolta || t >= kSolta + kSolto);
            return q;
        }
    }
}
