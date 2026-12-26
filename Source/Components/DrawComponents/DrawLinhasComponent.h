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
    /// Uma luz redonda em 'centro': 'cor' no meio, mais fraca em dois degraus ate a borda, a 'raio' px. Soma ao que esta
    /// embaixo, sem cobrir nada.
    void Clarear(const Vector2& centro, const float raio, const SDL_Color cor) { mLuzes.push_back({centro, raio, cor}); }
    [[nodiscard]] size_t Quantas() const { return mLinhas.size(); }
    /// Quanto ja se desenhou no quadro, para saber depois o que veio desde aqui.
    struct Marca {
        size_t linhas;
        size_t retangulos;
        size_t vertices;
    };
    [[nodiscard]] Marca Marcar() const { return {mLinhas.size(), mRetangulos.size(), mCheios.size()}; }
    /// Chama 'ver' com dois pontos opostos de cada linha, retangulo e lado de triangulo desde 'marca'. A luz, que nao
    /// cobre nada, fica de fora.
    template <typename Ver>
    void Desde(const Marca& marca, Ver&& ver) const {
        for (size_t k = marca.linhas; k < mLinhas.size(); ++k) ver(mLinhas[k].de, mLinhas[k].ate);
        for (size_t k = marca.retangulos; k < mRetangulos.size(); ++k) ver(mRetangulos[k].de, mRetangulos[k].ate);
        for (size_t k = marca.vertices; k < mCheios.size(); ++k) {
            const SDL_FPoint& a = mCheios[k].position;
            const SDL_FPoint& b = mCheios[k % 3 == 2 ? k - 2 : k + 1].position;
            ver(Vector2(a.x, a.y), Vector2(b.x, b.y));
        }
    }
    /// As linhas em pixels grandes, de 'lado' px, com um pixel de brilho de cada lado: a cor da linha com
    /// 'forca' (0 a 1) da opacidade dela, somando como a luz. Sem chamar, a linha e fina e sem brilho.
    void DefinirPixels(const int lado, const float forca) {
        mLado = lado;
        mForcaDoBrilho = forca;
    }

private:
    struct Luz {
        Vector2 centro;
        float raio;
        SDL_Color cor;
    };
    /// A luz, em tres discos de pixels, um dentro do outro.
    void DesenharAsLuzes(SDL_Renderer* renderer) const;
    /// Os triangulos cheios em pixels de mLado.
    void DesenharCheiosEmPixels(SDL_Renderer* renderer) const;
    /// A linha 'l' em pixels de mLado: os dela, e os do brilho, um de cada lado.
    void DesenharEmPixels(SDL_Renderer* renderer, const Linha& l);

    std::vector<Linha> mLinhas;
    std::vector<Linha> mRetangulos;
    /// Os triangulos cheios, tres vertices de cada vez.
    std::vector<SDL_Vertex> mCheios;
    std::vector<Luz> mLuzes;
    int mLado = 0;   ///< o lado do pixel das linhas; zero, a linha fina
    float mForcaDoBrilho = 0.0f;
    /// Os pixels de uma linha e do brilho dela; guardados so para nao alocar de novo a cada uma.
    std::vector<SDL_Rect> mPixels;
    std::vector<SDL_Rect> mPixelsDoBrilho;
};
