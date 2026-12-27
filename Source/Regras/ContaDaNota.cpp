//
// A conta da nota de uma batalha.
//

#include "ContaDaNota.h"

#include <algorithm>

#include "PontoExtra.h"

namespace Nota {

    Conta::Conta(const float nota, const std::size_t jogadores) : mNota(nota), mJogadores(jogadores) {}

    float Conta::PorJogador(const float bruto) const {
        return Nota::PorJogador(bruto, mJogadores);
    }

    void Conta::Subir(const float inteiro) {
        if (mGuarda) mGuardado += inteiro;
        else Entregar(inteiro);
    }

    bool Conta::Resgatar(const float quanto) {
        if (mGuardado < quanto) return false;
        mGuardado -= quanto;
        return true;
    }

    void Conta::Entregar(const float inteiro) {
        const float bruto = inteiro * mFatorDoGanho;
        // A extra so existe acima da nota cheia: com o teto de quem levou dano, nao ha.
        if (bruto > 0.0f && TetoCom(AcertosQueContam()) >= kNotaMaxima) {
            // Ja na cheia, o ganho bruto inteiro; chegando nela, so o que passa do 100.
            if (ECheia(mNota)) mExtra += bruto;
            else mExtra += std::max(0.0f, mNota + Ganho(mNota, bruto) - kNotaMaxima);
        }
        mNota = Somar(mNota, bruto, AcertosQueContam());
    }

    float Conta::Descer(const float multiplicador) {
        // A contagem e no instante do acerto, e nao num balanco no fim da batalha.
        ++mAcertosSofridos;
        ++mAcertosNaFase;
        const float antes = mNota;
        const float perda = PerdaPorJogador(kPerdaPorAcerto, mJogadores) * multiplicador * mFatorDaPerda;
        mNota = Subtrair(mNota, perda);
        mExtra = std::max(0.0f, mExtra - perda);
        return antes - mNota;
    }

    void Conta::Perdoar() {
        ++mAcertosSofridos;
        ++mAcertosNaFase;
        ++mPerdoados;
    }

    void Conta::GastarPontoExtra() { PagarAcertos(PontoExtra::TirosNaSobrecarga()); }

    void Conta::PagarAcertos(const int quantos) {
        if (mGuarda) {
            mGuardado += PorJogador(kGanhoPorAcerto) * static_cast<float>(std::max(0, quantos));
            return;
        }
        mNota = PontoExtra::NotaDepois(mNota, AcertosQueContam(), PorJogador(kGanhoPorAcerto) * mFatorDoGanho, quantos);
    }

    bool Conta::Desfazer(const Marca& marca) {
        if (mNota >= marca.nota) return false;
        const int desfeitos = std::max(0, mAcertosSofridos - marca.acertosSofridos);
        mNota = marca.nota;
        mExtra = std::max(mExtra, marca.extra);
        mAcertosSofridos -= desfeitos;
        mPerdoados = std::min(mPerdoados, marca.perdoados);
        mAcertosNaFase = std::max(0, mAcertosNaFase - desfeitos);
        return true;
    }

    bool Conta::FecharFase(const float fator) {
        if (mPrimeiraFase) {
            mPrimeiraFase = false;
            mAcertosNaFase = 0;
            return false;
        }
        const bool limpa = mAcertosNaFase == 0 && fator > 0.0f;
        if (limpa) {
            // Da fase, e nao de um jogador: pago inteiro.
            Subir(kBonusDeFaseLimpa * fator);
            ++mFasesLimpas;
        }
        mAcertosNaFase = 0;
        return limpa;
    }
}
