//
// O cursor de pixels em volta da opcao em foco, e o estouro de quando ela e escolhida.
//

#pragma once

#include <SDL_pixels.h>

#include "DrawComponent.h"
#include "../../Motor/Math.h"

/// Centrado no ator. Duas setas dentro da linha de um menu, ou duas garras abracando o losango de uma
/// materia: elas chegam de fora em poucos quadros e depois vao e voltam um pixel. Escolhida a opcao,
/// pixels saltam dela (Interface/Confirmacao.h). Quem anda com o tempo e a cena.
class DrawCursorDeMenuComponent : public DrawComponent {

public:
    enum class Forma {
        Setas,     ///< na linha de um menu
        Garras,    ///< em volta de um losango
        Nenhuma,   ///< so o estouro, para quem ja tem o proprio foco (DrawCartaoComponent)
    };

    DrawCursorDeMenuComponent(class Actor* owner, Forma forma, int largura, int altura, SDL_Color cor, int drawOrder);

    void Draw(SDL_Renderer* renderer) override;

    /// Os segundos desde que o cursor chegou nesta opcao.
    void SetTempo(const float t) { mTempo = t; }
    /// Os segundos desde a escolha (Confirmacao::Tempo); negativo sem nenhuma.
    void SetEscolha(const float t) { mEscolha = t; }
    void SetCor(const SDL_Color cor) { mCor = cor; }

private:
    void DesenharSetas(SDL_Renderer* r, int x, int y) const;
    void DesenharGarras(SDL_Renderer* r, int x, int y) const;
    /// De que ponto da beirada, a partir do meio, sai o pixel 'k' do estouro.
    [[nodiscard]] Vector2 OndeSai(int k) const;
    void DesenharEstouro(SDL_Renderer* r, int x, int y) const;

    Forma mForma;
    int mLargura;
    int mAltura;
    SDL_Color mCor;
    float mTempo = 0.0f;
    float mEscolha = -1.0f;
};
