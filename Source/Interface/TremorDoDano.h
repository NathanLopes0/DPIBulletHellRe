//
// O tremor da tela quando o aluno perde nota: quanto ela sai do lugar.
//

#pragma once

#include <cmath>

#include "../Motor/Math.h"

/// Um tremor bem pequeno, junto com o som do dano: poucos pixels, que se apagam depressa. Sai so do tempo, sem
/// o sorteio da luta: desenhar nao muda a partida.
namespace TremorDoDano {

    constexpr float kDuracao = 0.24f;
    /// O maior afastamento, em px do jogo.
    constexpr float kForca = 4.0f;

    /// Quanto a tela sai do lugar 't' segundos depois do dano. Fora do tremor (antes de 0 e de kDuracao em diante), nada.
    inline Vector2 Deslocamento(const float t) {
        if (t < 0.0f || t >= kDuracao) return Vector2::Zero;
        const float resta = 1.0f - t / kDuracao;
        const float a = kForca * resta * resta;
        // Comeca fora do lugar: o primeiro quadro ja e o do baque.
        return Vector2(a * std::cos(t * 72.0f), 0.7f * a * std::cos(t * 55.0f + 0.8f));
    }
}
