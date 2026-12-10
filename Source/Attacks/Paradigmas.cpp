//
// A fase 2 do Arroyo: uma tecnica de projeto de algoritmos, sorteada por luta.
//

#include "Paradigmas.h"

#include <algorithm>
#include <climits>

namespace Paradigmas {

    Tecnica Sortear(Variacao::Sorteio& s) {
        return static_cast<Tecnica>(s.Inteiro(0, kTecnicas - 1));
    }

    std::string Titulo(const Tecnica t) {
        switch (t) {
            case Tecnica::Guloso: return "Guloso: o troco";
            case Tecnica::DivisaoEConquista: return "Divisão e conquista: o quicksort";
            case Tecnica::Dinamica: return "Programação dinâmica: a tabela";
        }
        return "";
    }

    // ---- Guloso ----

    const std::vector<std::vector<int>>& Sistemas() {
        static const std::vector<std::vector<int>> sistemas = {
            {100, 50, 25, 10, 5, 1},   // o real: o guloso acerta sempre
            {25, 10, 1},               // 30: o guloso da seis moedas; o otimo, tres de 10
            {9, 6, 1},                 // 12: o guloso da quatro; o otimo, duas de 6
            {4, 3, 1},                 // 6: o guloso da tres; o otimo, duas de 3
        };
        return sistemas;
    }

    namespace {
        /// A faixa de valores de cada sistema. Nem todo valor dela cabe na rodada: SortearTroco escolhe.
        std::pair<int, int> FaixaDo(const size_t sistema) {
            switch (sistema) {
                case 0: return {60, 395};
                case 1: return {30, 79};
                case 2: return {12, 44};
                default: return {6, 22};
            }
        }
    }

    Troco SortearTroco(Variacao::Sorteio& s, const int vez) {
        const auto& sistemas = Sistemas();
        const size_t qual = vez == 0 ? 0u : static_cast<size_t>(s.Inteiro(0, static_cast<int>(sistemas.size()) - 1));
        const auto [de, ate] = FaixaDo(qual);
        // Um valor cujas moedas cabem na rodada e, no sistema ruim, em que o guloso erra - e o que a
        // rodada quer mostrar. Vinte e quatro tentativas; sem sorte, o comeco da faixa, que cabe
        // sempre (e, nos ruins, ja e um valor em que o guloso erra).
        const auto cabe = [](const Troco& t) { return static_cast<int>(Guloso(t).size()) <= kMaximoDeMoedas; };
        const auto mostra = [qual](const Troco& t) { return qual == 0 || static_cast<int>(Guloso(t).size()) > Otimo(t); };
        Troco t{s.Inteiro(de, ate), sistemas[qual]};
        for (int tentativa = 0; tentativa < 24 && !(cabe(t) && mostra(t)); ++tentativa) t.valor = s.Inteiro(de, ate);
        if (!cabe(t) || !mostra(t)) t.valor = de;
        return t;
    }

    std::vector<int> Guloso(const Troco& t) {
        std::vector<int> dadas;
        int falta = t.valor;
        for (const int m : t.moedas) {
            while (m > 0 && falta >= m) {
                dadas.push_back(m);
                falta -= m;
            }
        }
        return dadas;
    }

    int Otimo(const Troco& t) {
        std::vector<int> menor(static_cast<size_t>(t.valor) + 1, INT_MAX);
        menor[0] = 0;
        for (int v = 1; v <= t.valor; ++v) {
            for (const int m : t.moedas) {
                if (m <= v && menor[static_cast<size_t>(v - m)] != INT_MAX) {
                    menor[static_cast<size_t>(v)] = std::min(menor[static_cast<size_t>(v)], menor[static_cast<size_t>(v - m)] + 1);
                }
            }
        }
        return menor[static_cast<size_t>(t.valor)] == INT_MAX ? -1 : menor[static_cast<size_t>(t.valor)];
    }

    std::string CaraDaMoeda(const int valor) {
        return "M" + std::to_string(valor);
    }

    float EscalaDaMoeda(const int valor) {
        if (valor >= 100) return 1.5f;
        if (valor >= 50) return 1.35f;
        if (valor >= 25) return 1.25f;
        if (valor >= 9) return 1.1f;
        if (valor >= 5) return 1.0f;
        if (valor >= 3) return 0.95f;
        return 0.85f;
    }

    // ---- Divisao e conquista ----

    Ordenacao Quicksort(Variacao::Sorteio& s, std::vector<int> valores) {
        Ordenacao o;
        o.inicio = valores;
        const int n = static_cast<int>(valores.size());
        std::vector<int> linha(static_cast<size_t>(n), 0);
        struct Tarefa {
            int lo = 0;
            int hi = 0;
        };
        std::vector<Tarefa> tarefas;
        if (n >= 2) tarefas.push_back({0, n});
        int nivel = 0;
        while (!tarefas.empty()) {
            Nivel nv;
            std::vector<Tarefa> proximas;
            for (const Tarefa& t : tarefas) {
                const int p = s.Inteiro(t.lo, t.hi - 1);
                const int pivo = valores[static_cast<size_t>(p)];
                std::vector<int> menores, maiores;
                for (int i = t.lo; i < t.hi; ++i) {
                    if (i == p) continue;
                    const int v = valores[static_cast<size_t>(i)];
                    (v < pivo ? menores : maiores).push_back(v);
                }
                int k = t.lo;
                for (const int v : menores) valores[static_cast<size_t>(k++)] = v;
                const int casaDoPivo = k;
                valores[static_cast<size_t>(k++)] = pivo;
                for (const int v : maiores) valores[static_cast<size_t>(k++)] = v;
                for (int i = t.lo; i < t.hi; ++i) linha[static_cast<size_t>(valores[static_cast<size_t>(i)] - 1)] = nivel + 1;

                nv.pivos.push_back(pivo);
                nv.comparacoes.push_back(t.hi - t.lo - 1);
                nv.finais.push_back(pivo);
                if (menores.size() >= 2) proximas.push_back({t.lo, casaDoPivo});
                else if (menores.size() == 1) nv.finais.push_back(menores.front());
                if (maiores.size() >= 2) proximas.push_back({casaDoPivo + 1, t.hi});
                else if (maiores.size() == 1) nv.finais.push_back(maiores.front());
            }
            nv.depois = valores;
            nv.linha = linha;
            o.niveis.push_back(std::move(nv));
            tarefas = std::move(proximas);
            ++nivel;
        }
        return o;
    }

    std::vector<int> Embaralhado(Variacao::Sorteio& s) {
        std::vector<int> v;
        for (int i = 1; i <= kElementos; ++i) v.push_back(i);
        do {
            s.Embaralhar(v);
        } while (std::is_sorted(v.begin(), v.end()));
        return v;
    }

    float XDaCasa(const int casa, const float esquerda, const float largura) {
        return esquerda + largura * (static_cast<float>(casa) + 0.5f) / static_cast<float>(kElementos);
    }

    float YDaLinha(const int linha, const float topo) {
        return topo + kAlturaDaLinha * static_cast<float>(linha);
    }

    // ---- Programacao dinamica ----

    const std::vector<Par>& Pares() {
        static const std::vector<Par> pares = {
            {"ALGORITMO", "LOGARITMO"},
            {"PROGRAMA", "PROBLEMA"},
            {"RECURSAO", "REVISAO"},
            {"DINAMICA", "DIDATICA"},
            {"ORDENAR", "ORDENADO"},
            {"GRAFO", "GARFO"},
            {"MATRIZ", "MOTRIZ"},
            {"VETOR", "VERSO"},
        };
        return pares;
    }

    std::vector<int> OrdemDosPares(Variacao::Sorteio& s) {
        return Variacao::Ordem(s, static_cast<int>(Pares().size()), 1);
    }

    std::vector<std::vector<int>> Tabela(const std::string& a, const std::string& b) {
        std::vector<std::vector<int>> t(a.size() + 1, std::vector<int>(b.size() + 1, 0));
        for (size_t i = 1; i <= a.size(); ++i) {
            for (size_t j = 1; j <= b.size(); ++j) {
                t[i][j] = (a[i - 1] == b[j - 1]) ? t[i - 1][j - 1] + 1 : std::max(t[i - 1][j], t[i][j - 1]);
            }
        }
        return t;
    }

    bool Casou(const std::string& a, const std::string& b, const int i, const int j) {
        if (i < 1 || j < 1 || i > static_cast<int>(a.size()) || j > static_cast<int>(b.size())) return false;
        return a[static_cast<size_t>(i - 1)] == b[static_cast<size_t>(j - 1)];
    }

    std::vector<std::vector<std::pair<int, int>>> Ondas(const int linhas, const int colunas) {
        std::vector<std::vector<std::pair<int, int>>> ondas;
        for (int soma = 2; soma <= linhas + colunas; ++soma) {
            std::vector<std::pair<int, int>> onda;
            for (int i = 1; i <= linhas; ++i) {
                const int j = soma - i;
                if (j >= 1 && j <= colunas) onda.emplace_back(i, j);
            }
            ondas.push_back(std::move(onda));
        }
        return ondas;
    }

    std::vector<std::pair<int, int>> Caminho(const std::string& a, const std::string& b) {
        const auto t = Tabela(a, b);
        std::vector<std::pair<int, int>> caminho;
        int i = static_cast<int>(a.size());
        int j = static_cast<int>(b.size());
        while (i > 0 && j > 0) {
            if (Casou(a, b, i, j)) {
                caminho.emplace_back(i, j);
                --i;
                --j;
            } else if (t[static_cast<size_t>(i - 1)][static_cast<size_t>(j)] >= t[static_cast<size_t>(i)][static_cast<size_t>(j - 1)]) {
                --i;
            } else {
                --j;
            }
        }
        return caminho;
    }

    std::string Subsequencia(const std::string& a, const std::string& b) {
        const auto caminho = Caminho(a, b);
        std::string s;
        for (auto it = caminho.rbegin(); it != caminho.rend(); ++it) s += a[static_cast<size_t>(it->first - 1)];
        return s;
    }

    Vector2 LugarDaCasa(const int i, const int j, const int colunas, const float centroX, const float topo) {
        const float x0 = centroX - kLarguraDaCasa * static_cast<float>(colunas - 1) / 2.0f;
        return Vector2(x0 + kLarguraDaCasa * static_cast<float>(j - 1), topo + kAlturaDaCasa * static_cast<float>(i - 1));
    }

    std::string CaraDaCasa(const int valor, const bool casou) {
        const int v = std::clamp(valor, 0, 9);
        return (casou ? "C" : "V") + std::to_string(casou ? std::max(v, 1) : v);
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.velocidadeDaMoeda = 265.0f;
        d.porNivel = 0.72f;
        d.porOnda = 0.26f;
        d.tirosAMais = 1;
        return d;
    }
}
