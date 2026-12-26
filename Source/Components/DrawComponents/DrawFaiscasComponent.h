//
// As faiscas em volta de uma caixa, e as ondas que saem dela.
//

#pragma once

#include <SDL_pixels.h>

#include "DrawComponent.h"

/// Cruzinhas que piscam na beirada de uma caixa centrada no ator, como as do titulo do menu: a faixa do
/// Modo Semestre enquanto ela e novidade, e a carta que fecha um combo ou uma conexao. Quando a carta e
/// escolhida, saem tambem as ondas (Destaque::OndaDaCarta).
class DrawFaiscasComponent : public DrawComponent {

public:
    DrawFaiscasComponent(class Actor* owner, int largura, int altura, SDL_Color cor, int quantas, int drawOrder);

    void Draw(SDL_Renderer* renderer) override;

    void SetTempo(const float t) { mTempo = t; }
    /// O tamanho da caixa: muda quando a carta encolhe.
    void SetTamanho(const int largura, const int altura) { mLargura = largura; mAltura = altura; }
    /// Quanto as faiscas aparecem (0 a 1).
    void SetForca(const float forca) { mForca = forca; }
    /// Ha quantos segundos as ondas partiram; negativo, sem ondas.
    void SetOndas(const float desde) { mOndas = desde; }

private:
    int mLargura;
    int mAltura;
    SDL_Color mCor;
    int mQuantas;
    float mTempo = 0.0f;
    float mForca = 1.0f;
    float mOndas = -1.0f;
};
