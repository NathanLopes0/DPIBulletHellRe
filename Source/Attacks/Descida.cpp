//
// A final do Mauro: a descida e os minimos locais.
//

#include "Descida.h"

#include <cmath>

namespace Descida {

    std::vector<Vale> Terreno(const Vector2 de, const float largura, const float altura, Variacao::Sorteio& s) {
        const int global = s.Inteiro(0, kVales - 1);
        std::vector<Vale> v;
        for (int k = 0; k < kVales; ++k) {
            Vale vale;
            vale.onde = de + Vector2(largura * (0.18f + 0.32f * static_cast<float>(k) + s.Real(-0.02f, 0.02f)),
                                     altura * s.Real(0.42f, 0.80f));
            vale.fundo = k == global ? kFundoDoGlobal : kFundoDoLocal;
            v.push_back(vale);
        }
        return v;
    }

    float Altura(const std::vector<Vale>& vales, const Vector2 p) {
        float h = 0.0f;
        for (const Vale& v : vales) h -= v.fundo * std::exp(-(p - v.onde).LengthSq() / (2.0f * v.raio * v.raio));
        return h;
    }

    Vector2 Rumo(const std::vector<Vale>& vales, const Vector2 p) {
        // O gradiente ao contrario: a soma dos puxoes de cada vale.
        Vector2 g = Vector2::Zero;
        for (const Vale& v : vales) {
            const Vector2 d = v.onde - p;
            g += d * (v.fundo / (v.raio * v.raio) * std::exp(-d.LengthSq() / (2.0f * v.raio * v.raio)));
        }
        const float l = g.Length();
        return l > 1e-12f ? g * (1.0f / l) : Vector2(0.0f, 0.0f);
    }

    int Global(const std::vector<Vale>& vales) {
        int melhor = -1;
        for (std::size_t i = 0; i < vales.size(); ++i) {
            if (melhor < 0 || vales[i].fundo > vales[static_cast<std::size_t>(melhor)].fundo) melhor = static_cast<int>(i);
        }
        return melhor;
    }

    int NoFundoDe(const std::vector<Vale>& vales, const Vector2 p) {
        for (std::size_t i = 0; i < vales.size(); ++i) {
            if ((vales[i].onde - p).Length() <= kNoFundo) return static_cast<int>(i);
        }
        return -1;
    }

    Degrau DegrauDo(const Dificuldade::Nivel n) {
        Degrau d;
        if (n != Dificuldade::Nivel::Dificil) return d;
        d.entreBolinhas = 0.11f;
        d.rapidez = 215.0f;
        d.entreAneis = 1.6f;
        d.tirosDoAnel = 16;
        d.velocidadeDoAnel = 165.0f;
        d.entreLeques = 1.35f;
        d.tirosDoLeque = 5;
        return d;
    }
}
