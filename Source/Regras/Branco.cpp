//
// O branco da dupla.
//

#include "Branco.h"

#include <algorithm>

namespace Branco {

    bool Estado::Errou(const float agora) {
        // De branco, ou na calma depois dele, o erro nao conta para o proximo branco.
        if (DeBranco() || agora < mCalmaAte) return false;
        mErros[static_cast<std::size_t>(mProximo)] = agora;
        mProximo = (mProximo + 1) % kErros;
        mQuantos = std::min(mQuantos + 1, kErros);
        if (mQuantos < kErros) return false;
        // A roda esta cheia: o mais antigo e o que vem a seguir dela.
        const float maisAntigo = mErros[static_cast<std::size_t>(mProximo)];
        if (agora - maisAntigo > kJanela) return false;
        mResto = kDuracao;
        mExplicacao = 0.0f;
        mQuantos = 0;
        return true;
    }

    Fim Estado::Avancar(const float agora, const float dt, const float tempoDaExplicacao) {
        if (!DeBranco()) return Fim::Nao;
        if (tempoDaExplicacao > 0.0f) {
            mExplicacao += dt / tempoDaExplicacao;
            if (mExplicacao >= 1.0f) {
                Sair(agora);
                return Fim::Explicado;
            }
        } else {
            mExplicacao = 0.0f;
        }
        mResto -= dt;
        if (mResto <= 0.0f) {
            Sair(agora);
            return Fim::Sozinho;
        }
        return Fim::Nao;
    }

    bool Estado::Forcar() {
        if (DeBranco()) return false;
        mResto = kDuracao;
        mExplicacao = 0.0f;
        mQuantos = 0;
        return true;
    }

    void Estado::Acabar(const float agora) {
        if (DeBranco()) Sair(agora);
    }

    void Estado::Sair(const float agora) {
        mResto = 0.0f;
        mExplicacao = 0.0f;
        mQuantos = 0;
        mCalmaAte = agora + kCalma;
    }
}
