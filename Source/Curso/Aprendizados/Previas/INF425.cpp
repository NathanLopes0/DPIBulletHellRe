//
// As previas dos poderes da INF 425, o Daniel: a regressao, a PCA, o outlier, o k-medias e o histograma.
// As regras deles estao em Poderes/INF425.h.
//

#include "PreviasDosPoderes.h"

#include <algorithm>
#include <cmath>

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
            q.legenda = treinado ? "treinado, toda Dúvida vai onde ele vai estar" : "cada acerto treina o modelo";
            return q;
        }

        Quadro PreviaDaPca(const float t) {
            Quadro q;
            q.pontos.push_back({Marca::Professor, 0.5f, 0.12f});
            constexpr float kY = 0.8f;
            constexpr float kRapidez = 0.3f;
            constexpr float kLiga = 0.9f;
            constexpr float kDe = 0.2f;
            constexpr float kVai = 0.6f;
            // O aluno vai e volta de lado; achado o eixo, mais depressa.
            const auto onde = [&](const float s) {
                const float andou = kRapidez * (std::min(s, kLiga) + Pca::kFator * std::max(0.0f, s - kLiga));
                const float resto = std::fmod(andou, 2.0f * kVai);
                return kDe + (resto < kVai ? resto : 2.0f * kVai - resto);
            };
            const float x = onde(t);
            if (t < kLiga) {
                // Os passos dele sao os dados.
                for (float s = 0.0f; s < t - 0.05f; s += 0.12f) Circulo(q, Marca::Apagado, onde(s), kY, 0.008f, 6);
            } else {
                Seta(q, Marca::Efeito, x, kY, x + 0.12f, kY);
                Seta(q, Marca::Efeito, x, kY, x - 0.12f, kY);
                // A nuvem dos passos: a elipse esticada no eixo.
                constexpr int kLados = 18;
                float ax = x + 0.12f;
                float ay = kY;
                for (int k = 1; k <= kLados; ++k) {
                    const float a = Math::TwoPi * static_cast<float>(k) / static_cast<float>(kLados);
                    const float px = x + 0.12f * std::cos(a);
                    const float py = kY + 0.06f * std::sin(a);
                    Tracar(q, Marca::Apagado, ax, ay, px, py);
                    ax = px;
                    ay = py;
                }
                q.rotulos.push_back({"PC1", x + 0.17f, kY});
                q.rotulos.push_back({"1,6x", x, kY - 0.12f});
            }
            q.pontos.push_back({Marca::Aluno, x, kY});
            q.legenda = t < kLiga ? "andar num eixo só mostra a PC1" : "nela, 1,6 vez mais rápido, até parar ou virar";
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
            q.legenda = t < kLiga ? "a cada 15 s, você fica fora da curva" : "por 2,5 s, os tiros perto de você desviam";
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
            q.legenda = t < kJunta ? "a cada 12 s, os tiros em volta viram 3 grupos"
                                   : "cada grupo vira um tiro só, no centróide";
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
            q.legenda = t < kChega  ? "a coluna com mais tiros fica marcada"
                        : t < kCorta ? "fique 0,8 s dentro dela..."
                                     : "e ela é cortada: os tiros somem";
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
            q.legenda = t < kVolta ? "gastou: metade dos tiros some..." : "e o primeiro da prova volta para o bolso";
            return q;
        }
    }
}
