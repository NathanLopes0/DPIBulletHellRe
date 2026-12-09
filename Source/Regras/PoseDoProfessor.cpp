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

int PrimeiroQuadro(const Animacao a) {
    switch (a) {
        case Animacao::Andando: return kQuadros;
        case Animacao::Atacando: return 2 * kQuadros;
        case Animacao::Perguntado: return 3 * kQuadros;
        case Animacao::Parado: break;
    }
    return 0;
}

float Ritmo(const Animacao a) {
    switch (a) {
        case Animacao::Andando: return 8.0f;
        case Animacao::Atacando: return static_cast<float>(kQuadros) / kDuracaoDoAtaque;
        case Animacao::Perguntado: return static_cast<float>(kQuadros) / kDuracaoDaPergunta;
        case Animacao::Parado: break;
    }
    return 2.5f;
}

void Estado::Atacou() {
    if (mDesdeOAtaque < kEntreAtaques) return;
    mAtaque = kDuracaoDoAtaque;
    mDesdeOAtaque = 0.0f;
}

void Estado::FoiPerguntado() {
    mPergunta = kDuracaoDaPergunta;
}

void Estado::Passar(const float dt, const float andou) {
    if (dt <= 0.0f) return;
    mAtaque = std::max(0.0f, mAtaque - dt);
    mDesdeOAtaque = std::min(mDesdeOAtaque + dt, kEntreAtaques);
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
