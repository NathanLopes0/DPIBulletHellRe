//
// A moldura dos cosmeticos: a arte em volta do campo da prova.
//

#pragma once

#include <array>
#include <cstddef>
#include <optional>

#include <SDL_rect.h>
#include <SDL_render.h>

#include "DrawComponent.h"

/// A arte nos dois trilhos, no rodape embaixo da barra da nota e, em tela cheia, nas faixas que sobram dos lados
/// do jogo (EnfeitesDaTela). O campo, a linha dos trilhos e a faixa do "prof" ficam como estao: quem os desenha e
/// o DrawMolduraDoCampoComponent.
class DrawMolduraEnfeitadaComponent : public DrawComponent {
public:
    /// O que vai num lado; sem textura, nada.
    struct Lado {
        SDL_Texture* textura = nullptr;
        SDL_Texture* rodape = nullptr;
        int quadros = 1;
        float porSegundo = 0.0f;
    };

    DrawMolduraEnfeitadaComponent(class Actor* owner, int drawOrder);

    void Update(float deltaTime) override;
    void Draw(SDL_Renderer* renderer) override;

    /// O lado esquerdo e o direito; o rodape de cada um vai ate o meio.
    void Vestir(const Lado& esquerdo, const Lado& direito) { mLados = {esquerdo, direito}; }
    /// Na loja: dentro desta caixa, com 'colunas' pixels da arte de cada lado, e a janela passeando pela altura
    /// dela (EnfeitesDaTela::AlturaDaVitrine).
    void NaVitrine(const SDL_Rect& caixa, int colunas) { mVitrine = Vitrine{caixa, colunas}; }
    /// A luz das faixas de fora do jogo, de 0 (nada) a 1: os veus das telas (o carregamento, a pausa) so cobrem o
    /// jogo, e sem isto elas ficariam acesas em volta deles.
    void SetLuzDeFora(const float luz) { mLuzDeFora = luz; }

private:
    struct Vitrine {
        SDL_Rect caixa{};
        int colunas = 0;
    };

    /// Um pedaco da arte do lado 'qual' (0, o esquerdo), em pixels dela, com o canto de cima em (x, y).
    void DesenharLado(SDL_Renderer* r, std::size_t qual, const SDL_Rect& pedaco, float x, float y, float luz = 1.0f) const;
    void DesenharRodape(SDL_Renderer* r, const SDL_Rect& faixa) const;
    /// As faixas que sobram dos lados do jogo, de 'w' x 'h' pixels dele.
    void DesenharForaDoJogo(SDL_Renderer* r, int w, int h) const;

    std::array<Lado, 2> mLados{};
    std::optional<Vitrine> mVitrine;
    float mLuzDeFora = 1.0f;
    float mTempo = 0.0f;
};
