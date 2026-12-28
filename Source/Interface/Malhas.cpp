//
// Os solidos que ficam em pe sobre a tela inclinada (Malhas.h).
//

#include "Malhas.h"

#include <cmath>

namespace Malhas {

    namespace {
        struct Vetor {
            float x = 0.0f, y = 0.0f, h = 0.0f;
        };
        Vetor Menos(const Ponto3& a, const Ponto3& b) { return Vetor{a.p.x - b.p.x, a.p.y - b.p.y, a.h - b.h}; }
        float Escalar(const Vetor& a, const Vetor& b) { return a.x * b.x + a.y * b.y + a.h * b.h; }
        Vetor Cruz(const Vetor& a, const Vetor& b) {
            return Vetor{a.y * b.h - a.h * b.y, a.h * b.x - a.x * b.h, a.x * b.y - a.y * b.x};
        }

        /// O olho, no espaco da tela deitada: a kOlho px do pivo, no rumo de quem olha.
        Ponto3 Olho(const TelaInclinada::Pose& pose) {
            const float t = Math::ToRadians(pose.tomba);
            return Ponto3{pose.pivo + Vector2(0.0f, TelaInclinada::kOlho * Math::Sin(t)), TelaInclinada::kOlho * Math::Cos(t)};
        }

        /// As faces de quem tem os quatro cantos de uma ponta e, na mesma ordem, os quatro da outra.
        void FacesDeCaixa(Malha& m) {
            m.quantos = 8;
            m.faces = {{{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}}};
            m.quantasFaces = 6;
        }
    }

    Ponto3 Malha::Centro() const {
        Ponto3 c;
        for (int k = 0; k < quantos; ++k) {
            c.p += cantos[static_cast<std::size_t>(k)].p;
            c.h += cantos[static_cast<std::size_t>(k)].h;
        }
        const float n = static_cast<float>(quantos > 0 ? quantos : 1);
        return Ponto3{c.p * (1.0f / n), c.h / n};
    }

    Malha Caixa(const Vector2 centro, const float meio, const float altura, const float chao, const float gira) {
        const float g = Math::ToRadians(gira);
        const Vector2 u(Math::Cos(g) * meio, Math::Sin(g) * meio), v(-u.y, u.x);
        Malha m;
        for (std::size_t k = 0; k < 4; ++k) {
            const Vector2 p = centro + u * (k == 1 || k == 2 ? 1.0f : -1.0f) + v * (k >= 2 ? 1.0f : -1.0f);
            m.cantos[k] = Ponto3{p, chao};
            m.cantos[k + 4] = Ponto3{p, chao + altura};
        }
        FacesDeCaixa(m);
        return m;
    }

    Malha Tombando(const Vector2 pe, const float meio, const float de, const float ate, const Vector2 rumo, const float graus) {
        const float g = Math::ToRadians(graus), c = Math::Cos(g), s = Math::Sin(g);
        const Vector2 lado(-rumo.y, rumo.x);
        Malha m;
        for (std::size_t k = 0; k < 4; ++k) {
            // 'a' ao longo do tombo, contado da aresta em que ela gira; 'b' de lado.
            const float a = k == 1 || k == 2 ? 0.0f : -2.0f * meio, b = k >= 2 ? meio : -meio;
            const auto por = [&](const float z) {
                return Ponto3{pe + rumo * (meio + a * c + z * s) + lado * b, z * c - a * s};
            };
            m.cantos[k] = por(de);
            m.cantos[k + 4] = por(ate);
        }
        FacesDeCaixa(m);
        return m;
    }

    Malha Nave(const Vector2 onde, const float altura, const float tamanho, const float inclina) {
        const float g = Math::ToRadians(inclina), c = Math::Cos(g), s = Math::Sin(g);
        // De lado, para a frente (o bico) e para cima, em vezes o tamanho.
        constexpr std::array<std::array<float, 3>, 5> kCantos = {
            {{0.0f, 1.25f, 0.0f}, {-1.0f, -0.75f, 0.05f}, {0.0f, -0.55f, 0.55f}, {1.0f, -0.75f, 0.05f}, {0.0f, -0.55f, -0.2f}}};
        Malha m;
        for (std::size_t k = 0; k < kCantos.size(); ++k) {
            const float x = kCantos[k][0] * tamanho, h = kCantos[k][2] * tamanho;
            m.cantos[k] = Ponto3{onde + Vector2(x * c - h * s, kCantos[k][1] * tamanho), altura + x * s + h * c};
        }
        m.quantos = static_cast<int>(kCantos.size());
        m.faces = {{{0, 1, 2, 2}, {0, 2, 3, 3}, {0, 3, 4, 4}, {0, 4, 1, 1}, {1, 2, 3, 4}, {0, 0, 0, 0}}};
        m.quantasFaces = 5;
        return m;
    }

    std::vector<Face> Visiveis(const Malha& m, const TelaInclinada::Pose& pose) {
        const Ponto3 olho = Olho(pose), centro = m.Centro();
        std::vector<Face> faces;
        for (std::size_t f = 0; f < static_cast<std::size_t>(m.quantasFaces); ++f) {
            const auto canto = [&](const std::size_t k) -> const Ponto3& {
                return m.cantos[static_cast<std::size_t>(m.faces[f][k])];
            };
            Vetor n = Cruz(Menos(canto(1), canto(0)), Menos(canto(2), canto(0)));
            const float tamanho = std::sqrt(Escalar(n, n));
            if (tamanho < 1e-4f) continue;
            // Para fora, qualquer que seja a volta em que os cantos vieram.
            const float sinal = Escalar(n, Menos(canto(0), centro)) < 0.0f ? -1.0f / tamanho : 1.0f / tamanho;
            n = Vetor{n.x * sinal, n.y * sinal, n.h * sinal};
            if (Escalar(n, Menos(olho, canto(0))) <= 0.0f) continue;
            Face face;
            for (std::size_t k = 0; k < 4; ++k) face.cantos[k] = TelaInclinada::NaTela(canto(k).p, pose, canto(k).h).onde;
            face.luz = 0.38f * n.x * n.x + 0.62f * n.y * n.y + (n.h > 0.0f ? 1.0f : 0.25f) * n.h * n.h;
            faces.push_back(face);
        }
        return faces;
    }

    float Longe(const Ponto3& p, const TelaInclinada::Pose& pose) {
        const Vetor d = Menos(p, Olho(pose));
        return std::sqrt(Escalar(d, d));
    }

    float Longe(const Malha& m, const TelaInclinada::Pose& pose) { return Longe(m.Centro(), pose); }

    bool Cobre(const std::vector<Face>& faces, const Vector2 ponto) {
        for (const Face& f : faces) {
            // Dentro, ele fica do mesmo lado de todas as arestas.
            bool esquerda = false, direita = false;
            for (std::size_t k = 0; k < 4; ++k) {
                const Vector2 a = f.cantos[k], ab = f.cantos[(k + 1) % 4] - a, ap = ponto - a;
                const float lado = ab.x * ap.y - ab.y * ap.x;
                esquerda = esquerda || lado > 0.0f;
                direita = direita || lado < 0.0f;
            }
            if (esquerda != direita) return true;
        }
        return false;
    }
}
