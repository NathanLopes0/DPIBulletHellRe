//
// O que os arquivos do Ferreira (Ferreira*.cpp, um por prova) dividem: as contas pequenas, os
// textos e o ruido do desenho.
//

#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include <SDL_pixels.h>

#include "../../../Attacks/JogosDigitais.h"
#include "../../../Motor/Math.h"
#include "../../../Interface/Conforto.h"

namespace FerreiraComum {

    using Plataforma::Lado;

    inline float Mistura(const float a, const float b, const float u) {
        return a + (b - a) * u;
    }

    inline std::string Inteiro(const float x) {
        return std::to_string(static_cast<int>(std::lround(x)));
    }

    /// Se pisca aceso em 't', a cada 'periodo' segundos.
    inline bool Aceso(const float t, const float periodo) {
        return static_cast<int>(std::floor(t / Conforto::Metade(periodo))) % 2 == 0;
    }

    /// Um numero de 0 a 1 que parece sorteado, de 'k' e do quadro: so para o desenho (o glitch, o
    /// confete), sem mexer no sorteio da luta.
    inline float Ruido(const int k, const float relogio) {
        const float x = std::sin(static_cast<float>(k) * 12.9898f + std::floor(relogio * 30.0f) * 78.233f) * 43758.5453f;
        return x - std::floor(x);
    }

    /// O mesmo, so de 'k': sempre o mesmo numero para o mesmo 'k'.
    inline float Sorte(const int k) {
        return Ruido(k, 0.0f);
    }

    /// A cor com 'alfa' (0 a 1) da opacidade dela.
    inline SDL_Color ComAlfa(SDL_Color cor, const float alfa) {
        cor.a = static_cast<Uint8>(std::clamp(static_cast<float>(cor.a) * alfa, 0.0f, 255.0f));
        return cor;
    }

    inline Vector2 RumoDe(const float graus) {
        const float a = Math::ToRadians(graus);
        return Vector2(Math::Cos(a), Math::Sin(a));
    }

    /// Onde a reta que sai de 'de' no rumo 'rumo' deixa o campo.
    inline Vector2 AteABorda(const Vector2 de, const Vector2 rumo, const JogosDigitais::Campo& c) {
        float t = 4000.0f;
        if (rumo.x > 1e-4f) t = std::min(t, (c.x + c.w - de.x) / rumo.x);
        if (rumo.x < -1e-4f) t = std::min(t, (c.x - de.x) / rumo.x);
        if (rumo.y > 1e-4f) t = std::min(t, (c.y + c.h - de.y) / rumo.y);
        if (rumo.y < -1e-4f) t = std::min(t, (c.y - de.y) / rumo.y);
        return de + rumo * std::max(0.0f, t);
    }

    /// O que o placar diz num lado: para onde a gravidade puxa.
    inline std::string AnuncioDoLado(const Lado l) {
        switch (Gravidade::DesafioDo(l)) {
            case Gravidade::Desafio::Pulos:   return "fisica.gravidade = CHÃO";
            case Gravidade::Desafio::Lancas:  return "fisica.gravidade = ESQUERDA";
            case Gravidade::Desafio::Chuva:   return "fisica.gravidade = TETO";
            case Gravidade::Desafio::Esteira: return "fisica.gravidade = DIREITA";
        }
        return "";
    }
}
