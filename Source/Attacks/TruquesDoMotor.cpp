//
// O que o motor do jogo faz com o proprio jogo (TruquesDoMotor.h).
//

#include "TruquesDoMotor.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numeric>

namespace TruquesDoMotor {

    using MotorDoJogo::Andante;
    using MotorDoJogo::Casa;

    namespace {
        constexpr float kMargemDaFila = 60.0f;

        float Suave(const float u) {
            const float s = std::clamp(u, 0.0f, 1.0f);
            return s * s * (3.0f - 2.0f * s);
        }

        int Sinal(const int x) { return x > 0 ? 1 : x < 0 ? -1 : 0; }

        int Longe(const Casa a, const Casa b) { return std::max(std::abs(a.coluna - b.coluna), std::abs(a.linha - b.linha)); }

        bool LongeDeTodos(const Casa k, const Casas& alunos) {
            return std::all_of(alunos.begin(), alunos.end(), [&](const Casa a) { return Longe(k, a) >= kDistanciaDoConvidado; });
        }
    }

    // ---- As copias em fila ----

    Fila FilaNova(const Campo& c, const float sentido, const int vida) {
        Fila f;
        const float largura = kEntreColunas * static_cast<float>(kColunasDaFila - 1);
        f.canto = Vector2(c.x + (c.w - largura) / 2.0f, c.y + kAltoDaFila);
        f.sentido = sentido < 0.0f ? -1.0f : 1.0f;
        f.vidas.fill(vida);
        return f;
    }

    Vector2 OndeNaFila(const Fila& f, const int k) {
        return f.canto + Vector2(kEntreColunas * static_cast<float>(k % kColunasDaFila), kEntreLinhas * static_cast<float>(k / kColunasDaFila));
    }

    int Restam(const Fila& f) {
        return static_cast<int>(std::count_if(f.vidas.begin(), f.vidas.end(), [](const int v) { return v > 0; }));
    }

    float PisoDaFila(const Campo& c) { return c.y + c.h * 0.62f; }

    void Marchar(Fila& f, const Campo& c) {
        bool naBorda = false;
        for (int k = 0; k < kNaFila; ++k) {
            if (f.vidas[static_cast<std::size_t>(k)] <= 0) continue;
            const float x = OndeNaFila(f, k).x + f.sentido * kPassoDaFila;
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
        std::vector<int> quem;
        for (int coluna = 0; coluna < kColunasDaFila; ++coluna) {
            for (int linha = kLinhasDaFila - 1; linha >= 0; --linha) {
                const int k = linha * kColunasDaFila + coluna;
                if (f.vidas[static_cast<std::size_t>(k)] <= 0) continue;
                quem.push_back(k);
                break;
            }
        }
        return quem.empty() ? -1 : quem[static_cast<std::size_t>(s.Inteiro(0, static_cast<int>(quem.size()) - 1))];
    }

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

    const char* NomeDa(const Peca p) {
        switch (p) {
            case Peca::Torre:  return "Torre";
            case Peca::Bispo:  return "Bispo";
            case Peca::Cavalo: return "Cavalo";
            case Peca::Rei:    return "Rei";
        }
        return "";
    }

    bool NaAreaDela(const Casa k, const Campo& c) {
        const int linhas = MotorDoJogo::Linhas(c);
        return k.coluna >= 1 && k.coluna < MotorDoJogo::Colunas(c) - 1 && k.linha >= 7 && k.linha <= linhas - 6;
    }

    bool CabeEm(const Casa k, const Casas& outras) {
        return std::none_of(outras.begin(), outras.end(), [&](const Casa o) { return Longe(k, o) < 4; });
    }

    Casa EntradaDa(const Casas& alunos, const Casas& outras, const Campo& c) {
        const int colunas = MotorDoJogo::Colunas(c);
        const bool naDireita = !alunos.empty() && alunos.front().coluna * 2 >= colunas;
        const Casa longe{naDireita ? 4 : colunas - 5, 8}, perto{colunas - 1 - longe.coluna, 8};
        // Do outro lado; se ele esta tomado, mais para o meio; e, sem lugar, do lado de quem joga.
        for (const Casa k : {longe, Casa{naDireita ? 9 : colunas - 10, 8}, perto}) {
            if (CabeEm(k, outras) && LongeDeTodos(k, alunos)) return k;
        }
        return longe;
    }

    Casa LanceDa(const Peca p, const Casa onde, const Casas& alunos, Variacao::Sorteio& s, const Campo& c) {
        if (alunos.empty()) return onde;
        const Casa aluno = alunos.front();
        std::vector<Casa> lances;
        const auto tentar = [&](const int dc, const int dl) {
            const Casa k{onde.coluna + dc, onde.linha + dl};
            if (NaAreaDela(k, c) && LongeDeTodos(k, alunos)) lances.push_back(k);
        };
        switch (p) {
            case Peca::Torre: {
                // De lado, ate a coluna de quem joga; em cima dela, de cima para baixo.
                const int para = Sinal(aluno.coluna - onde.coluna);
                if (para != 0) tentar(para * std::min(2, std::abs(aluno.coluna - onde.coluna)), 0);
                else tentar(0, s.Chance(0.5f) ? 1 : -1);
                break;
            }
            case Peca::Bispo:
                for (const int dc : {-2, 2}) {
                    for (const int dl : {-2, 2}) tentar(dc, dl);
                }
                break;
            case Peca::Cavalo:
                for (const int dc : {-2, -1, 1, 2}) {
                    for (const int dl : {-2, -1, 1, 2}) {
                        if (std::abs(dc) != std::abs(dl)) tentar(dc, dl);
                    }
                }
                break;
            case Peca::Rei:
                tentar(Sinal(aluno.coluna - onde.coluna), Sinal(aluno.linha - onde.linha));
                break;
        }
        if (lances.empty()) return onde;
        // Entre os lances que a peca tem, um dos dois que mais chegam perto.
        std::stable_sort(lances.begin(), lances.end(), [&](const Casa a, const Casa b) {
            const auto d = [&](const Casa k) { return std::abs(k.coluna - aluno.coluna) * 2 + std::abs(k.linha - aluno.linha); };
            return d(a) < d(b);
        });
        return lances[static_cast<std::size_t>(s.Inteiro(0, std::min<int>(1, static_cast<int>(lances.size()) - 1)))];
    }

    std::vector<Andante> AtaqueDa(const Peca p, const Casa onde) {
        std::vector<Andante> a;
        const auto para = [&](const int dc, const int dl, const int longe) {
            a.push_back(Andante{Casa{onde.coluna + dc * longe, onde.linha + dl * longe}, dc, dl});
        };
        switch (p) {
            case Peca::Torre:
                for (int k = 1; k <= 3; ++k) {
                    para(0, 1, k);
                    para(0, -1, k);
                    para(1, 0, k);
                    para(-1, 0, k);
                }
                break;
            case Peca::Bispo:
                for (int k = 1; k <= 2; ++k) {
                    for (const int dc : {-1, 1}) {
                        for (const int dl : {-1, 1}) para(dc, dl, k);
                    }
                }
                break;
            case Peca::Cavalo:
                for (const int dc : {-2, -1, 1, 2}) {
                    for (const int dl : {-2, -1, 1, 2}) {
                        if (std::abs(dc) != std::abs(dl)) para(dc, dl, 1);
                    }
                }
                break;
            case Peca::Rei:
                for (int dc = -1; dc <= 1; ++dc) {
                    for (int dl = -1; dl <= 1; ++dl) {
                        if (dc != 0 || dl != 0) para(dc, dl, 1);
                    }
                }
                break;
        }
        return a;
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
        constexpr std::array<Quadro, 10> kGiros = {{{26.3f, 0.0f}, {27.3f, -22.0f}, {29.6f, -22.0f}, {30.9f, 26.0f}, {32.4f, 26.0f},
                                                    {33.6f, -30.0f}, {34.6f, -30.0f}, {35.2f, -12.0f}, {39.4f, 360.0f}, {42.0f, 360.0f}}};
        if (te <= kGiros.front().em) return kGiros.front().graus;
        for (std::size_t k = 1; k < kGiros.size(); ++k) {
            if (te >= kGiros[k].em) continue;
            const Quadro &a = kGiros[k - 1], &b = kGiros[k];
            return a.graus + (b.graus - a.graus) * Suave((te - a.em) / (b.em - a.em));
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

    Vector2 CaindoPor(const Vector2 v, const float gira, const float dt) {
        const Vector2 depois = v + TelaInclinada::ParaBaixo(gira) * (kGravidade * dt);
        const float l = depois.Length();
        return l > kMaximaDaGota ? depois * (kMaximaDaGota / l) : depois;
    }

    Vector2 Escorregao(const float gira) {
        const Vector2 baixo = TelaInclinada::ParaBaixo(gira);
        // Com a tela direita ninguem escorrega: vale o quanto a gravidade saiu do lugar de sempre.
        const float saiu = std::min(1.0f, Vector2(baixo.x, baixo.y - 1.0f).Length() * 1.6f);
        return baixo * (kEscorrega * saiu);
    }

    // ---- bool jogando ----

    std::string ValorDoJogando(const float levou) {
        constexpr std::array<const char*, 6> kValores = {"true", "frue", "faue", "fale", "fals", "false"};
        const float u = std::clamp(levou, 0.0f, 1.0f) * static_cast<float>(kValores.size() - 1);
        return kValores[static_cast<std::size_t>(u)];
    }
}
