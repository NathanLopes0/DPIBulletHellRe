//
// A nota que o aluno ganha perguntando de perto: o numero que cresce ao lado do professor.
//

#pragma once

/// Um acerto de perto vale mais (Nota::FatorDePerto), mas sao varios por segundo: um numero para cada um viraria
/// uma nuvem. Aqui eles se somam num numero so, que cresce enquanto os acertos de perto vem e some quando param.
namespace SomaDePerto {

    struct Estado {
        float total = 0.0f;   ///< a nota ganha de perto, nesta sequencia
        float desde = 0.0f;   ///< segundos desde o ultimo acerto de perto
        float pulo = 0.0f;    ///< 0 a 1: o salto que o numero da a cada acerto
        int toques = 0;       ///< quantos sons esta sequencia ja pediu
    };

    /// Quanto a sequencia espera pelo proximo acerto, e quanto leva para sumir depois disso.
    constexpr float kEspera = 0.8f;
    constexpr float kSome = 0.2f;
    /// O salto se apaga a isto por segundo.
    constexpr float kApagaPulo = 7.0f;
    /// O tamanho do numero parado; no alto do salto, ele e 1.
    constexpr float kParado = 0.8f;
    /// A cada tantos pontos de nota, um som; o primeiro, logo no primeiro acerto.
    constexpr float kEntreToques = 1.5f;
    /// Os tons do som, do mais grave ao mais agudo ("perto1.wav" a "perto4.wav").
    constexpr int kTons = 4;

    /// Um acerto de perto que subiu a nota 'ganho'. Devolve o tom do som que ele toca, de 1 a kTons, cada vez mais
    /// agudo; 0, nenhum. O acerto que nao sobe a nota (ela ja esta cheia) nao conta.
    int Somar(Estado& e, float ganho);

    /// Um quadro de 'dt' segundos.
    void Avancar(Estado& e, float dt);

    [[nodiscard]] bool Visivel(const Estado& e);

    /// O tamanho do numero agora, de 0 (sumiu) a 1 (o alto do salto).
    [[nodiscard]] float Escala(const Estado& e);
}
