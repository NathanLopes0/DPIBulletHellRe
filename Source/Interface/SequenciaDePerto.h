//
// Os acertos de perto em sequencia: que som cada um toca.
//

#pragma once

/// Um acerto de perto vale mais (Nota::FatorDePerto), e quem acerta ouve: um som que fica mais agudo enquanto os
/// acertos de perto vem, e volta ao mais grave quando param.
namespace SequenciaDePerto {

    struct Estado {
        int acertos = 0;      ///< os de perto, nesta sequencia
        float desde = 0.0f;   ///< segundos desde o ultimo
    };

    /// Quanto a sequencia espera pelo proximo acerto.
    constexpr float kEspera = 0.8f;
    /// Um toque a cada tantos acertos, a comecar do primeiro: sao uns sete por segundo, e todos seriam uma campainha.
    constexpr int kAcertosPorToque = 4;
    /// Os tons do som, do mais grave ao mais agudo ("perto1.wav" a "perto4.wav").
    constexpr int kTons = 4;

    /// Um acerto de perto. Devolve o tom do som que ele toca, de 1 a kTons; 0, nenhum.
    int Acertar(Estado& e);

    /// Um quadro de 'dt' segundos.
    void Avancar(Estado& e, float dt);
}
