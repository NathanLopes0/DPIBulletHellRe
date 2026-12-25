//
// Um botao pequeno desenhado com linhas, no meio do que a cena ja desenha.
//

#include "BotaoEmLinhas.h"

#include <algorithm>
#include <cmath>

#include "DrawLinhasComponent.h"
#include "../../Interface/Botoes.h"
#include "../../Regras/PontoExtra.h"

void BotaoEmLinhas::Desenhar(DrawLinhasComponent& linhas, const Vector2 centro, const char simbolo, const bool tecla,
                             const bool apertado, const Jeito& jeito) {
    // A sombra embaixo, o corpo (aceso quando apertado), a borda e o simbolo escuro.
    constexpr SDL_Color escuro{18, 20, 30, 235}, aceso{255, 214, 90, 255}, branco{240, 244, 255, 255};
    const float r = jeito.raio;
    const auto corpo = [&](const Vector2 meio, const SDL_Color cor) {
        if (tecla) {
            linhas.Preencher(meio + Vector2(-r, -r), meio + Vector2(r, r), cor);
            return;
        }
        for (float dy = -r; dy < r; dy += 1.0f) {
            const float y = dy + 0.5f;
            const float meia = std::sqrt(std::max(0.0f, r * r - y * y));
            linhas.Preencher(meio + Vector2(-meia, dy), meio + Vector2(meia, dy + 1.0f), cor);
        }
    };
    const Vector2 c = centro + Vector2(0.0f, apertado ? 2.0f : 0.0f);
    if (!apertado) corpo(centro + Vector2(0.0f, 2.0f), escuro);
    corpo(c, apertado ? aceso : jeito.apagado);
    if (tecla) {
        const Vector2 cantos[] = {c + Vector2(-r, -r), c + Vector2(r, -r), c + Vector2(r, r), c + Vector2(-r, r)};
        for (int k = 0; k < 4; ++k) linhas.Acrescentar(cantos[k], cantos[(k + 1) % 4], branco);
    } else {
        for (const auto& [a, b] : PontoExtra::Anel(c, r, 20)) linhas.Acrescentar(a, b, branco);
    }
    for (const auto& [a, b] : Botoes::Tracos(simbolo, c, jeito.letra)) linhas.Acrescentar(a, b, escuro);
}
