//
// O que o motor do jogo faz com o proprio jogo (TruquesDoMotor.h).
//

#include "TruquesDoMotor.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace TruquesDoMotor {

    namespace {
        constexpr float kMargemDaFila = 60.0f;

        float Suave(const float u) {
            const float s = std::clamp(u, 0.0f, 1.0f);
            return s * s * (3.0f - 2.0f * s);
        }
    }

    // ---- As copias em fila ----

    Fila FilaNova(const Campo& c, const float sentido, const int vida) {
        Fila f;
        const float largura = kEntreColunas * static_cast<float>(kColunasDaFila - 1);
        f.canto = Vector2(c.x + (c.w - largura) / 2.0f, c.y + kAltoDaFila);
        f.meio = c.x + c.w / 2.0f;
        f.sentido = sentido < 0.0f ? -1.0f : 1.0f;
        f.vidas.fill(vida);
        return f;
    }

    Vector2 OndeNaFila(const Fila& f, const int k) {
        const int linha = k / kColunasDaFila;
        const float x = f.canto.x + kEntreColunas * static_cast<float>(k % kColunasDaFila);
        return Vector2(linha % 2 == 0 ? x : 2.0f * f.meio - x, f.canto.y + kEntreLinhas * static_cast<float>(linha));
    }

    int Restam(const Fila& f) {
        return static_cast<int>(std::count_if(f.vidas.begin(), f.vidas.end(), [](const int v) { return v > 0; }));
    }

    float PisoDaFila(const Campo& c) { return c.y + c.h * 0.62f; }

    void Marchar(Fila& f, const Campo& c) {
        bool naBorda = false;
        for (int k = 0; k < kNaFila; ++k) {
            if (f.vidas[static_cast<std::size_t>(k)] <= 0) continue;
            // A de baixo anda ao contrario, e chega na borda dela no mesmo passo.
            const float anda = (k / kColunasDaFila) % 2 == 0 ? f.sentido : -f.sentido, x = OndeNaFila(f, k).x + anda * kPassoDaFila;
            naBorda |= x < c.x + kMargemDaFila || x > c.x + c.w - kMargemDaFila;
        }
        if (!naBorda) {
            f.canto.x += f.sentido * kPassoDaFila;
            return;
        }
        f.sentido = -f.sentido;
        const float maisBaixa = f.canto.y + kEntreLinhas * static_cast<float>(kLinhasDaFila - 1);
        f.canto.y += std::clamp(PisoDaFila(c) - maisBaixa, 0.0f, kDesceDaFila);
    }

    float EntrePassosDaFila(const Fila& f) {
        const float u = static_cast<float>(Restam(f)) / static_cast<float>(kNaFila);
        return 0.17f + 0.23f * u;
    }

    int QuemAtiraNaFila(const Fila& f, Variacao::Sorteio& s) {
        constexpr float kEmbaixo = 44.0f;
        const auto viva = [&](const int k) { return f.vidas[static_cast<std::size_t>(k)] > 0; };
        std::vector<int> quem;
        for (int k = 0; k < kNaFila; ++k) {
            if (!viva(k)) continue;
            const Vector2 aqui = OndeNaFila(f, k);
            bool tapada = false;
            for (int j = 0; j < kNaFila; ++j) {
                const Vector2 la = OndeNaFila(f, j);
                tapada |= viva(j) && la.y > aqui.y && std::fabs(la.x - aqui.x) < kEmbaixo;
            }
            if (!tapada) quem.push_back(k);
        }
        return quem.empty() ? -1 : quem[static_cast<std::size_t>(s.Inteiro(0, static_cast<int>(quem.size()) - 1))];
    }

    bool CabeOutraFila(const float te, const float acaba) { return te <= acaba - kFilaCabe; }

    // ---- Os professores ----

    std::vector<int> QuemVolta(const std::vector<float>& notas, const int quantos) {
        std::vector<int> ordem(notas.size());
        std::iota(ordem.begin(), ordem.end(), 0);
        std::sort(ordem.begin(), ordem.end(), [&](const int a, const int b) {
            const float na = notas[static_cast<std::size_t>(a)], nb = notas[static_cast<std::size_t>(b)];
            return na != nb ? na < nb : a > b;
        });
        ordem.resize(std::min(ordem.size(), static_cast<std::size_t>(std::max(0, quantos))));
        std::reverse(ordem.begin(), ordem.end());
        return ordem;
    }

    int CasasNoPico(const int pico) { return pico == 1 ? -MotorDoJogo::kCasasNoPico : MotorDoJogo::kCasasNoPico; }

    // ---- A perspectiva ----

    float TomboEm(const float te) { return kGrausDoTombo + (kGrausNoChao - kGrausDoTombo) * Suave((te - kCameraDesce) / kLevaParaDescer); }

    TelaInclinada::Pose PoseTombada(const float u, const Campo& c, const float graus) {
        TelaInclinada::Pose p;
        p.tomba = graus * Suave(u);
        p.pivo = Vector2(c.x + c.w / 2.0f, c.y + c.h);
        return p;
    }

    float ProximoVao(Variacao::Sorteio& s, const float anterior, const Campo& c) {
        const float folga = kVaoDosCubos / 2.0f + kCubo;
        const float de = std::max(c.x + folga, anterior - kDesvioDoVao), ate = std::min(c.x + c.w - folga, anterior + kDesvioDoVao);
        return de < ate ? s.Real(de, ate) : c.x + c.w / 2.0f;
    }

    std::vector<Vector2> FileiraDeCubos(const float vao, const Campo& c) {
        std::vector<Vector2> cubos;
        const float y = c.y - kCubo / 2.0f;
        // Dos dois lados do vao para fora: a beirada dele e sempre a de um cubo.
        for (const float lado : {-1.0f, 1.0f}) {
            for (float x = vao + lado * (kVaoDosCubos + kCubo) / 2.0f; x > c.x - kCubo / 2.0f && x < c.x + c.w + kCubo / 2.0f; x += lado * kCubo) {
                cubos.emplace_back(x, y);
            }
        }
        return cubos;
    }

    // ---- Nas maos dele ----

    float GiroEm(const float te) {
        struct Quadro {
            float em, graus;
        };
        // Desde que ele a pega.
        constexpr std::array<Quadro, 10> kGiros = {{{1.3f, 0.0f}, {2.3f, -22.0f}, {4.6f, -22.0f}, {5.9f, 26.0f}, {7.4f, 26.0f},
                                                    {8.6f, -30.0f}, {9.6f, -30.0f}, {10.2f, -12.0f}, {14.4f, 360.0f}, {17.0f, 360.0f}}};
        const float ha = te - kPegaEm;
        if (ha <= kGiros.front().em) return kGiros.front().graus;
        for (std::size_t k = 1; k < kGiros.size(); ++k) {
            if (ha >= kGiros[k].em) continue;
            const Quadro &a = kGiros[k - 1], &b = kGiros[k];
            return a.graus + (b.graus - a.graus) * Suave((ha - a.em) / (b.em - a.em));
        }
        return kGiros.back().graus;
    }

    TelaInclinada::Pose PoseNasMaos(const float u, const float gira, const float largura, const float altura) {
        const float s = Suave(u);
        TelaInclinada::Pose p;
        p.gira = gira;
        p.escala = 1.0f + (kEscalaNasMaos - 1.0f) * s;
        p.pivo = Vector2(largura / 2.0f, altura / 2.0f);
        p.leva = Vector2(0.0f, altura * 0.105f * s);
        return p;
    }

    Vector2 NasceAGota(Variacao::Sorteio& s, const float gira, const Campo& c) {
        const Vector2 baixo = TelaInclinada::ParaBaixo(gira), lado(-baixo.y, baixo.x);
        const Vector2 meio(c.x + c.w / 2.0f, c.y + c.h / 2.0f);
        const float larga = std::fabs(lado.x) * c.w + std::fabs(lado.y) * c.h;
        Vector2 p = meio + lado * s.Real(-larga / 2.0f, larga / 2.0f);
        // Contra a gravidade, ate a beirada do campo.
        float t = 4000.0f;
        if (baixo.x > 1e-3f) t = std::min(t, (p.x - c.x) / baixo.x);
        if (baixo.x < -1e-3f) t = std::min(t, (p.x - c.x - c.w) / baixo.x);
        if (baixo.y > 1e-3f) t = std::min(t, (p.y - c.y) / baixo.y);
        if (baixo.y < -1e-3f) t = std::min(t, (p.y - c.y - c.h) / baixo.y);
        p = p - baixo * t;
        return Vector2(std::clamp(p.x, c.x, c.x + c.w), std::clamp(p.y, c.y, c.y + c.h));
    }

    Vector2 CaindoPor(const Vector2 v, const float gira, const float dt, const float maxima) {
        const Vector2 depois = v + TelaInclinada::ParaBaixo(gira) * (kGravidade * dt);
        const float l = depois.Length();
        return l > maxima ? depois * (maxima / l) : depois;
    }

    Vector2 Escorregao(const float gira) {
        const Vector2 baixo = TelaInclinada::ParaBaixo(gira);
        // Com a tela direita ninguem escorrega: vale o quanto a gravidade saiu do lugar de sempre.
        const float saiu = std::min(1.0f, Vector2(baixo.x, baixo.y - 1.0f).Length() * 1.6f);
        return baixo * (kEscorrega * saiu);
    }

    Vector2 OndeClica(Variacao::Sorteio& s, const std::vector<Vector2>& alunos, const Campo& c) {
        constexpr float kFolga = 90.0f;
        Vector2 melhor(c.x + c.w / 2.0f, c.y + c.h / 2.0f);
        float maisLonge = -1.0f;
        for (int k = 0; k < 16; ++k) {
            const Vector2 p(s.Real(c.x + kFolga, c.x + c.w - kFolga), s.Real(c.y + kFolga, c.y + c.h - kFolga));
            float perto = 4000.0f;
            for (const Vector2& a : alunos) perto = std::min(perto, (a - p).Length());
            if (perto >= kLongeDoClique) return p;
            // Nenhum serve, com os dois alunos espalhados: o que ficou mais longe deles.
            if (perto > maisLonge) {
                maisLonge = perto;
                melhor = p;
            }
        }
        return melhor;
    }

    bool CabeOClique(const float em, const float acaba) { return em < acaba - 0.01f; }

    // ---- while (jogando) ----

    float GiroNoLaco(const float ha) { return 360.0f * Suave((ha - kComecaAGirar) / (kParaDeGirar - kComecaAGirar)); }

    // ---- bool jogando ----

    std::string ValorDoJogando(const float levou) {
        constexpr std::array<const char*, 6> kValores = {"true", "frue", "faue", "fale", "fals", "false"};
        const float u = std::clamp(levou, 0.0f, 1.0f) * static_cast<float>(kValores.size() - 1);
        return kValores[static_cast<std::size_t>(u)];
    }
}
