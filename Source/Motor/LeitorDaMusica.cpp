//
// O leitor da musica.
//

#include "LeitorDaMusica.h"

#include <algorithm>
#include <cmath>
#include <cstring>

LeitorDaMusica::LeitorDaMusica(const std::int16_t* som, const std::int64_t quadros, const int lados)
    : mSom(som), mQuadros(quadros), mLados(lados) {
}

void LeitorDaMusica::IrPara(const std::int64_t quadro) {
    mPedido = ((quadro % mQuadros) + mQuadros) % mQuadros;
}

double LeitorDaMusica::NaMusica(const double ponto) const {
    const auto fim = static_cast<double>(mQuadros);
    return ponto >= fim ? ponto - fim : ponto;
}

double LeitorDaMusica::Amostra(const double ponto, const int lado) const {
    const auto antes = static_cast<std::int64_t>(ponto);
    const std::int64_t depois = antes + 1 < mQuadros ? antes + 1 : 0;
    const double a = mSom[antes * mLados + lado], b = mSom[depois * mLados + lado];
    return a + (b - a) * (ponto - static_cast<double>(antes));
}

void LeitorDaMusica::Ler(std::int16_t* saida, const std::int64_t quadros) {
    if (const std::int64_t pedido = mPedido.exchange(kNenhum); pedido != kNenhum) {
        mPontoAntes = mPonto;
        mPonto = static_cast<double>(pedido);
        mFaltaPassar = kPassagem;
    }
    const double alvo = mAlvo;

    for (std::int64_t q = 0; q < quadros;) {
        std::int16_t* aqui = saida + q * mLados;

        // O de quase sempre: a musica como ela e.
        if (mRitmo == 1.0 && alvo == 1.0 && mFaltaPassar == 0) {
            const auto ponto = static_cast<std::int64_t>(mPonto);
            const std::int64_t n = std::min(quadros - q, mQuadros - ponto);
            std::memcpy(aqui, mSom + ponto * mLados, static_cast<size_t>(n * mLados) * sizeof(std::int16_t));
            mPonto = NaMusica(static_cast<double>(ponto + n));
            q += n;
            continue;
        }

        if (mRitmo != alvo) {
            constexpr double kPasso = 1.0 / kFreio;
            mRitmo = alvo > mRitmo ? std::min(alvo, mRitmo + kPasso) : std::max(alvo, mRitmo - kPasso);
            // De volta ao ritmo dela, as amostras voltam a ser as da musica, sem nada entre duas.
            if (mRitmo == 1.0) mPonto = NaMusica(std::round(mPonto));
        }
        // Mais devagar que a metade, mais baixo: parada, ela nao soa, e na camera lenta ainda se ouve.
        const double volume = std::min(1.0, 2.0 * mRitmo);
        // O lugar novo entra depressa, para nao perder a batida em que comeca; o velho some mais devagar.
        const int passou = kPassagem - mFaltaPassar;
        const double entra = mFaltaPassar > 0 ? std::min(1.0, static_cast<double>(passou) / kEntrada) : 1.0;
        const double some = static_cast<double>(mFaltaPassar) / kPassagem;
        for (int lado = 0; lado < mLados; ++lado) {
            double v = Amostra(mPonto, lado) * entra;
            if (mFaltaPassar > 0) v += Amostra(mPontoAntes, lado) * some;
            aqui[lado] = static_cast<std::int16_t>(std::lround(std::clamp(v * volume, -32768.0, 32767.0)));
        }
        mPonto = NaMusica(mPonto + mRitmo);
        if (mFaltaPassar > 0) {
            mPontoAntes = NaMusica(mPontoAntes + mRitmo);
            --mFaltaPassar;
        }
        ++q;
    }
    mOnde = static_cast<std::int64_t>(mPonto);
}
