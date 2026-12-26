//
// As previas dos poderes da INF 425, o Daniel: a regressao, a correlacao, o outlier, o k-medias e o
// histograma. As regras deles estao em Poderes/INF425.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

#include "../../../Motor/Math.h"
#include "../Poderes/INF425.h"
#include "Desenho.h"

namespace Aprendizados {
    namespace Previas {

        Quadro PreviaDaRegressao(const float t) {
            Quadro q;
            // O professor anda para a direita; os pontos dele ficam, e a reta segue adiante.
            constexpr float kY = 0.14f;
            const float profX = 0.2f + 0.12f * t;
            q.pontos.push_back({Marca::Professor, profX, kY});
            for (int k = 1; k <= 4; ++k) {
                const float x = profX - 0.04f * static_cast<float>(k);
                if (x > 0.05f) q.pontos.push_back({Marca::Efeito, x, kY});
            }
            constexpr float kAlunoX = 0.5f;
            constexpr float kAlunoY = 0.86f;
            constexpr float kVoo = 0.8f;
            q.pontos.push_back({Marca::Aluno, kAlunoX, kAlunoY});
            // Uma Duvida a cada 0,4 s. No comeco so uma em duas mira pela reta; treinado, todas.
            constexpr float kTreinado = 1.6f;
            constexpr float kEntre = 0.4f;
            const bool treinado = t >= kTreinado;
            for (int n = 0; static_cast<float>(n) * kEntre <= t; ++n) {
                const float saiu = static_cast<float>(n) * kEntre;
                const float u = (t - saiu) / kVoo;
                if (u >= 1.0f) continue;
                const bool mira = saiu >= kTreinado || n % 2 == 1;
                const float alvo = mira ? 0.2f + 0.12f * (saiu + kVoo) : kAlunoX;
                q.pontos.push_back({Marca::Duvida, kAlunoX + (alvo - kAlunoX) * u, kAlunoY - 0.1f + (kY - kAlunoY + 0.1f) * u});
            }
            const float previstoX = profX + 0.12f * kVoo;
            for (float x = 0.08f; x < previstoX + 0.03f; x += 0.05f) Tracar(q, Marca::Efeito, x, kY, x + 0.025f, kY);
            Xis(q, Marca::Efeito, previstoX, kY, 0.025f);
            q.rotulos.push_back({"previsto", previstoX, kY + 0.08f});
            return q;
        }

        Quadro PreviaDaCorrelacao(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.78f;
            constexpr float kFecha = 1.3f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.1f});
            // Duas familias de tiros: os da diagonal, como o ultimo que raspou o aluno, e os outros.
            struct Tiro {
                float x, y;
                Vector2 v;
            };
            const Vector2 diagonal(0.10f, 0.24f);
            const std::vector<Tiro> kTiros = {{0.10f, 0.20f, diagonal}, {0.24f, 0.28f, diagonal}, {0.38f, 0.18f, diagonal},
                                              {0.56f, 0.26f, diagonal}, {0.74f, 0.20f, diagonal}, {0.90f, 0.30f, Vector2(-0.16f, 0.12f)},
                                              {0.66f, 0.42f, Vector2(-0.14f, 0.14f)}, {0.18f, 0.52f, Vector2(0.0f, 0.10f)}};
            std::vector<Vector2> velocidades;
            for (const Tiro& tiro : kTiros) velocidades.push_back(tiro.v * 1000.0f);
            const std::vector<std::size_t> fortes = Correlacao::Correlacionados(diagonal * 1000.0f, velocidades);
            for (std::size_t k = 0; k < kTiros.size(); ++k) {
                const Tiro& tiro = kTiros[k];
                const bool forte = std::find(fortes.begin(), fortes.end(), k) != fortes.end();
                const float anda = forte ? std::min(t, kFecha) : t;
                const float x = tiro.x + tiro.v.x * anda;
                const float y = tiro.y + tiro.v.y * anda;
                if (!forte || t < kFecha) {
                    NoCampo(q, Marca::TiroDoProfessor, x, y);
                } else if (t < kFecha + 0.9f) {
                    Seta(q, Marca::Efeito, x - 0.4f * tiro.v.x, y - 0.4f * tiro.v.y, x + 0.4f * tiro.v.x, y + 0.4f * tiro.v.y);
                }
            }
            const int passaram = Raspar(q, kX, kY, {{0.2f, 1.0f}, {0.55f, -1.0f}, {0.9f, 1.0f}, {kFecha, -1.0f}}, t);
            Contar(q, kX, kY, passaram, Correlacao::kRaspoes);
            if (t >= kFecha && t < kFecha + 1.1f) q.rotulos.push_back({"r = 1,00", 0.8f, 0.16f});
            return q;
        }

        Quadro PreviaDoOutlier(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.78f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            constexpr float kLiga = 0.6f;
            // O sino embaixo do aluno, e ele na cauda.
            if (t >= kLiga) {
                float ax = 0.0f;
                float ay = 0.0f;
                for (int k = 0; k <= 12; ++k) {
                    const float u = -3.0f + 0.5f * static_cast<float>(k);
                    const float px = kX - 0.04f + u * 0.05f;
                    const float py = kY + 0.14f - 0.06f * std::exp(-0.5f * u * u);
                    if (k > 0) Tracar(q, Marca::Efeito, ax, ay, px, py);
                    ax = px;
                    ay = py;
                }
                q.rotulos.push_back({"3σ", kX + 0.2f, kY + 0.1f});
            }
            // O tiro desce reto no aluno e, perto, desvia numa curva.
            const float s = std::fmod(t, 1.6f) / 1.6f;
            float tiroX = kX;
            const float tiroY = 0.2f + 0.6f * s;
            if (t >= kLiga && tiroY > kY - 0.18f) tiroX = kX + std::min(0.25f, 4.0f * (tiroY - (kY - 0.18f)));
            NoCampo(q, Marca::TiroDoProfessor, tiroX, tiroY);
            return q;
        }

        Quadro PreviaDoKMedias(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            q.pontos.push_back({Marca::Aluno, kX, kY});
            // Nove tiros em tres montes; na vez, cada monte vira um so, no centroide.
            static constexpr float kCentros[3][2] = {{0.25f, 0.5f}, {0.5f, 0.42f}, {0.75f, 0.55f}};
            static constexpr float kVolta[3][2] = {{-0.06f, -0.03f}, {0.05f, 0.04f}, {0.01f, -0.06f}};
            constexpr float kJunta = 1.2f;
            const float u = Fase(t, kJunta, kJunta + 0.6f);
            for (const auto& c : kCentros) {
                for (const auto& v : kVolta) {
                    const float x = c[0] + v[0] * (1.0f - u);
                    const float y = c[1] + v[1] * (1.0f - u);
                    if (u < 1.0f) {
                        q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                        if (t >= kJunta) Tracar(q, Marca::Efeito, x, y, c[0], c[1]);
                    }
                }
                if (u >= 1.0f) q.pontos.push_back({Marca::TiroDoProfessor, c[0], c[1]});
                if (t >= kJunta) Retangulo(q, Marca::Efeito, c[0] - 0.02f, c[1] - 0.028f, c[0] + 0.02f, c[1] + 0.028f);
            }
            if (t >= kJunta) q.rotulos.push_back({"k = 3", kX, kY - 0.12f});
            return q;
        }

        Quadro PreviaDoHistograma(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            static constexpr int kContas[Histograma::kColunas] = {1, 2, 1, 0, 1, 4, 1, 1};
            constexpr int kCheia = 5;
            constexpr float kMarca = 0.4f;
            constexpr float kChega = 1.2f;
            constexpr float kCorta = 2.1f;
            const float largura = 1.0f / static_cast<float>(Histograma::kColunas);
            const float meioDela = largura * (static_cast<float>(kCheia) + 0.5f);
            for (int c = 0; c < Histograma::kColunas; ++c) {
                const float meio = largura * (static_cast<float>(c) + 0.5f);
                const bool cheia = c == kCheia;
                for (int k = 0; k < kContas[c]; ++k) {
                    if (cheia && t >= kCorta) continue;
                    q.pontos.push_back({Marca::TiroDoProfessor, meio, 0.26f + 0.1f * static_cast<float>(k) + 0.04f * t});
                }
                const float h = 0.03f * static_cast<float>(kContas[c]);
                if (h > 0.0f) Retangulo(q, cheia ? Marca::Efeito : Marca::Apagado, meio - largura * 0.35f, 0.98f - h,
                                        meio + largura * 0.35f, 0.98f);
            }
            // Os lados da marcada; com o aluno dentro, ela enche de baixo para cima, ate o corte.
            const float x0 = meioDela - largura / 2.0f;
            const float x1 = meioDela + largura / 2.0f;
            if (t >= kMarca) {
                Tracar(q, Marca::Efeito, x0, 0.22f, x0, 0.98f);
                Tracar(q, Marca::Efeito, x1, 0.22f, x1, 0.98f);
                q.rotulos.push_back({"max", meioDela, 0.2f});
            }
            if (t >= kChega && t < kCorta) {
                const float topo = 0.98f - 0.76f * Fase(t, kChega, kCorta);
                Tracar(q, Marca::Efeito, x0, topo, x1, topo);
            }
            if (t >= kCorta) Tracar(q, Marca::Efeito, meioDela, 0.22f, meioDela, 0.92f);
            q.pontos.push_back({Marca::Aluno, 0.3f + (meioDela - 0.3f) * Fase(t, kMarca, kChega), 0.84f});
            return q;
        }

        Quadro PreviaDoBootstrap(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.7f;
            constexpr float kGasta = 0.7f;
            constexpr float kVolta = 1.3f;
            constexpr float kChega = 2.2f;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            // A amostra some no gasto.
            for (std::size_t i = 0; i < CampoCheio().size(); ++i) {
                if (t >= kGasta && Bootstrap::NaAmostra(i)) continue;
                q.pontos.push_back({Marca::TiroDoProfessor, CampoCheio()[i].first, CampoCheio()[i].second});
            }
            // A urna: a sorteada sai, e e devolvida.
            Retangulo(q, Marca::Efeito, kX - 0.16f, kY + 0.09f, kX + 0.16f, kY + 0.21f);
            for (int k = 0; k < Bootstrap::kACada; ++k) {
                const float bx = kX + 0.075f * (static_cast<float>(k) - 0.5f * static_cast<float>(Bootstrap::kACada - 1));
                constexpr float kBy = kY + 0.15f;
                if (k < Bootstrap::kACada - 1 || t < kGasta) {
                    q.pontos.push_back({Marca::Estrela, bx, kBy});
                    continue;
                }
                if (t < kVolta) continue;
                // O arco da volta, por fora do aluno.
                const float u = Fase(t, kVolta, kChega);
                const float a = Math::Pi * (0.5f - u);
                const float x = bx + 0.16f * std::cos(a) * (u < 1.0f ? 1.0f : 0.0f);
                const float y = kBy - 0.34f * (1.0f - u);
                q.pontos.push_back({Marca::Estrela, x, y});
                if (u < 1.0f) Seta(q, Marca::Efeito, x + 0.03f, y - 0.05f, x + 0.03f, y + 0.05f);
            }
            if (t >= kVolta) q.rotulos.push_back({"com reposição", 0.8f, kY - 0.04f});
            q.pontos.push_back({Marca::Aluno, kX, kY});
            return q;
        }

        Quadro PreviaDaAmostragem(const float t) {
            Quadro q;
            constexpr float kX = 0.5f;
            constexpr float kY = 0.84f;
            constexpr float kProfY = 0.12f;
            constexpr float kPrimeiro = 0.3f;
            constexpr float kEntre = 0.2f;
            constexpr float kSolta = 2.0f;
            constexpr float kVoa = 0.7f;
            constexpr int kNaAmostra = 8;
            q.pontos.push_back({Marca::Professor, 0.5f, kProfY});
            // Os mais perto do aluno entram na amostra, um de cada vez; ao soltar, eles viram Duvidas.
            std::vector<std::pair<float, float>> tiros = CampoCheio();
            std::sort(tiros.begin(), tiros.end(), [](const auto& a, const auto& b) {
                return std::hypot(a.first - kX, (a.second - kY) / kAspecto) < std::hypot(b.first - kX, (b.second - kY) / kAspecto);
            });
            const int marcados = std::clamp(static_cast<int>(std::floor((t - kPrimeiro) / kEntre)) + 1, 0, kNaAmostra);
            for (std::size_t k = 0; k < tiros.size(); ++k) {
                const auto& [x, y] = tiros[k];
                const bool naAmostra = static_cast<int>(k) < marcados;
                if (naAmostra && t >= kSolta) {
                    const float u = Fase(t, kSolta, kSolta + kVoa);
                    if (u < 1.0f) q.pontos.push_back({Marca::Duvida, x + (0.5f - x) * u, y + (kProfY + 0.05f - y) * u});
                    continue;
                }
                q.pontos.push_back({Marca::TiroDoProfessor, x, y});
                if (naAmostra) Onda(q, x, y, 0.024f, Marca::Efeito);
            }
            if (marcados > 0 && t < kSolta + kVoa) q.rotulos.push_back({"n = " + std::to_string(marcados), kX + 0.17f, kY});
            Focar(q, kX, kY, t < kSolta);
            return q;
        }
    }
}
