//
// O som do acerto de perto.
//

#include "SomDePerto.h"

#include <string>

#include "../../Motor/AudioSystem.h"

namespace {
    /// Acima do disparo do professor (Boss::kVolumeDoDisparo), para aparecer na musica, e abaixo do dano.
    constexpr int kVolume = 110;
    constexpr LimiteDeSom::Regra kRegra{2, 200};
}

void SomDePerto::Acertou(const std::size_t quem) {
    if (quem >= mSequencias.size()) return;
    const int tom = SequenciaDePerto::Acertar(mSequencias[quem]);
    if (tom == 0 || !mSom) return;
    mSom->SetSoundVolume(mSom->PlaySound("perto" + std::to_string(tom) + ".wav", false, "perto", kRegra), kVolume);
}

void SomDePerto::Errou(const std::size_t quem) {
    if (quem < mSequencias.size()) mSequencias[quem] = SequenciaDePerto::Estado{};
}

void SomDePerto::Avancar(const float deltaTime) {
    for (auto& s : mSequencias) SequenciaDePerto::Avancar(s, deltaTime);
}
