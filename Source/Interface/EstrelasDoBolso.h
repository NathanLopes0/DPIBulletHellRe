//
// As estrelas do Ponto Extra guardadas no bolso: onde cada uma fica em volta do aluno.
//

#pragma once

#include <array>
#include <cstddef>

#include "../Motor/Math.h"

/// O bolso de cada aluno, em estrelas que giram perto dele. Quem as desenha e o BattleHUD, e quem precisa desviar delas
/// (os desenhos dos poderes, PoderesDoAluno::Campo) le daqui ate onde elas vao. Puro: so contas.
namespace EstrelasDoBolso {

    /// Quantas cabem no bolso de sempre, e no maior de todos (o do vetor dinamico, no Modo Semestre).
    constexpr std::size_t kDeSempre = 3;
    constexpr std::size_t kMaximo = 6;

    /// Quao longe do aluno elas ficam, e quanto isso vai e volta quando elas respiram (px).
    constexpr float kDistancia = 45.0f;
    constexpr float kRespira = 5.0f;
    /// O lado do desenho de uma (Icons/DPIBHPowerIcon), e quantas vezes maior ele aparece.
    constexpr float kLado = 16.0f;
    constexpr float kEscala = 1.5f;
    /// Ate onde elas vao, do centro do aluno (px).
    constexpr float kAte = kDistancia + kRespira + 0.5f * kEscala * kLado;

    /// Onde fica a estrela 'k' de um bolso em que cabem 'cabem', a 'distancia' px do aluno. As tres de sempre: a direita,
    /// embaixo e a esquerda. As do bolso maior dividem a mesma meia volta de baixo: em cima dele moram os desenhos dos
    /// poderes.
    [[nodiscard]] inline Vector2 Lugar(const std::size_t k, const std::size_t cabem, const float distancia) {
        if (cabem <= kDeSempre) {
            const std::array<Vector2, kDeSempre> lugares{Vector2(distancia, 0.0f), Vector2(0.0f, distancia), Vector2(-distancia, 0.0f)};
            return lugares[k % kDeSempre];
        }
        // Das pontas para o meio, uma de cada lado.
        constexpr std::array<int, kMaximo> kVez{0, 5, 2, 3, 1, 4};
        const float a = Math::Pi * static_cast<float>(kVez[k % kMaximo]) / static_cast<float>(kMaximo - 1);
        return Vector2(Math::Cos(a), Math::Sin(a)) * distancia;
    }
}
