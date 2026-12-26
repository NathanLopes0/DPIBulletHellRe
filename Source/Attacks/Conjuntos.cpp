//
// Os conjuntos do Pascal na fase 2 do Luizinho.
//

#include "Conjuntos.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <random>

namespace Conjuntos {

    namespace {
        constexpr Intervalo kTudo{0, kColunas - 1};

        bool Contem(const Intervalo& i, const int coluna) { return coluna >= i.de && coluna <= i.ate; }

        std::string Conjunto(const Indice t, const Intervalo& i) { return "[" + Escrito(t, i) + "]"; }

        /// Se o comando se le como a forma promete: na uniao e no conjunto escrito, dois pedacos
        /// separados e em ordem; na diferenca, o vetor todo menos um pedaco; na intersecao, dois pedacos
        /// que se cruzam sem um caber no outro.
        bool BemEscrito(const Comando& c) {
            switch (c.forma) {
                case Forma::Pertence:
                case Forma::Uniao:      return c.b.de > c.a.ate + 1;
                case Forma::Diferenca:  return c.a.de == kTudo.de && c.a.ate == kTudo.ate;
                case Forma::Intersecao: return c.a.de < c.b.de && c.b.de < c.a.ate && c.a.ate < c.b.ate;
                case Forma::Negacao:
                case Forma::Subintervalo: return c.b.de == 0 && c.b.ate == 0;
            }
            return false;
        }

        std::vector<Intervalo> TodosOsIntervalos() {
            std::vector<Intervalo> todos;
            for (int de = 0; de < kColunas; ++de) for (int ate = de; ate < kColunas; ++ate) todos.push_back({de, ate});
            return todos;
        }
    }

    std::string Escrito(const Indice t, const int i) {
        switch (t) {
            case Indice::Numeros: return std::to_string(1 + i);
            case Indice::Letras:  return std::string("'") + static_cast<char>('a' + i) + "'";
            case Indice::Notas:   return std::to_string(60 + i);
        }
        return "";
    }

    std::string Cara(const Indice t, const int i) {
        switch (t) {
            case Indice::Numeros: return "Numero" + std::to_string(1 + i);
            case Indice::Letras:  return std::string("Letra") + static_cast<char>('A' + i);
            case Indice::Notas:   return "Nota" + std::to_string(60 + i);
        }
        return "";
    }

    std::string Escrito(const Indice t, const Intervalo& i) {
        return i.de == i.ate ? Escrito(t, i.de) : Escrito(t, i.de) + ".." + Escrito(t, i.ate);
    }

    Colunas Avaliar(const Comando& c) {
        Colunas chove{};
        for (int i = 0; i < kColunas; ++i) {
            const bool a = Contem(c.a, i);
            const bool b = Contem(c.b, i);
            bool vale = false;
            switch (c.forma) {
                case Forma::Pertence:
                case Forma::Uniao:        vale = a || b; break;
                case Forma::Diferenca:    vale = a && !b; break;
                case Forma::Intersecao:   vale = a && b; break;
                case Forma::Negacao:
                case Forma::Subintervalo: vale = !a; break;
            }
            chove[static_cast<size_t>(i)] = vale;
        }
        return chove;
    }

    std::string Condicao(const Comando& c) {
        const std::string a = Conjunto(c.indice, c.a);
        const std::string b = Conjunto(c.indice, c.b);
        switch (c.forma) {
            case Forma::Pertence:
                return "x in [" + Escrito(c.indice, c.a) + ", " + Escrito(c.indice, c.b) + "]";
            case Forma::Uniao:        return "x in " + a + " + " + b;
            case Forma::Diferenca:    return "x in " + a + " - " + b;
            case Forma::Intersecao:   return "x in " + a + " * " + b;
            case Forma::Negacao:      return "not (x in " + a + ")";
            case Forma::Subintervalo: return "x: " + Escrito(c.indice, c.a);
        }
        return "";
    }

    std::string Linha(const Comando& c, const bool choveu) {
        if (c.forma == Forma::Subintervalo) {
            return choveu ? "Runtime error 201: Range check error" : "{$R+} var " + Condicao(c) + ";  x := n;";
        }
        return "if " + Condicao(c) + " then nota := nota - 1;";
    }

    bool Vale(const Colunas& chove, const int colunaDoAluno) {
        if (colunaDoAluno < 0 || colunaDoAluno >= kColunas || !chove[static_cast<size_t>(colunaDoAluno)]) return false;
        const auto quantas = static_cast<int>(std::count(chove.begin(), chove.end(), true));
        if (quantas < kMenosColunas || quantas > kMaisColunas) return false;

        int maisPerto = kColunas;
        for (int i = 0; i < kColunas;) {
            if (chove[static_cast<size_t>(i)]) { ++i; continue; }
            int fim = i;
            while (fim < kColunas && !chove[static_cast<size_t>(fim)]) ++fim;
            if (fim - i < kMenorAbrigo) return false;
            maisPerto = std::min({maisPerto, std::abs(i - colunaDoAluno), std::abs(fim - 1 - colunaDoAluno)});
            i = fim;
        }
        return maisPerto <= kMaisLonge;
    }

    Comando Proximo(const Forma f, const Indice t, const int colunaDoAluno, const std::uint32_t sorteio) {
        const int coluna = std::clamp(colunaDoAluno, 0, kColunas - 1);
        const auto intervalos = TodosOsIntervalos();
        std::vector<Comando> valem;
        for (const Intervalo& a : intervalos) {
            for (const Intervalo& b : intervalos) {
                const Comando c{f, t, a, b};
                if (BemEscrito(c) && Vale(Avaliar(c), coluna)) valem.push_back(c);
            }
        }
        // A intersecao e um pedaco so: em cima de quem esta perto da borda, ela nunca deixa um abrigo ao
        // alcance, e a negacao entra no lugar. As outras formas sempre tem o que sortear (um teste confere).
        if (valem.empty() && f != Forma::Negacao) return Proximo(Forma::Negacao, t, coluna, sorteio);
        std::mt19937 g(sorteio);
        return valem.empty() ? Comando{f, t, {}, {}} : valem[g() % valem.size()];
    }

    std::vector<Forma> OrdemDaLuta(Variacao::Sorteio& s) {
        std::vector<Forma> meio = {Forma::Pertence, Forma::Uniao, Forma::Diferenca,
                                   Forma::Diferenca, Forma::Intersecao, Forma::Negacao};
        s.Embaralhar(meio);
        std::vector<Forma> ordem = {Forma::Pertence};
        ordem.insert(ordem.end(), meio.begin(), meio.end());
        ordem.push_back(Forma::Subintervalo);
        return ordem;
    }

    std::vector<Indice> IndicesDaLuta(Variacao::Sorteio& s) {
        std::vector<Indice> tipos = {Indice::Numeros, Indice::Letras, Indice::Notas};
        s.Embaralhar(tipos);
        std::vector<Indice> indices;
        for (int k = 0; k < kComandos; ++k) indices.push_back(tipos[k < kComandos / 2 ? 0 : 1]);
        return indices;
    }

    int ColunaDe(const float x, const float largura) {
        if (largura <= 0.0f) return 0;
        return std::clamp(static_cast<int>(std::floor(x * static_cast<float>(kColunas) / largura)), 0, kColunas - 1);
    }

    float MeioDaColuna(const int i, const float largura) {
        return (static_cast<float>(i) + 0.5f) * largura / static_cast<float>(kColunas);
    }

    std::vector<float> DesviosDaLinha(const int linha) {
        const float lado = linha % 2 == 0 ? -kDeslocamento : kDeslocamento;
        std::vector<float> xs;
        for (int i = 0; i < kPorLinha; ++i) {
            xs.push_back((static_cast<float>(i) - static_cast<float>(kPorLinha - 1) / 2.0f) * kEntreChips + lado);
        }
        return xs;
    }

    std::vector<float> Horarios(const std::uint32_t sorteio) {
        std::mt19937 g(sorteio);
        std::vector<float> horarios;
        for (int k = 0; k < kComandos; ++k) {
            float h = kPrimeiro + kPorComando * static_cast<float>(k);
            if (k > 0) {
                const float u = static_cast<float>(g() % 10001u) / 10000.0f;
                h += (u * 2.0f - 1.0f) * kFolgaDoHorario;
                h = std::max(h, horarios.back() + kMenorIntervalo);
            }
            horarios.push_back(h);
        }
        return horarios;
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        d.rapidez = Dificuldade::Escolher(n, 1.0f, 1.1f);
        return d;
    }
}
