//
// O Ponto Extra no semestre (Estrelas.h).
//

#include "Estrelas.h"

#include <algorithm>

#include "Combos.h"
#include "Poderes/INF213.h"
#include "Poderes/INF321.h"
#include "Poderes/INF451.h"

namespace Aprendizados {

    bool Estrelas::Liberadas(const Caderno& caderno) {
        return Combos::DaClasse(caderno, Tipo::PontoExtra) > 0;
    }

    bool Estrelas::Libera(const Caderno& caderno, const Id carta) {
        return Da(carta).tipo == Tipo::PontoExtra && !Liberadas(caderno);
    }

    PontoExtra::Bolso Estrelas::BolsoDe(const Caderno& caderno, const int sobraram) {
        if (!Liberadas(caderno)) return {0, 0, 0};
        PontoExtra::Bolso bolso;
        if (caderno.Tem(Id::VetorDinamico)) {
            bolso.comeca = VetorDinamico::kComeca;
            bolso.cabem = VetorDinamico::kMaximo;
        }
        if (caderno.Tem(Id::LocalStorage)) bolso.comeca = LocalStorage::Ler(sobraram, bolso.comeca, bolso.cabem);
        if (caderno.Tem(Id::Overcommit)) bolso.menor = -Overcommit::kDivida;
        return bolso;
    }

    Estrelas::Conta::Conta(const std::uint32_t semente) : mSorteio(semente), mFaltam(Sortear()) {}

    float Estrelas::Conta::Sortear() {
        return static_cast<float>(PontoExtra::kAcertosParaCair +
                                  mSorteio.Inteiro(-PontoExtra::kFolgaDaQueda, PontoExtra::kFolgaDaQueda));
    }

    int Estrelas::Conta::Somar(const float acertos) {
        mSoma += std::max(0.0f, acertos);
        int fecharam = 0;
        while (mSoma >= mFaltam) {
            mSoma -= mFaltam;
            mFaltam = Sortear();
            ++fecharam;
        }
        return fecharam;
    }

    void Estrelas::Conta::Gastou(const float sobrecarga) { mSobrecarga = std::max(mSobrecarga, sobrecarga); }

    void Estrelas::Conta::Andar(const float deltaTime) { mSobrecarga = std::max(0.0f, mSobrecarga - deltaTime); }
}
