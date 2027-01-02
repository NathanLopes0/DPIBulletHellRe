//
// A pose do professor na batalha.
//

#include "PoseDoProfessor.h"

#include <algorithm>

namespace PoseDoProfessor {

const char* Nome(const Animacao a) {
    switch (a) {
        case Animacao::Andando: return "Andando";
        case Animacao::Atacando: return "Atacando";
        case Animacao::Perguntado: return "Perguntado";
        case Animacao::Parado: break;
    }
    return "Idle";
}

Ataque AtaqueDe(const int quadros) {
    return quadros > kFolhaCurta ? kAtaqueComObjeto : kAtaqueCurto;
}

float Ritmo(const Animacao a, const int quadros) {
    const auto n = static_cast<float>(std::max(1, quadros));
    switch (a) {
        case Animacao::Andando: return n / kDuracaoDoPasso;
        case Animacao::Atacando: return n / AtaqueDe(quadros).duracao;
        case Animacao::Perguntado: return n / kDuracaoDaPergunta;
        case Animacao::Parado: break;
    }
    return quadros > kFolhaCurta ? n / kDuracaoDaRespiracao : 2.5f;
}

Estado::Estado(const int quadrosDoAtaque)
    : mTempos(AtaqueDe(quadrosDoAtaque)),
      mDesdeOAtaque(mTempos.entre)
{
}

void Estado::Atacou() {
    if (mDesdeOAtaque < mTempos.entre) return;
    mAtaque = mTempos.duracao;
    mDesdeOAtaque = 0.0f;
}

void Estado::FoiPerguntado() {
    mPergunta = kDuracaoDaPergunta;
}

void Estado::Passar(const float dt, const float andou) {
    if (dt <= 0.0f) return;
    mAtaque = std::max(0.0f, mAtaque - dt);
    mDesdeOAtaque = std::min(mDesdeOAtaque + dt, mTempos.entre);
    mPergunta = std::max(0.0f, mPergunta - dt);

    const float agora = andou > kSalto ? 0.0f : andou / dt;
    mRapidez += (agora - mRapidez) * std::min(1.0f, dt / kSuavizacao);
    if (mAndando && mRapidez < kParaDeAndar) mAndando = false;
    else if (!mAndando && mRapidez > kComecaAAndar) mAndando = true;
}

Animacao Estado::Agora() const {
    if (mAtaque > 0.0f) return Animacao::Atacando;
    if (mPergunta > 0.0f) return Animacao::Perguntado;
    if (mAndando) return Animacao::Andando;
    return Animacao::Parado;
}

}
