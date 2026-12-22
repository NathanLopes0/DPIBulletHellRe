//
// Segmentos de reta desenhados: ponteiros, buscas e chamadas no campo.
//

#pragma once

#include <vector>
#include <SDL_pixels.h>
#include <SDL_render.h>

#include "DrawComponent.h"
#include "../../Motor/Math.h"

/// Desenha uma lista de segmentos, cada um com a sua cor, em coordenadas de tela - e nao relativas
/// ao dono, como os outros desenhos. Tambem retangulos e triangulos cheios (translucidos, por baixo das
/// linhas) e luz (que soma ao que esta embaixo).
class DrawLinhasComponent : public DrawComponent {
public:
    struct Linha {
        Vector2 de;
        Vector2 ate;
        SDL_Color cor;
    };

    DrawLinhasComponent(class Actor* owner, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

    void Limpar() {
        mLinhas.clear();
        mRetangulos.clear();
        mCheios.clear();
        mLuzes.clear();
    }
    void Acrescentar(const Vector2& de, const Vector2& ate, const SDL_Color cor) {
        mLinhas.push_back({de, ate, cor});
    }
    /// Um retangulo cheio de 'de' a 'ate' (os cantos opostos).
    void Preencher(const Vector2& de, const Vector2& ate, const SDL_Color cor) {
        mRetangulos.push_back({de, ate, cor});
    }
    /// Um triangulo cheio, embaixo das linhas.
    void Triangulo(const Vector2& a, const Vector2& b, const Vector2& c, SDL_Color cor);
    /// Uma luz redonda em 'centro': 'cor' no meio, apagando ate a borda, a 'raio' px. Soma ao que esta
    /// embaixo, sem cobrir nada.
    void Clarear(const Vector2& centro, const float raio, const SDL_Color cor) { mLuzes.push_back({centro, raio, cor}); }
    [[nodiscard]] size_t Quantas() const { return mLinhas.size(); }
    /// Um brilho em volta de cada linha, da cor dela: 'largura' px para cada lado, com 'forca' (0 a 1) da
    /// opacidade dela no meio e nada na borda. Soma como a luz. Sem chamar, nao ha brilho.
    void DefinirBrilho(const float largura, const float forca) {
        mLarguraDoBrilho = largura;
        mForcaDoBrilho = forca;
    }

private:
    struct Luz {
        Vector2 centro;
        float raio;
        SDL_Color cor;
    };
    /// As luzes e o brilho das linhas, numa chamada so. A luz e um leque, com o centro aceso e a borda
    /// apagada; o brilho, duas faixas, uma de cada lado da linha, acesas no meio.
    void DesenharALuz(SDL_Renderer* renderer);
    void PorALuz(const Luz& luz);
    void PorOBrilho(const Linha& l);

    std::vector<Linha> mLinhas;
    std::vector<Linha> mRetangulos;
    /// Os triangulos cheios, tres vertices de cada vez.
    std::vector<SDL_Vertex> mCheios;
    std::vector<Luz> mLuzes;
    float mLarguraDoBrilho = 0.0f;
    float mForcaDoBrilho = 0.0f;
    /// Os vertices da luz do quadro; guardados so para nao alocar de novo a cada um.
    std::vector<SDL_Vertex> mVertices;
    std::vector<int> mIndices;
};
