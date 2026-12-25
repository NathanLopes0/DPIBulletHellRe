//
// A final do Mauro (INF 281): a programacao nao linear - a descida e os minimos locais.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"

/// O campo e um terreno visto de cima, em curvas de nivel, com tres vales. As bolinhas nascem na borda e
/// descem o gradiente: cada uma cai no vale mais perto dela, e nao no mais fundo. No fundo de cada vale ha
/// uma bala, mas so a do minimo global - o vale com mais curvas de nivel - nao e papel vazio. O aluno anda
/// pelos divisores, onde quase nada passa, e entra no vale certo entre um anel e outro. De tempos em tempos
/// o professor recomeca de outro ponto, e o terreno muda.
namespace Descida {

    constexpr const char* kFase = "StateFinal";
    constexpr const char* kGatilhoDaBolinha = "bolinha";

    struct Vale {
        Vector2 onde;           ///< em pixels
        float fundo = 1.0f;     ///< a profundidade: o global e o maior
        float raio = 115.0f;    ///< a largura
    };

    constexpr int kVales = 3;
    constexpr float kFundoDoGlobal = 1.0f;
    constexpr float kFundoDoLocal = 0.55f;
    /// As curvas de nivel que se desenham em cada um.
    constexpr int kCurvasDoGlobal = 5;
    constexpr int kCurvasDoLocal = 2;

    /// Tres vales, um em cada terco do campo ('largura' x 'altura', do canto 'de'), longe do professor e um do
    /// outro. Um so e o global.
    std::vector<Vale> Terreno(Vector2 de, float largura, float altura, Variacao::Sorteio& s);

    /// A altura do terreno em 'p' (negativa nos vales) e para onde se desce dali (unitario; zero no plano).
    float Altura(const std::vector<Vale>& vales, Vector2 p);
    Vector2 Rumo(const std::vector<Vale>& vales, Vector2 p);

    /// O minimo global (-1 sem vale) e o vale em cujo fundo 'p' esta (-1: em nenhum).
    int Global(const std::vector<Vale>& vales);
    constexpr float kNoFundo = 16.0f;
    int NoFundoDe(const std::vector<Vale>& vales, Vector2 p);

    struct Degrau {
        float entreBolinhas = 0.16f;
        float rapidez = 185.0f;
        float entreAneis = 2.1f;           ///< cada vale solta um, um de cada vez
        int tirosDoAnel = 12;
        float velocidadeDoAnel = 140.0f;
        float duracaoDoTerreno = 6.0f;
        float entreLeques = 2.0f;
        int tirosDoLeque = 5;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}
