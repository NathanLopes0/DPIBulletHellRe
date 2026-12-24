//
// As etapas de uma fase: a lista das duracoes de cada uma e o relogio da fase.
//

#pragma once

#include <array>
#include <cstddef>

namespace Etapas {

    /// A etapa em curso 't' segundos depois do comeco da fase. Passada a ultima, continua nela.
    template <std::size_t N>
    [[nodiscard]] constexpr int NoTempo(const std::array<float, N>& duracoes, const float t) {
        static_assert(N > 0, "uma fase tem ao menos uma etapa");
        float fim = 0.0f;
        for (std::size_t k = 0; k < N; ++k) {
            fim += duracoes[k];
            if (t < fim) return static_cast<int>(k);
        }
        return static_cast<int>(N) - 1;
    }

    /// Em que segundo da fase a etapa 'etapa' comeca.
    template <std::size_t N>
    [[nodiscard]] constexpr float ComecoDa(const std::array<float, N>& duracoes, const std::size_t etapa) {
        float comeco = 0.0f;
        for (std::size_t k = 0; k < etapa && k < N; ++k) comeco += duracoes[k];
        return comeco;
    }
}
