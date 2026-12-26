//
// Os raspoes dos poderes da classe Raspao (Raspoes.h).
//

#include "Raspoes.h"

#include <algorithm>

namespace Aprendizados::Raspoes {

    void Descanso::Andar(const float dt) { mResta = std::max(0.0f, mResta - dt); }

    void Conta::ComecarDeUm() {
        mComeca = 1;
        mQuantos = std::max(mQuantos, mComeca);
    }

    bool Conta::Somar() {
        if (Fechou() || mDescanso.Valendo()) return false;
        ++mQuantos;
        return true;
    }

    void Conta::Recomecar() {
        mQuantos = mComeca;
        mDescanso.Comecar();
    }

    Recarga Conta::NaGrade() const {
        if (mDescanso.Valendo()) return mDescanso.NaGrade();
        return {false, static_cast<float>(mQuantos) / static_cast<float>(mRaspoes)};
    }
}
