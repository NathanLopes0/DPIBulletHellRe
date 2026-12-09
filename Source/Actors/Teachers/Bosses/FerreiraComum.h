//
// O que os arquivos do Ferreira (Ferreira*.cpp, um por prova) dividem: as contas pequenas, os
// textos e o ruido do desenho.
//

#pragma once

#include <cmath>
#include <string>

#include "../../../Attacks/JogosDigitais.h"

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
        return static_cast<int>(std::floor(t / periodo)) % 2 == 0;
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

    /// O que o placar diz num lado: para onde a gravidade puxa, e o que fazer nele.
    inline std::string AnuncioDoLado(const Lado l) {
        switch (Gravidade::DesafioDo(l)) {
            case Gravidade::Desafio::Pulos:   return "gravidade = CHÃO: PULE as caixas (segure para ir alto)";
            case Gravidade::Desafio::Lancas:  return "gravidade = ESQUERDA: lança de baixo, PULE; de cima, FIQUE";
            case Gravidade::Desafio::Chuva:   return "gravidade = TETO: fuja dos blocos e PULE as fagulhas";
            case Gravidade::Desafio::Esteira: return "gravidade = DIREITA: ande CONTRA a esteira e pule os espinhos";
        }
        return "";
    }
}
