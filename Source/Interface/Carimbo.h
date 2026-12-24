//
// O carimbo de "MATRICULADO", entre escolher a materia e a tela trocar.
//

#pragma once

#include <algorithm>
#include <cmath>

/// O carimbo cai grande, ainda uma sombra, bate, espreme um pouco e fica, enquanto o fundo escurece. Tudo cabe na espera da
/// Confirmacao (Confirmacao.h), que o botao de novo pula. Puro: so contas do tempo desde a escolha.
namespace Carimbo {

    /// A espera inteira, da escolha a troca de tela.
    constexpr float kDuracao = 0.64f;
    /// Quando ele comeca a cair, e quando bate.
    constexpr float kCai = 0.08f;
    constexpr float kBate = 0.24f;
    /// O tamanho de quando ainda esta no ar, e quanto ele espreme ao bater.
    constexpr float kNoAr = 2.6f;
    constexpr float kEspreme = 0.10f;

    /// O tamanho dele aos 't' segundos: 0 antes de cair, 1 parado.
    inline float Escala(const float t) {
        if (t < kCai) return 0.0f;
        if (t < kBate) {
            const float u = (t - kCai) / (kBate - kCai);
            return kNoAr + (1.0f - kNoAr) * u * u;
        }
        const float d = t - kBate;
        return 1.0f - kEspreme * std::exp(-d * 22.0f) * std::cos(d * 46.0f);
    }

    /// Quanto o fundo escurece (0 a 1), para o carimbo se ler por cima da grade.
    inline float Fundo(const float t) { return std::clamp((t - kCai) / (kBate - kCai), 0.0f, 1.0f); }

    /// Os respingos da batida: quanto ja andaram (0 a 1); negativo antes dela.
    constexpr float kVidaDoRespingo = 0.34f;
    inline float Respingo(const float t) {
        if (t < kBate) return -1.0f;
        const float u = std::min(1.0f, (t - kBate) / kVidaDoRespingo);
        return 1.0f - (1.0f - u) * (1.0f - u);
    }
}
