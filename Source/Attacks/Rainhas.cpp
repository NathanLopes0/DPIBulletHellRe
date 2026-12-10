//
// A fase 3 do Arroyo: o backtracking das N rainhas, no campo inteiro.
//

#include "Rainhas.h"

#include <cmath>
#include <cstdlib>
#include <numeric>

namespace Rainhas {

    bool Ataca(const int l1, const int c1, const int l2, const int c2) {
        return l1 == l2 || c1 == c2 || std::abs(l1 - l2) == std::abs(c1 - c2);
    }

    std::vector<Passo> Busca(const std::vector<std::vector<int>>& ordens, const int limite, bool* achou) {
        const int n = static_cast<int>(ordens.size());
        std::vector<Passo> passos;
        std::vector<int> colunas;
        auto cabe = [&](const int linha, const int coluna) {
            for (int l = 0; l < static_cast<int>(colunas.size()); ++l) {
                if (Ataca(l, colunas[static_cast<size_t>(l)], linha, coluna)) return false;
            }
            return true;
        };
        // Em profundidade, sem recursao: a pilha e o proprio vetor de colunas, e proxima[l] e a vez
        // da ordem da linha l que se tenta a seguir.
        std::vector<int> proxima(static_cast<size_t>(n) + 1, 0);
        int linha = 0;
        while (linha >= 0 && linha < n && static_cast<int>(passos.size()) < limite) {
            const auto& ordem = ordens[static_cast<size_t>(linha)];
            int k = proxima[static_cast<size_t>(linha)];
            while (k < n && !cabe(linha, ordem[static_cast<size_t>(k)])) ++k;
            if (k < n) {
                const int c = ordem[static_cast<size_t>(k)];
                colunas.push_back(c);
                passos.push_back({true, linha, c});
                proxima[static_cast<size_t>(linha)] = k + 1;
                ++linha;
                if (linha < n) proxima[static_cast<size_t>(linha)] = 0;
            } else {
                // Nao ha saida nesta linha: volta e tira a rainha de cima.
                proxima[static_cast<size_t>(linha)] = 0;
                --linha;
                if (linha < 0) break;
                passos.push_back({false, linha, colunas.back()});
                colunas.pop_back();
            }
        }
        if (achou) *achou = n > 0 && linha == n;
        return passos;
    }

    std::vector<int> NoTabuleiro(const std::vector<Passo>& busca, const int passos, const int n) {
        std::vector<int> col(static_cast<size_t>(n), -1);
        const int ate = std::min(passos, static_cast<int>(busca.size()));
        for (int i = 0; i < ate; ++i) {
            const Passo& p = busca[static_cast<size_t>(i)];
            if (p.linha >= 0 && p.linha < n) col[static_cast<size_t>(p.linha)] = p.coloca ? p.coluna : -1;
        }
        return col;
    }

    int Voltas(const std::vector<Passo>& busca, const int passos) {
        int v = 0;
        const int ate = std::min(passos, static_cast<int>(busca.size()));
        for (int i = 0; i < ate; ++i) if (!busca[static_cast<size_t>(i)].coloca) ++v;
        return v;
    }

    Procura Sortear(Variacao::Sorteio& s, const int n, const int minimo, const int maximo) {
        Procura melhor;
        melhor.n = n;
        int distancia = -1;
        for (int tentativa = 0; tentativa < 300; ++tentativa) {
            Procura p;
            p.n = n;
            for (int l = 0; l < n; ++l) {
                std::vector<int> ordem(static_cast<size_t>(n));
                std::iota(ordem.begin(), ordem.end(), 0);
                s.Embaralhar(ordem);
                p.ordens.push_back(std::move(ordem));
            }
            bool achou = false;
            p.passos = Busca(p.ordens, 4 * maximo, &achou);
            if (!achou) continue;
            const int tamanho = static_cast<int>(p.passos.size());
            if (tamanho >= minimo && tamanho <= maximo) return p;
            const int d = tamanho < minimo ? minimo - tamanho : tamanho - maximo;
            if (distancia < 0 || d < distancia) {
                distancia = d;
                melhor = std::move(p);
            }
        }
        if (distancia < 0) {
            // Nenhum sorteio achou: a ordem de sempre, que acha para todo n de 4 em diante.
            melhor.ordens.assign(static_cast<size_t>(n), std::vector<int>(static_cast<size_t>(n)));
            for (auto& o : melhor.ordens) std::iota(o.begin(), o.end(), 0);
            melhor.passos = Busca(melhor.ordens, 100000);
        }
        return melhor;
    }

    int SortearTamanho(Variacao::Sorteio& s) {
        return kTamanhos[static_cast<size_t>(s.Inteiro(0, static_cast<int>(kTamanhos.size()) - 1))];
    }

    Vector2 Lugar(const int linha, const int coluna, const int n, const float x, const float y, const float largura,
                  const float altura) {
        const float casaX = largura / static_cast<float>(n);
        const float casaY = altura / static_cast<float>(n);
        return Vector2(x + casaX * (static_cast<float>(coluna) + 0.5f), y + casaY * (static_cast<float>(linha) + 0.5f));
    }

    std::array<float, 8> Direcoes(const float larguraDaCasa, const float alturaDaCasa) {
        const float d = Math::ToDegrees(std::atan2(alturaDaCasa, larguraDaCasa));
        return {0.0f, d, 90.0f, 180.0f - d, 180.0f, 180.0f + d, 270.0f, 360.0f - d};
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.porPasso = 0.27f;
        d.aviso = 0.42f;
        d.entrePulsos = 2.1f;
        d.velocidade = 190.0f;
        return d;
    }
}
