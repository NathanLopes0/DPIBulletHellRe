//
// O som do acerto de perto.
//

#pragma once

#include <array>
#include <cstddef>

#include "../../Interface/SequenciaDePerto.h"

class AudioSystem;

/// Toca o som de quem pergunta de perto, mais agudo a cada toque da sequencia (SequenciaDePerto). Em dupla, cada um
/// tem a sua.
class SomDePerto {
public:
    /// 'som' pode ser nulo.
    explicit SomDePerto(AudioSystem* som) : mSom(som) {}

    /// O aluno 'quem' acertou o professor de perto.
    void Acertou(std::size_t quem);
    /// 'quem' perdeu nota: a sequencia dele volta ao comeco.
    void Errou(std::size_t quem);
    /// Um quadro.
    void Avancar(float deltaTime);

private:
    AudioSystem* mSom;
    std::array<SequenciaDePerto::Estado, 2> mSequencias;
};
