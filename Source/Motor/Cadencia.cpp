//
// A cadencia dos quadros.
//

#include "Cadencia.h"

#include <algorithm>
#include <cmath>

namespace {
    /// O menor numero de quadros por segundo: 58, e nao 60, porque ha monitor de 60 que se diz de 59.
    constexpr int kMenorTaxa = 58;
    constexpr int kTaxaPadrao = 60;
    /// O quanto o medido pode fugir da varrida e ainda ser ela (fracao da varrida).
    constexpr double kTolerancia = 0.25;
    /// Quanto da sobra volta por quadro.
    constexpr double kDevolve = 0.1;
}

void Cadencia::DefinirMonitor(const int hz, const bool esperaAVarrida) {
    const int taxa = esperaAVarrida && hz > 0 ? hz : kTaxaPadrao;
    mVarrida = 1.0 / taxa;
    mVarridas = std::max(1, taxa / kMenorTaxa);
    mEspera = esperaAVarrida;
    mSobra = 0.0;
}

double Cadencia::Espera() const {
    if (!mEspera) return Intervalo();
    return mVarridas == 1 ? 0.75 * mVarrida : (mVarridas - 0.7) * mVarrida;
}

float Cadencia::Passo(const double medido) {
    if (medido >= kMaiorPasso) {
        mSobra = 0.0;
        return static_cast<float>(kMaiorPasso);
    }
    const double inteiro = std::max(1.0, std::round(medido / mVarrida)) * mVarrida;
    if (std::fabs(medido - inteiro) > kTolerancia * mVarrida) {
        mSobra = 0.0;
        return static_cast<float>(std::max(0.0, medido));
    }
    const double passo = inteiro + kDevolve * mSobra;
    mSobra += medido - passo;
    return static_cast<float>(passo);
}
