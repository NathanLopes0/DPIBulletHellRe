//
// O pincel das telas de escolha: caixas, molduras e desenhos feitos de pixels grandes.
//

#pragma once

#include <algorithm>
#include <cmath>
#include <SDL.h>

#include "Pincel.h"

/// O traco do titulo do jogo (Titulo.h) nos menus: tudo em blocos de kLado, canto em degraus, cor chapada
/// e contorno azul-marinho. Quem desenha com transparencia abre antes um Pincel::Misturando.
namespace Pixels {

    /// O lado de um pixel (px da tela do jogo).
    constexpr int kLado = 4;
    /// Quantos degraus tem o canto de uma caixa.
    constexpr int kDegraus = 2;
    /// O contorno do titulo.
    constexpr SDL_Color kMarinho{13, 19, 43, 255};

    /// O valor no pixel mais perto.
    inline int NaGrade(const float x) { return static_cast<int>(std::lround(x / static_cast<float>(kLado))) * kLado; }

    inline void Retangulo(SDL_Renderer* r, const int x, const int y, const int w, const int h) {
        if (w <= 0 || h <= 0) return;
        const SDL_Rect caixa{x, y, w, h};
        SDL_RenderFillRect(r, &caixa);
    }

    /// Uma caixa cheia de canto em degraus, sem um pixel desenhado duas vezes (a transparencia nao soma).
    inline void Caixa(SDL_Renderer* r, const int x, const int y, const int w, const int h, const int degraus,
                      const SDL_Color cor, const float alfa = 1.0f) {
        Pincel::Cor(r, cor, alfa);
        const int n = std::min(degraus, h / (2 * kLado));
        for (int k = 0; k < n; ++k) {
            const int recuo = (n - k) * kLado;
            Retangulo(r, x + recuo, y + k * kLado, w - 2 * recuo, kLado);
            Retangulo(r, x + recuo, y + h - (k + 1) * kLado, w - 2 * recuo, kLado);
        }
        Retangulo(r, x, y + n * kLado, w, h - 2 * n * kLado);
    }

    /// So a moldura dela, de um pixel, para dentro.
    inline void Moldura(SDL_Renderer* r, const int x, const int y, const int w, const int h, const int degraus,
                        const SDL_Color cor, const float alfa = 1.0f) {
        if (w < 2 * kLado || h < 2 * kLado) return;
        Pincel::Cor(r, cor, alfa);
        const int n = std::min(degraus, h / (2 * kLado) - 1);
        const int reto = std::max(0, n) * kLado;
        Retangulo(r, x + reto, y, w - 2 * reto, kLado);
        Retangulo(r, x + reto, y + h - kLado, w - 2 * reto, kLado);
        for (int k = 1; k < n; ++k) {
            const int recuo = (n - k) * kLado;
            for (const int linha : {y + k * kLado, y + h - (k + 1) * kLado}) {
                Retangulo(r, x + recuo, linha, kLado, kLado);
                Retangulo(r, x + w - recuo - kLado, linha, kLado, kLado);
            }
        }
        const int de = std::max(1, n) * kLado;
        Retangulo(r, x, y + de, kLado, h - 2 * de);
        Retangulo(r, x + w - kLado, y + de, kLado, h - 2 * de);
    }

    /// Uma fileira em xadrez: um pixel sim, um nao, a segunda linha trocada.
    inline void Xadrez(SDL_Renderer* r, const int x, const int y, const int w, const SDL_Color cor) {
        Pincel::Cor(r, cor);
        for (int c = 0; c * kLado < w; ++c) {
            const int largura = std::min(kLado, w - c * kLado);
            Retangulo(r, x + c * kLado, y + (c % 2) * kLado, largura, kLado);
        }
    }

    /// Os quatro cantos de mira em volta de uma caixa, cada braco com 'braco' pixels.
    inline void Cantoneiras(SDL_Renderer* r, const int x, const int y, const int w, const int h, const int braco,
                            const SDL_Color cor, const float alfa = 1.0f) {
        Pincel::Cor(r, cor, alfa);
        const int b = braco * kLado;
        for (const bool direita : {false, true}) {
            for (const bool embaixo : {false, true}) {
                Retangulo(r, direita ? x + w - b : x, embaixo ? y + h - kLado : y, b, kLado);
                Retangulo(r, direita ? x + w - kLado : x, embaixo ? y + h - b : y + kLado, kLado, b - kLado);
            }
        }
    }

    /// Um desenho escrito em linhas de texto, com o canto em (x, y): 'cor(letra)' da a cor de cada
    /// pixel, e o ponto e vazio.
    template <typename Linhas, typename CorDaLetra>
    void Desenho(SDL_Renderer* r, const int x, const int y, const int lado, const Linhas& linhas, CorDaLetra cor,
                 const float alfa = 1.0f) {
        int l = 0;
        for (const char* linha : linhas) {
            for (int c = 0; linha[c] != '\0'; ++c) {
                if (linha[c] == '.') continue;
                Pincel::Cor(r, cor(linha[c]), alfa);
                Retangulo(r, x + c * lado, y + l * lado, lado, lado);
            }
            ++l;
        }
    }
}
