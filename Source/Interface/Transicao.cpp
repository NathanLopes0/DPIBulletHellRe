//
// A troca de tela: a cena velha some em blocos, e a nova aparece do mesmo jeito.
//

#include "Transicao.h"

#include <algorithm>

namespace Transicao {

namespace {
    /// O xadrez ordenado 4x4: cada valor de 0 a 15 uma vez, espalhados.
    constexpr int kBayer[4][4] = {
        {0, 8, 2, 10},
        {12, 4, 14, 6},
        {3, 11, 1, 9},
        {15, 7, 13, 5},
    };
}

bool Coberto(const int coluna, const int linha, const int colunas, const int linhas, const float cobertura) {
    if (cobertura <= 0.0f) return false;
    if (cobertura >= 1.0f) return true;
    const float xadrez = (static_cast<float>(kBayer[linha & 3][coluna & 3]) + 0.5f) / 16.0f;
    const int diagonal = std::max(1, colunas + linhas - 2);
    const float varredura = static_cast<float>(coluna + linha) / static_cast<float>(diagonal);
    const float limiar = kPesoDoXadrez * xadrez + (1.0f - kPesoDoXadrez) * varredura;
    return cobertura > limiar;
}

void Andamento::Cobrir() {
    mFase = Fase::Cobrindo;
}

void Andamento::Revelar() {
    mFase = Fase::Revelando;
    mCobertura = 1.0f;
}

void Andamento::Atualizar(const float deltaTime) {
    switch (mFase) {
        case Fase::Parada:
            break;
        case Fase::Cobrindo:
            mCobertura = std::min(1.0f, mCobertura + deltaTime / kParaCobrir);
            break;
        case Fase::Revelando:
            mCobertura = std::max(0.0f, mCobertura - deltaTime / kParaRevelar);
            if (mCobertura <= 0.0f) mFase = Fase::Parada;
            break;
    }
}

}
