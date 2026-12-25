//
// O desenho do fundo de cada batalha.
//

#include "CenasDoFundo.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <map>

#include "PincelDoFundo.h"

namespace CenasDoFundo {

namespace {
    using Pincel = PincelDoFundo;
    using Rgb = FundoDoCampo::Rgb;

    constexpr float kLargura = Pincel::kLargura;
    constexpr float kVolta = Pincel::kVolta;
    constexpr Rgb kAmarelo{255, 205, 110}, kVerde{150, 230, 160}, kCreme{255, 240, 220};

    /// Um numero de 0 a 1, sempre o mesmo para o mesmo 'n': nao mexe no sorteador do jogo.
    float Acaso(const int n) {
        const float s = std::sin(static_cast<float>(n) * 127.1f + 311.7f) * 43758.5453f;
        return s - std::floor(s);
    }
    float Suave(float t) {
        t = std::clamp(t, 0.0f, 1.0f);
        return t * t * (3.0f - 2.0f * t);
    }
    /// O resto da divisao, sempre positivo.
    float Resto(const float a, const float b) {
        const float r = std::fmod(a, b);
        return r < 0.0f ? r + b : r;
    }
    float F(const int i) { return static_cast<float>(i); }

    // INF 191: a lousa da primeira aula - o titulo, os bits, o computador e entrada, processamento e saida.
    void Lousa(const Pincel& p) {
        p.Caixa(24, 90, kLargura - 48, 590, 0.4f, {190, 140, 90});
        p.Escrita(90, 150, 11, 58, 0.34f, p.a);
        const int n = static_cast<int>(p.t) % 16;
        for (int i = 0; i < 4; ++i) {
            const bool aceso = ((n >> (3 - i)) & 1) != 0;
            p.Caixa(200.0f + 60.0f * F(i), 300, 48, 54, 0.32f, p.a);
            if (aceso) p.Cheia(212.0f + 60.0f * F(i), 312, 24, 30, 0.42f, p.b);
        }
        p.Caixa(730, 190, 260, 180, 0.34f, p.a);
        p.Linha(780, 410, 940, 410, 0.34f, p.a, 5);
        p.Caixa(345, 500, 220, 70, 0.34f, p.b);
        p.Seta(200, 536, 330, 536, 0.34f, p.a);
        p.Seta(580, 536, 710, 536, 0.34f, p.a);
        p.Disco(200.0f + Resto(p.t * 130.0f, 510.0f), 536, 9, 0.5f, p.b);
    }

    // INF 110: o programa que se escreve sozinho, e a chamada que abre caixa dentro de caixa.
    void Programa(const Pincel& p) {
        struct Linha { int recuo, letras; };
        constexpr std::array<Linha, 12> kPrograma{{{0, 19}, {0, 20}, {0, 12}, {1, 16}, {1, 9}, {1, 30}, {2, 15}, {3, 10}, {1, 1}, {1, 21}, {1, 9}, {0, 1}}};
        const float escrito = 4.0f + Resto(p.t * 4.0f, 13.0f);
        for (std::size_t i = 0; i < kPrograma.size(); ++i) {
            const auto n = static_cast<float>(i);
            const int letras = static_cast<int>(std::clamp(escrito - n, 0.0f, 1.0f) * F(kPrograma[i].letras));
            p.Escrita(70.0f + 38.0f * F(kPrograma[i].recuo), 160.0f + 42.0f * n, letras, 26, 0.36f, i == 5 || i == 6 ? p.b : p.a);
        }
        const int viva = static_cast<int>(Resto(p.t * 1.6f, 5.0f));
        for (int i = 0; i < 5; ++i) {
            p.Caixa(660.0f + 26.0f * F(i), 180.0f + 62.0f * F(i), 480.0f - 52.0f * F(i), 440.0f - 88.0f * F(i),
                    i == viva ? 0.42f : 0.24f, i == viva ? p.b : p.a);
        }
    }

    // INF 213: a busca desce a arvore binaria.
    void Arvore(const Pincel& p) {
        constexpr int kNos = 15;
        const auto nivel = [](const int i) { return i < 1 ? 0 : i < 3 ? 1 : i < 7 ? 2 : 3; };
        const auto x = [&](const int i) {
            const int n = nivel(i), primeiro = (1 << n) - 1;
            return kLargura * (0.03f + 0.94f * (F(i - primeiro) + 0.5f) / F(1 << n));
        };
        const auto y = [&](const int i) { return 130.0f + 125.0f * F(nivel(i)); };
        std::array<bool, kNos> noCaminho{};
        constexpr std::array<int, 4> kFolhas{10, 7, 13, 12};
        const float passo = Resto(p.t * 1.6f, 5.0f);
        for (int i = kFolhas[static_cast<std::size_t>(p.t * 1.6f / 5.0f) % kFolhas.size()]; i >= 0; i = i > 0 ? (i - 1) / 2 : -1) {
            noCaminho[static_cast<std::size_t>(i)] = true;
        }
        for (int i = 0; i < kNos; ++i) {
            const bool aceso = noCaminho[static_cast<std::size_t>(i)] && passo > F(nivel(i));
            const Rgb cor = aceso ? p.b : p.a;
            if (i > 0) p.Linha(x((i - 1) / 2), y((i - 1) / 2), x(i), y(i), aceso ? 0.45f : 0.22f, cor, aceso ? 5.0f : 3.0f);
            p.Disco(x(i), y(i), 26, aceso ? 0.35f : 0.12f, cor);
            p.Anel(x(i), y(i), 26, aceso ? 0.5f : 0.3f, cor, 3);
        }
        const float anda = Resto(p.t * 22.0f, 170.0f);
        for (int i = -1; i < 8; ++i) {
            const float de = F(i) * 170.0f + anda;
            p.Caixa(de, 640, 100, 50, 0.28f, p.a);
            p.Seta(de + 100.0f, 665, de + 166.0f, 665, 0.28f, p.a);
        }
    }

    // INF 250: as trilhas de uma placa, com os sinais correndo.
    void Placa(const Pincel& p) {
        constexpr float cx = kLargura / 2.0f, cy = 330.0f;
        p.Caixa(cx - 120.0f, cy - 120.0f, 240, 240, 0.5f, p.a);
        p.Cheia(cx - 90.0f, cy - 90.0f, 180, 180, 0.08f, p.a);
        for (int k = 0; k < 28; ++k) {
            const int lado = k / 7;
            const float dentro = F(k % 7 - 3) * 30.0f, fora = F(k % 7 - 3) * 62.0f;
            const float dobra = 210.0f + std::fabs(F(k % 7 - 3)) * 16.0f;
            // A trilha sai do lado direito; os outros tres lados sao ela virada.
            const auto virar = [&](const float a, const float b) -> SDL_FPoint {
                if (lado == 0) return {cx + a, cy + b};
                if (lado == 1) return {cx - a, cy + b};
                return {cx + b * 1.35f, lado == 2 ? cy + a : cy - a};
            };
            const float volta = dobra + std::fabs(fora - dentro);
            const std::array<SDL_FPoint, 4> q{virar(120, dentro), virar(dobra, dentro), virar(volta, fora),
                                              virar(volta + (lado < 2 ? 130.0f + 60.0f * Acaso(k) : 60.0f), fora)};
            float falta = Resto(p.t * 240.0f + Acaso(k + 50) * 1500.0f, 900.0f);
            for (std::size_t j = 0; j + 1 < q.size(); ++j) {
                p.Linha(q[j].x, q[j].y, q[j + 1].x, q[j + 1].y, 0.26f, p.a, 3);
                const float trecho = std::hypot(q[j + 1].x - q[j].x, q[j + 1].y - q[j].y);
                if (falta >= 0.0f && falta < trecho) {
                    const float f = falta / trecho;
                    p.Clarao(q[j].x + (q[j + 1].x - q[j].x) * f, q[j].y + (q[j + 1].y - q[j].y) * f, 26, 0.5f, p.b);
                }
                falta -= trecho;
            }
            p.Disco(q[3].x, q[3].y, 7, 0.3f, p.b);
        }
    }

    // INF 220: tres bancos em replica, com os registros indo de um para os outros.
    void Bancos(const Pincel& p) {
        const auto cilindro = [&p](const float x, const float y, const float r, const float h) {
            p.Elipse(x, y, r, r * 0.28f, 0.36f, p.a, 3);
            for (int d = 1; d < 4; ++d) p.Elipse(x, y + h * F(d) / 3.0f, r, r * 0.28f, 0.36f, p.a, 3, kVolta / 2.0f);
            p.Linha(x - r, y, x - r, y + h, 0.36f, p.a, 3);
            p.Linha(x + r, y, x + r, y + h, 0.36f, p.a, 3);
        };
        for (const float lado : {-1.0f, 1.0f}) {
            for (int i = 0; i < 9; ++i) {
                // Uma curva do banco do meio ate o do lado.
                const float f = Resto(F(i) / 9.0f + p.t * 0.16f, 1.0f), g = 1.0f - f;
                const float x = g * g * (600.0f + lado * 125.0f) + (2.0f * g * f + f * f) * (600.0f + lado * 350.0f);
                const float y = (g * g + 2.0f * g * f) * 290.0f + f * f * 375.0f;
                p.Cheia(x - 24.0f, y - 8.0f, 48, 16, 0.3f * std::sin(f * kVolta / 2.0f), p.b);
            }
        }
        cilindro(600, 200, 110, 160);
        cilindro(250, 420, 95, 140);
        cilindro(950, 420, 95, 140);
        for (int i = 0; i < 3; ++i) p.Escrita(420, 480.0f + 40.0f * F(i), i == 1 ? 32 : 7, 24, 0.3f, i == 1 ? p.a : p.b);
    }

    // INF 340: o lambda, com pedacos de codigo subindo em volta.
    void Lambda(const Pincel& p) {
        for (int c = 0; c < 6; ++c) {
            for (int i = 0; i < 6; ++i) {
                const float y = Resto(F(i) * 150.0f + 60.0f * F(c) - p.t * (10.0f + 9.0f * F(c % 3)), 900.0f) - 60.0f;
                p.Escrita(30.0f + 196.0f * F(c), y, 7 + (c * 5 + i * 3) % 7, 20.0f + 4.0f * F(c % 3), 0.24f, (c + i) % 4 != 0 ? p.a : p.b);
            }
        }
        constexpr float cx = kLargura / 2.0f, cy = 340.0f;
        p.Clarao(cx, cy, 280, 0.1f + 0.03f * std::sin(p.t * 1.2f), p.a);
        p.Linha(cx - 95.0f, cy - 150.0f, cx - 40.0f, cy - 150.0f, 0.34f, p.a, 20);
        p.Linha(cx - 40.0f, cy - 150.0f, cx + 105.0f, cy + 150.0f, 0.34f, p.a, 20);
        p.Linha(cx + 15.0f, cy - 35.0f, cx - 105.0f, cy + 150.0f, 0.34f, p.a, 20);
    }

    // INF 331: a hierarquia de Chomsky, um conjunto dentro do outro, e a fita que anda.
    void Chomsky(const Pincel& p) {
        const int viva = static_cast<int>(Resto(p.t, 4.0f));
        for (int i = 0; i < 4; ++i) {
            const float ry = 62.0f + 58.0f * F(i);
            p.Elipse(600, 520.0f - ry, 170.0f + 125.0f * F(i), ry, i == viva ? 0.45f : 0.24f, i == viva ? p.b : p.a, i == viva ? 5.0f : 3.0f);
        }
        const float anda = Resto(p.t * 50.0f, 64.0f);
        for (int i = 0; i < 21; ++i) p.Caixa(F(i) * 64.0f - anda, 610, 64, 60, 0.24f, p.a);
        p.Caixa(kLargura / 2.0f - 40.0f, 602, 80, 76, 0.5f, p.b);
    }

    // INF 420: a rede neural, com o sinal passando de camada em camada.
    void Rede(const Pincel& p) {
        constexpr std::array<int, 5> kCamadas{5, 7, 8, 7, 4};
        const auto x = [](const int c) { return 130.0f + 235.0f * F(c); };
        const auto y = [&](const int c, const int i) {
            return 345.0f + (F(i) - F(kCamadas[static_cast<std::size_t>(c)] - 1) / 2.0f) * 76.0f;
        };
        const float onda = Resto(p.t * 2.0f, 6.5f);
        const int vez = static_cast<int>(p.t * 2.0f / 6.5f);
        for (int c = 0; c < 5; ++c) {
            for (int i = 0; i < kCamadas[static_cast<std::size_t>(c)]; ++i) {
                const float forca = Acaso(vez * 97 + c * 13 + i), perto = std::max(0.0f, 1.0f - std::fabs(onda - F(c)) / 0.8f);
                for (int j = 0; c < 4 && j < kCamadas[static_cast<std::size_t>(c) + 1]; ++j) {
                    const float peso = Acaso(c * 100 + i * 10 + j), f = std::clamp(onda - F(c), 0.0f, 1.0f);
                    const float x0 = x(c), y0 = y(c, i), x1 = x(c + 1), y1 = y(c + 1, j);
                    p.Linha(x0, y0, x1, y1, 0.08f + 0.14f * peso * peso, p.a);
                    if (f > 0.0f && f < 1.0f && forca * peso > 0.38f) p.Linha(x0, y0, x0 + (x1 - x0) * f, y0 + (y1 - y0) * f, 0.4f, p.b, 3);
                }
                p.Clarao(x(c), y(c, i), 48, 0.4f * forca * perto, p.b);
                p.Disco(x(c), y(c, i), 14, 0.3f + 0.3f * forca * perto, perto * forca > 0.3f ? p.b : p.a);
            }
        }
    }

    // INF 221: o quadro do time, com um cartao que anda de coluna em coluna.
    void Quadro(const Pincel& p) {
        constexpr std::array<Rgb, 4> kCores{{{255, 220, 110}, {140, 200, 255}, {255, 160, 170}, {150, 230, 160}}};
        constexpr std::array<int, 4> kCartoes{5, 3, 2, 4};
        const auto x = [](const int c) { return 48.0f + 278.0f * F(c); };
        const auto cartao = [&](const float cx, const float cy, const int k, const float luz) {
            const Rgb cor = kCores[static_cast<std::size_t>(k) % kCores.size()];
            p.Cheia(cx, cy, 112, 92, 0.17f * luz, cor);
            p.Escrita(cx + 12.0f, cy + 20.0f, 8, 18, 0.3f * luz, cor);
            p.Escrita(cx + 12.0f, cy + 48.0f, 5, 18, 0.3f * luz, cor);
        };
        for (int c = 0; c < 4; ++c) {
            p.Caixa(x(c), 130, 270, 550, 0.24f, p.b);
            p.Cheia(x(c), 130, 270, 46, 0.1f, p.b);
            for (int i = 0; i < kCartoes[static_cast<std::size_t>(c)]; ++i) {
                cartao(x(c) + 16.0f + 126.0f * F(i % 2), 196.0f + 112.0f * F(i / 2), c * 5 + i, 1.0f);
            }
        }
        const float passo = Resto(p.t * 0.7f, 3.0f), f = Suave((passo - std::floor(passo)) * 1.8f);
        cartao(x(static_cast<int>(passo)) + 142.0f + 278.0f * f, 420.0f - 70.0f * std::sin(f * kVolta / 2.0f), static_cast<int>(p.t * 0.7f / 3.0f), 1.5f);
    }

    // INF 321: tres janelas do navegador, com a pagina rolando.
    void Janelas(const Pincel& p) {
        struct Janela { float x, y, w, h; };
        constexpr std::array<Janela, 3> kJanelas{{{50, 140, 330, 380}, {425, 190, 350, 430}, {820, 140, 330, 380}}};
        for (std::size_t k = 0; k < kJanelas.size(); ++k) {
            const auto [x, y, w, h] = kJanelas[k];
            p.Cheia(x, y, w, h, 0.06f, p.a);
            p.Caixa(x, y, w, h, 0.34f, p.a);
            p.Cheia(x, y, w, 34, 0.16f, p.a);
            p.Disco(x + 18.0f, y + 17.0f, 6, 0.45f, {255, 110, 110});
            p.Disco(x + 38.0f, y + 17.0f, 6, 0.45f, kAmarelo);
            p.Disco(x + 58.0f, y + 17.0f, 6, 0.45f, kVerde);
            // As faixas da pagina entram por baixo e saem por cima, apagando nas pontas da janela.
            for (int i = 0; i < 4; ++i) {
                const float altura = h - 110.0f, dy = Resto(F(i) * altura / 4.0f - p.t * 22.0f, altura);
                const float luz = std::min({1.0f, dy / 40.0f, (altura - dy) / 40.0f});
                if (i % 2 == 0) p.Cheia(x + 20.0f, y + 48.0f + dy, w - 40.0f, 54, 0.16f * luz, p.b);
                else p.Escrita(x + 20.0f, y + 58.0f + dy, 26, 22, 0.28f * luz, p.a);
            }
        }
    }

    // INF 310: tres trancas de fios, com o que cada um carrega.
    void Fios(const Pincel& p) {
        const std::array<Rgb, 3> cores{p.a, p.b, kAmarelo};
        for (int g = 0; g < 3; ++g) {
            for (int k = 0; k < 3; ++k) {
                const auto y = [&](const float x) {
                    const float aberto = 31.0f + 24.0f * std::sin(x * 0.0042f + F(g) * 1.9f - p.t * 0.35f);
                    return 200.0f + 170.0f * F(g) + aberto * std::sin(x * 0.012f - p.t * 0.9f + F(k) * kVolta / 3.0f + F(g));
                };
                const Rgb cor = cores[static_cast<std::size_t>(k)];
                for (float x = 0.0f; x < kLargura; x += 30.0f) p.Linha(x, y(x), x + 30.0f, y(x + 30.0f), 0.3f, cor, 5);
                const float carga = Resto(p.t * (90.0f + 25.0f * F(k)) + 400.0f * F(k) + 230.0f * F(g), kLargura);
                p.Clarao(carga, y(carga), 34, 0.45f, cor);
            }
        }
    }

    // TCC: as paginas do trabalho sobem, com a revisao marcada.
    void Paginas(const Pincel& p) {
        for (int i = 0; i < 7; ++i) {
            const float x = 20.0f + 168.0f * F(i), y = Resto(Acaso(i * 5 + 2) * 1000.0f - p.t * (16.0f + 9.0f * Acaso(i)), 1000.0f) - 260.0f;
            p.Cheia(x, y, 150, 230, 0.08f, p.a);
            p.Caixa(x, y, 150, 230, 0.28f, p.a);
            for (int l = 0; l < 7; ++l) p.Escrita(x + 18.0f, y + 24.0f + 28.0f * F(l), l % 3 == 2 ? 7 : 12, 18, 0.26f, p.a);
            if (i % 3 == 0) p.Elipse(x + 75.0f, y + 98.0f, 52, 44, 0.5f, p.b, 4, kVolta * std::clamp(Resto(p.t * 0.8f + F(i), 4.0f), 0.0f, 1.0f));
            if (i % 3 == 2) p.Linha(x + 18.0f, y + 108.0f, x + 132.0f, y + 108.0f, 0.5f, p.b, 4);
        }
    }

    // INF 332: as barras sendo ordenadas e as curvas de complexidade.
    void Ordenacao(const Pincel& p) {
        constexpr int kBarras = 24;
        // Cada barra vai do lugar embaralhado dela para o certo, uma depois da outra, e tudo recomeca.
        const float andamento = Resto(p.t * 0.28f, 1.3f);
        for (int i = 0; i < kBarras; ++i) {
            const int de = (i * 7 + 5) % kBarras;
            const float f = Suave(andamento * 5.0f - 4.0f * F(i) / kBarras);
            const float altura = 11.5f * F(i + 1), x = 50.0f + 46.0f * (F(de) + F(i - de) * f);
            const bool andando = f > 0.0f && f < 1.0f;
            p.Cheia(x, 690.0f - altura, 36, altura, andando ? 0.34f : 0.17f, andando ? p.b : p.a);
        }
        const float ate = Suave(Resto(p.t * 0.4f, 1.6f));
        for (int c = 0; c < 4; ++c) {
            const auto custo = [c](const float u) {
                return c == 0 ? (std::exp2(u * 9.0f) - 1.0f) / 60.0f : c == 1 ? 1.9f * u * u : c == 2 ? u * (0.35f + 0.45f * u) : 0.3f * u;
            };
            for (int i = 0; i < static_cast<int>(30.0f * ate); ++i) {
                const float u = F(i) / 30.0f, v = F(i + 1) / 30.0f;
                if (custo(v) > 1.0f) break;
                p.Linha(110.0f + 940.0f * u, 400.0f - 260.0f * custo(u), 110.0f + 940.0f * v, 400.0f - 260.0f * custo(v), 0.36f, c < 2 ? p.b : p.a, 4);
            }
        }
    }

    // INF 451: os quadros da memoria, com as paginas entrando e saindo.
    void Memoria(const Pincel& p) {
        const std::array<Rgb, 4> donos{p.a, p.b, {255, 180, 110}, {140, 170, 255}};
        for (int i = 0; i < 12 * 22; ++i) {
            const float x = 46.0f + 50.5f * F(i % 22), y = 120.0f + 46.0f * F(i / 22), vida = p.t * 0.5f + Acaso(i) * 6.0f;
            const int dono = static_cast<int>(Acaso(i * 3 + static_cast<int>(vida / 6.0f)) * 5.0f);
            if (dono >= 4) continue;
            const float chegou = std::max(0.0f, 1.0f - Resto(vida, 6.0f) * 1.5f);
            p.Cheia(x, y, 44, 40, 0.13f + 0.3f * chegou, donos[static_cast<std::size_t>(dono)]);
        }
    }

    // INF 425: o histograma cresce e a curva aparece por cima.
    void Histograma(const Pincel& p) {
        constexpr int kColunas = 26;
        const auto curva = [](const float u) {
            const float a = (u - 0.36f) / 0.13f, b = (u - 0.72f) / 0.09f;
            return 430.0f * (0.82f * std::exp(-a * a / 2.0f) + 0.6f * std::exp(-b * b / 2.0f));
        };
        const float cresceu = Suave(0.3f + Resto(p.t * 0.35f, 1.6f));
        for (int i = 0; i < kColunas; ++i) {
            const float u = (F(i) + 0.5f) / kColunas, altura = curva(u) * (0.82f + 0.36f * Acaso(i)) * cresceu;
            p.Cheia(46.0f + 42.8f * F(i), 680.0f - altura, 37, altura, 0.2f, u > 0.56f ? p.b : p.a);
        }
        for (int i = 0; i < 40; ++i) {
            const float u = F(i) / 40.0f, v = F(i + 1) / 40.0f;
            p.Linha(46.0f + 1110.0f * u, 674.0f - curva(u) * cresceu, 46.0f + 1110.0f * v, 674.0f - curva(v) * cresceu, 0.4f, kCreme, 4);
        }
    }

    // INF 429: o olho em pixels e a janela da convolucao que o varre.
    void Olho(const Pincel& p) {
        constexpr int kColunas = 22, kLinhas = 12;
        constexpr float kLado = 42.0f, x0 = (kLargura - kColunas * kLado) / 2.0f, y0 = 130.0f;
        const int lido = static_cast<int>(Resto(p.t * 24.0f, static_cast<float>((kColunas - 2) * (kLinhas - 2))));
        for (int i = 0; i < kColunas * kLinhas; ++i) {
            const int c = i % kColunas, l = i / kColunas;
            const float u = (F(c) + 0.5f) / (kColunas / 2.0f) - 1.0f, v = (F(l) + 0.5f) / (kLinhas / 2.0f) - 1.0f;
            const float doMeio = std::hypot(2.0f * u, 1.05f * v);
            if (std::fabs(v) >= 0.95f * (1.0f - u * u) || doMeio < 0.36f) continue;   // fora do olho, ou a pupila
            const bool iris = doMeio < 0.78f;
            p.Cheia(x0 + kLado * F(c), y0 + kLado * F(l), kLado - 3.0f, kLado - 3.0f, iris ? 0.16f : 0.22f, iris ? p.b : p.a);
        }
        p.Caixa(x0 + kLado * F(lido % (kColunas - 2)), y0 + kLado * F(lido / (kColunas - 2)), 3.0f * kLado, 3.0f * kLado, 0.7f, p.b);
    }

    // INF 491: a arvore das especies e as colunas do alinhamento.
    void Alinhamento(const Pincel& p) {
        const std::array<Rgb, 4> bases{kAmarelo, kVerde, p.a, p.b};
        const float anda = p.t * 30.0f;
        for (int c = 0; c < 18; ++c) {
            const int id = c + static_cast<int>(anda / 42.0f);
            const float x = 480.0f + 42.0f * F(c) - Resto(anda, 42.0f);
            const auto base = static_cast<std::size_t>(Acaso(id * 5) * 4.0f);
            const bool iguais = Acaso(id * 7) < 0.55f;
            if (iguais) p.Cheia(x - 19.0f, 140, 38, 512, 0.1f, bases[base]);
            for (int l = 0; l < 8; ++l) {
                const std::size_t esta = iguais ? base : static_cast<std::size_t>(Acaso(id * 31 + l * 3) * 4.0f);
                p.Cheia(x - 9.0f, 160.0f + 64.0f * F(l), 18, 24, iguais ? 0.32f : 0.18f, bases[esta]);
            }
        }
        std::array<float, 15> y{};
        for (std::size_t l = 0; l < 8; ++l) y[7 + l] = 172.0f + 64.0f * static_cast<float>(l);
        for (std::size_t i = 7; i-- > 0;) y[i] = (y[2 * i + 1] + y[2 * i + 2]) / 2.0f;
        p.Linha(40, y[0], 80, y[0], 0.36f, p.a, 4);
        for (std::size_t i = 0; i < 7; ++i) {
            const float x = 80.0f + 110.0f * (i < 1 ? 0.0f : i < 3 ? 1.0f : 2.0f);
            for (const std::size_t filho : {2 * i + 1, 2 * i + 2}) {
                p.Linha(x, y[i], x, y[filho], 0.36f, p.a, 4);
                p.Linha(x, y[filho], x + 115.0f, y[filho], 0.36f, p.a, 4);
            }
        }
    }

    // INF 281: as caixas que chegam e enchem os caixotes (o empacotamento).
    void Empacotamento(const Pincel& p) {
        const std::array<Rgb, 4> cores{p.a, p.b, {150, 205, 255}, kVerde};
        constexpr int kPorCaixote = 6;
        const float vez = Resto(p.t * 2.2f, 3.0f * kPorCaixote + 6.0f);
        for (int g = 0; g < 3; ++g) {
            const float x = 100.0f + 360.0f * F(g);
            p.Linha(x, 250, x, 660, 0.42f, p.a, 6);
            p.Linha(x + 280.0f, 250, x + 280.0f, 660, 0.42f, p.a, 6);
            p.Linha(x, 660, x + 280.0f, 660, 0.42f, p.a, 6);
            for (int i = 0; i < kPorCaixote; ++i) {
                // Tres andares de duas caixas, que juntas ocupam a largura toda.
                const float f = std::clamp(vez - F(g * kPorCaixote + i), 0.0f, 1.0f);
                const float corte = 90.0f + 100.0f * Acaso(g * 10 + i / 2);
                const float cx = i % 2 == 0 ? x + 8.0f : x + corte + 4.0f, w = i % 2 == 0 ? corte - 8.0f : 268.0f - corte;
                const float cy = 536.0f - 124.0f * F(i / 2) - 260.0f * (1.0f - Suave(f));
                p.Cheia(cx, cy, w, 116, 0.24f * std::min(1.0f, f * 3.0f), cores[static_cast<std::size_t>(g + i) % cores.size()]);
            }
        }
    }

    // INF 216: a fase de plataforma, em tres camadas que andam em velocidades diferentes.
    void Plataforma(const Pincel& p) {
        p.Clarao(960, 210, 150, 0.2f, {255, 240, 200});
        p.Disco(960, 210, 56, 0.4f, {255, 240, 200});
        constexpr std::array<Rgb, 3> kCamadas{{{70, 60, 130}, {47, 40, 89}, {24, 20, 48}}};
        for (std::size_t c = 0; c < kCamadas.size(); ++c) {
            const auto n = static_cast<float>(c);
            for (float x = 0.0f; x < kLargura; x += 24.0f) {
                const float onde = x + p.t * (8.0f + 20.0f * n);
                const float altura = 190.0f - 60.0f * n + (80.0f - 28.0f * n) * std::sin(onde * (0.006f + 0.003f * n) + 2.0f * n);
                p.Cheia(x, Pincel::kAltura - altura, 24, altura, 0.8f, kCamadas[c]);
            }
        }
        const float anda = p.t * 60.0f;
        for (int i = 0; i < 6; ++i) {
            const int id = i + static_cast<int>(anda / 300.0f);
            const float x = 300.0f * F(i) - Resto(anda, 300.0f), y = 280.0f + 150.0f * Acaso(id * 3);
            p.Cheia(x, y, 160, 32, 0.34f, p.a);
            p.Cheia(x, y, 160, 9, 0.5f, p.b);
            for (int j = 0; j < 3; ++j) p.Disco(x + 40.0f + 40.0f * F(j), y - 34.0f, 9, 0.5f, kAmarelo);
        }
    }
}

const Cena* Da(const std::string& codigo) {
    static const std::map<std::string, Cena> cenas{
        {"INF191", {{{20, 36, 37}, {8, 13, 17}}, {215, 235, 220}, {255, 225, 140}, Lousa}},
        {"INF110", {{{25, 28, 48}, {10, 10, 21}}, {120, 190, 255}, {255, 180, 110}, Programa}},
        {"INF213", {{{18, 32, 38}, {8, 12, 18}}, {110, 220, 160}, {255, 215, 110}, Arvore}},
        {"INF250", {{{14, 35, 36}, {7, 13, 16}}, {90, 225, 160}, {240, 210, 110}, Placa}},
        {"INF220", {{{19, 29, 52}, {8, 11, 22}}, {110, 170, 255}, {130, 235, 200}, Bancos}},
        {"INF340", {{{19, 34, 37}, {8, 12, 19}}, {140, 235, 170}, {200, 170, 255}, Lambda}},
        {"INF331", {{{32, 29, 32}, {12, 11, 16}}, {255, 210, 110}, {150, 200, 255}, Chomsky}},
        {"INF420", {{{31, 25, 54}, {11, 9, 22}}, {185, 140, 255}, {120, 225, 255}, Rede}},
        {"INF221", {{{30, 31, 44}, {11, 12, 20}}, {255, 220, 110}, {140, 200, 255}, Quadro}},
        {"INF321", {{{30, 26, 52}, {11, 10, 22}}, {190, 155, 255}, {255, 160, 190}, Janelas}},
        {"INF310", {{{34, 25, 38}, {12, 10, 18}}, {255, 130, 140}, {120, 200, 255}, Fios}},
        {"TCC", {{{32, 26, 36}, {12, 10, 16}}, {235, 215, 180}, {240, 110, 110}, Paginas}},
        {"INF332", {{{20, 29, 46}, {9, 11, 20}}, {130, 205, 255}, {255, 200, 100}, Ordenacao}},
        {"INF451", {{{24, 31, 43}, {9, 12, 19}}, {170, 195, 225}, {120, 235, 150}, Memoria}},
        {"INF425", {{{34, 28, 32}, {12, 10, 17}}, {255, 170, 90}, {110, 205, 255}, Histograma}},
        {"INF429", {{{25, 32, 44}, {10, 12, 19}}, {140, 220, 235}, {255, 160, 200}, Olho}},
        {"INF491", {{{19, 31, 49}, {8, 11, 21}}, {100, 195, 255}, {255, 130, 175}, Alinhamento}},
        {"INF281", {{{31, 30, 38}, {12, 11, 18}}, {235, 175, 105}, {250, 215, 120}, Empacotamento}},
        {"INF216", {{{31, 28, 61}, {13, 13, 27}}, {150, 130, 255}, {110, 230, 190}, Plataforma}},
    };
    const auto it = cenas.find(codigo);
    return it == cenas.end() ? nullptr : &it->second;
}

}
