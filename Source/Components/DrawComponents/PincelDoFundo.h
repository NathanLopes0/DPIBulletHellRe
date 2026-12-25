//
// O pincel do desenho do fundo da batalha.
//

#pragma once

#include <SDL.h>

#include "../../Interface/FundoDoCampo.h"

/// Desenha as cenas de CenasDoFundo.h, em pixels do campo (kLargura x kAltura), numa textura pequena que
/// depois aparece ampliada e sem foco: por isso o traco fino engrossa, e o texto vira so a mancha dele.
class PincelDoFundo {
public:
    using Rgb = FundoDoCampo::Rgb;
    static constexpr float kLargura = 1200.0f;
    static constexpr float kAltura = 720.0f;
    static constexpr float kVolta = 6.2831853f;

    /// 'a' e 'b': as duas cores da materia. 't': o tempo da luta, em segundos.
    PincelDoFundo(SDL_Renderer* renderer, const Rgb a, const Rgb b, const float t) : a(a), b(b), t(t), mR(renderer) {}

    const Rgb a, b;
    const float t;

    void Linha(float x0, float y0, float x1, float y1, float luz, Rgb cor, float grossura = 2.0f) const;
    void Seta(float x0, float y0, float x1, float y1, float luz, Rgb cor) const;
    void Cheia(float x, float y, float w, float h, float luz, Rgb cor) const;
    void Caixa(float x, float y, float w, float h, float luz, Rgb cor) const;
    void Elipse(float x, float y, float rx, float ry, float luz, Rgb cor, float grossura = 2.0f, float ate = kVolta) const;
    void Anel(const float x, const float y, const float r, const float luz, const Rgb cor, const float grossura = 2.0f) const {
        Elipse(x, y, r, r, luz, cor, grossura);
    }
    void Disco(float x, float y, float r, float luz, Rgb cor) const;
    /// Um clarao que apaga ate a borda.
    void Clarao(float x, float y, float r, float luz, Rgb cor) const;
    /// Uma linha de texto com 'letras' letras de 'altura' pixels.
    void Escrita(float x, float y, int letras, float altura, float luz, Rgb cor) const;

private:
    SDL_Renderer* mR;
    [[nodiscard]] SDL_Vertex Ponto(float x, float y, Rgb cor, float luz) const;
    void Roda(float x, float y, float r, float luz, Rgb cor, float miolo) const;
};
