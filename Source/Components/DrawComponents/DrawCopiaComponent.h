//
// A copia de quem joga, com defeito.
//

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "DrawAnimatedComponent.h"
#include "../../Curso/Aprendizados/Catalogo.h"

/// O desenho de quem joga como saiu da area de transferencia do motor do jogo (CopiasDaFinal.h): em faixas fora do
/// lugar, com as cores separadas e uns pedacos sem textura (Defeito.h), e em cima dele o simbolo da classe do que ela
/// copiou.
class DrawCopiaComponent : public DrawAnimatedComponent {
public:
    using DrawAnimatedComponent::DrawAnimatedComponent;

    void Draw(SDL_Renderer* renderer) override;

    /// Quanto dela se ve ('opacidade', 0 a 1), quanto ela falha ('forca', 0 a 1), com que semente, e a cor do contorno.
    void DefinirDefeito(float opacidade, float forca, std::uint32_t semente, SDL_Color contorno);
    /// O simbolo em cima dela, com 'luz' (0 a 1) e 'raio' px; sem classe, nada.
    void DefinirClasse(std::optional<Aprendizados::Tipo> tipo, float luz, float raio);

private:
    float mOpacidadeDela = 1.0f;
    float mForca = 0.0f;
    std::uint32_t mSemente = 0;
    SDL_Color mContornoDela{255, 60, 230, 200};
    std::optional<Aprendizados::Tipo> mClasse;
    float mLuzDaClasse = 0.0f;
    float mRaioDaClasse = 9.0f;
};
