//
// A fase 3 do Mauro: o branch and bound.
//

#include "BranchAndBound.h"

#include <algorithm>
#include <cmath>

namespace BranchAndBound {

    Vector2 Ret::MaisPerto(const Vector2 p, const float folga) const {
        const float fx = std::min(folga, w / 2.0f), fy = std::min(folga, h / 2.0f);
        return Vector2(std::clamp(p.x, x + fx, x + w - fx), std::clamp(p.y, y + fy, y + h - fy));
    }

    int Pior(const bool maximizar, const int z0, const int z1) {
        return (maximizar ? z0 < z1 : z0 > z1) ? 0 : 1;
    }

    Arvore Sortear(const bool maximizar, const int divisoes, Variacao::Sorteio& s) {
        Arvore a;
        a.maximizar = maximizar;
        // Ao descer, o maximo so diminui, e o minimo so aumenta.
        const int sinal = maximizar ? -1 : 1;
        int pai = maximizar ? s.Inteiro(36, 44) : s.Inteiro(8, 14);
        for (int k = 0; k < divisoes; ++k) {
            Divisao d;
            d.emPe = k % 2 == 0;
            d.corte = s.Inteiro(1, 6);
            d.fracao = s.Real(0.44f, 0.56f);
            const int bom = pai + sinal * s.Inteiro(1, 3);
            const int ruim = bom + sinal * s.Inteiro(3, 7);
            d.podado = s.Inteiro(0, 1);
            d.z[d.podado] = ruim;
            d.z[1 - d.podado] = bom;
            pai = bom;
            a.divisoes.push_back(d);
        }
        return a;
    }

    Ret Lado(const Ret& r, const Divisao& d, const int lado) {
        Ret m = r;
        float& tamanho = d.emPe ? m.w : m.h;
        float& onde = d.emPe ? m.x : m.y;
        const float primeiro = tamanho * d.fracao;
        if (lado == 0) {
            tamanho = primeiro;
        } else {
            onde += primeiro;
            tamanho -= primeiro;
        }
        return m;
    }

    Ret Sobra(Ret r, const Arvore& a, const int quantas) {
        for (int k = 0; k < quantas && k < static_cast<int>(a.divisoes.size()); ++k) {
            const Divisao& d = a.divisoes[static_cast<std::size_t>(k)];
            r = Lado(r, d, 1 - d.podado);
        }
        return r;
    }

    std::string Texto(const Divisao& d, const int lado) {
        return std::string(d.emPe ? "x" : "y") + (lado == 0 ? " ≤ " : " ≥ ") + std::to_string(d.corte + (lado == 0 ? 0 : 1));
    }

    std::vector<Vector2> Grade(const Ret& r) {
        const int colunas = std::max(1, static_cast<int>(std::floor(r.w / kEntrePodas)));
        const int linhas = std::max(1, static_cast<int>(std::floor(r.h / kEntrePodas)));
        std::vector<Vector2> v;
        for (int l = 0; l < linhas; ++l) {
            for (int c = 0; c < colunas; ++c) {
                v.emplace_back(r.x + r.w * (static_cast<float>(c) + 0.5f) / static_cast<float>(colunas),
                               r.y + r.h * (static_cast<float>(l) + 0.5f) / static_cast<float>(linhas));
            }
        }
        return v;
    }

    int DivisoesDaVez(const int vez) { return vez < 2 ? 2 : 3; }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.aviso = 2.0f;
        d.entreLeques = 1.35f;
        d.tirosDoLeque = 5;
        d.entrePenas = 0.38f;
        d.velocidadeDaPena = 225.0f;
        d.tirosDaPoda = 14;
        d.velocidadeDaPoda = 155.0f;
        return d;
    }
}
