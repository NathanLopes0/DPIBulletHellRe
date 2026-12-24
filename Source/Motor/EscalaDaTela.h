//
// Quantos pixels da tela cabem num pixel do jogo.
//

#pragma once

#include <algorithm>
#include <cmath>
#include <SDL_render.h>

/// O fator com que o SDL amplia a tela logica (1200x800) na janela ou na tela cheia. Quem desenha na
/// resolucao real (o texto, o fundo do campo) usa este numero, e redesenha quando ele muda.
inline float EscalaDaTela(SDL_Renderer* renderer) {
    float sx = 1.0f, sy = 1.0f;
    if (renderer) SDL_RenderGetScale(renderer, &sx, &sy);
    // Fora disso e uma janela que nao existe na pratica: a textura nao cresce sem limite.
    return std::clamp(std::min(sx, sy), 0.5f, 4.0f);
}

/// A coordenada 'x' do jogo no comeco do pixel do monitor em que ela cai, com a ampliacao 'escala' (o
/// SDL_RenderGetScale do eixo). Sem ampliacao, e o pixel do jogo.
inline float NoPixelDaTela(const float x, const float escala) {
    if (escala <= 0.0f || escala == 1.0f) return std::trunc(x);
    // Um triz para dentro do pixel: a divisao arredondada para baixo cairia no anterior.
    return (std::floor(x * escala) + 0.01f) / escala;
}
