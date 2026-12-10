//
// O exame do Arroyo: o caixeiro viajante.
//

#include "Caixeiro.h"

#include <algorithm>
#include <limits>

namespace Caixeiro {

    namespace {
        float PertoDe(const Vector2& p, const std::vector<Vector2>& cidades, const int fora) {
            float perto = 1.0e9f;
            for (size_t k = 0; k < cidades.size(); ++k) {
                if (static_cast<int>(k) == fora) continue;
                perto = std::min(perto, (p - cidades[k]).Length());
            }
            return perto;
        }

        float Cruz(const Vector2& o, const Vector2& a, const Vector2& b) {
            return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x);
        }
    }

    std::vector<Vector2> Cidades(Variacao::Sorteio& s, const int n, const float x, const float y,
                                 const float largura, const float altura) {
        std::vector<Vector2> c;
        // Longe umas das outras: ate 40 sorteios por cidade, ficando com o que mais se afasta.
        const float minima = std::min(largura, altura) / 3.0f;
        for (int k = 0; k < n; ++k) {
            Vector2 melhor;
            float folga = -1.0f;
            for (int tentativa = 0; tentativa < 40; ++tentativa) {
                const Vector2 p(x + s.Real(0.0f, largura), y + s.Real(0.0f, altura));
                const float perto = PertoDe(p, c, -1);
                if (perto > folga) { folga = perto; melhor = p; }
                if (perto >= minima) break;
            }
            c.push_back(melhor);
        }
        return c;
    }

    Vector2 LugarNovo(Variacao::Sorteio& s, const std::vector<Vector2>& cidades, const int fora, const float x,
                      const float y, const float largura, const float altura) {
        Vector2 melhor(x + largura / 2.0f, y + altura / 2.0f);
        float folga = -1.0f;
        for (int tentativa = 0; tentativa < 24; ++tentativa) {
            const Vector2 p(x + s.Real(0.0f, largura), y + s.Real(0.0f, altura));
            const float perto = PertoDe(p, cidades, fora);
            if (perto > folga) { folga = perto; melhor = p; }
        }
        return melhor;
    }

    float Comprimento(const std::vector<Vector2>& cidades, const std::vector<int>& rota) {
        if (rota.size() < 2) return 0.0f;
        float total = 0.0f;
        for (size_t i = 0; i < rota.size(); ++i) {
            const Vector2& a = cidades[static_cast<size_t>(rota[i])];
            const Vector2& b = cidades[static_cast<size_t>(rota[(i + 1) % rota.size()])];
            total += (b - a).Length();
        }
        return total;
    }

    std::vector<int> VizinhoMaisProximo(const std::vector<Vector2>& cidades, const int inicio) {
        const int n = static_cast<int>(cidades.size());
        std::vector<int> rota;
        if (n == 0) return rota;
        std::vector<bool> visitada(static_cast<size_t>(n), false);
        int aqui = std::clamp(inicio, 0, n - 1);
        for (int k = 0; k < n; ++k) {
            rota.push_back(aqui);
            visitada[static_cast<size_t>(aqui)] = true;
            int proxima = -1;
            float perto = std::numeric_limits<float>::max();
            for (int c = 0; c < n; ++c) {
                if (visitada[static_cast<size_t>(c)]) continue;
                const float d = (cidades[static_cast<size_t>(c)] - cidades[static_cast<size_t>(aqui)]).Length();
                if (d < perto) { perto = d; proxima = c; }
            }
            if (proxima < 0) break;
            aqui = proxima;
        }
        return rota;
    }

    std::vector<Troca> Melhoras(const std::vector<Vector2>& cidades, const std::vector<int>& rota) {
        std::vector<Troca> trocas;
        const int n = static_cast<int>(rota.size());
        if (n < 4) return trocas;
        auto at = [&](const int k) { return cidades[static_cast<size_t>(rota[static_cast<size_t>((k % n + n) % n)])]; };
        for (int i = 0; i < n - 1; ++i) {
            for (int j = i + 2; j < n; ++j) {
                if (i == 0 && j == n - 1) continue;   // as duas arestas se tocam
                const float antes = (at(i + 1) - at(i)).Length() + (at(j + 1) - at(j)).Length();
                const float depois = (at(j) - at(i)).Length() + (at(j + 1) - at(i + 1)).Length();
                if (antes - depois > kGanhoMinimo) trocas.push_back({i, j, antes - depois});
            }
        }
        return trocas;
    }

    void Aplicar(std::vector<int>& rota, const Troca& t) {
        if (t.i < 0 || t.j >= static_cast<int>(rota.size()) || t.i + 1 > t.j) return;
        std::reverse(rota.begin() + t.i + 1, rota.begin() + t.j + 1);
    }

    bool Cruzam(const Vector2& a, const Vector2& b, const Vector2& c, const Vector2& d, Vector2* onde) {
        const float d1 = Cruz(c, d, a);
        const float d2 = Cruz(c, d, b);
        const float d3 = Cruz(a, b, c);
        const float d4 = Cruz(a, b, d);
        if (((d1 > 0.0f && d2 < 0.0f) || (d1 < 0.0f && d2 > 0.0f)) && ((d3 > 0.0f && d4 < 0.0f) || (d3 < 0.0f && d4 > 0.0f))) {
            if (onde) {
                const float t = d1 / (d1 - d2);
                *onde = a + (b - a) * t;
            }
            return true;
        }
        return false;
    }

    int OndeInserir(const std::vector<Vector2>& cidades, const std::vector<int>& rota, const int nova) {
        if (rota.size() < 2) return static_cast<int>(rota.size());
        const Vector2& p = cidades[static_cast<size_t>(nova)];
        int melhor = 1;
        float menor = std::numeric_limits<float>::max();
        for (size_t k = 0; k < rota.size(); ++k) {
            const Vector2& a = cidades[static_cast<size_t>(rota[k])];
            const Vector2& b = cidades[static_cast<size_t>(rota[(k + 1) % rota.size()])];
            const float custo = (p - a).Length() + (b - p).Length() - (b - a).Length();
            if (custo < menor) {
                menor = custo;
                melhor = static_cast<int>(k) + 1;
            }
        }
        return melhor;
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.cidades = 8;
        d.caixeiros = 3;
        d.velocidade = 260.0f;
        d.porTroca = 0.8f;
        d.porAresta = 0.24f;
        return d;
    }
}
