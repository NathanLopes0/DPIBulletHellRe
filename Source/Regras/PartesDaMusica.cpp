//
// A musica feita para uma luta.
//

#include "PartesDaMusica.h"

#include <cmath>

std::optional<double> PartesDaMusica::Entrar(const double duracao, const double musica) {
    mInicio += mDuracao;
    mDuracao = duracao;
    if (std::fabs(musica - mInicio) <= kFolga) return std::nullopt;
    return mInicio;
}
