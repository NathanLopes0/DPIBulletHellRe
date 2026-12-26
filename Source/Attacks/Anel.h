//
// A geometria do anel cheio que mira.
//

#pragma once

/// Um anel de n tiros no leque da WaveAttack, com um deles sempre na direcao do alvo.
namespace Anel {

    /// A abertura (graus) de um anel cheio de n tiros: o ultimo fica a um passo do primeiro.
    constexpr float Abertura(const int n) {
        return n <= 1 ? 0.0f : 360.0f * static_cast<float>(n - 1) / static_cast<float>(n);
    }

    /// O centro do leque para um tiro cair em 'alvo' (graus): com n par, o meio do leque e um vao, e o anel
    /// gira meio passo.
    constexpr float Centro(const int n, const float alvo) {
        if (n <= 0 || n % 2 == 1) return alvo;
        return alvo - 180.0f / static_cast<float>(n);
    }
}
