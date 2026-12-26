//
// Quando o desenho do fundo da batalha aparece, e quando ele some.
//

#include "AparicaoDoFundo.h"

#include <algorithm>

void AparicaoDoFundo::TrocarDeFase(const std::string& fase) {
    mNaFase = 0.0f;
    mFinal = fase == "StateFinal";
}

void AparicaoDoFundo::Passar(const float dt) {
    if (dt <= 0.0f) return;
    if (mNaFase < kFica) mDesenho = std::min(1.0f, mDesenho + dt / kAparece);
    else mDesenho = std::max(0.0f, mDesenho - dt / kSome);
    mNaFase += dt;
    mPerigo = std::clamp(mPerigo + (mFinal ? dt : -dt) / kEsquenta, 0.0f, 1.0f);
}
