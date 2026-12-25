//
// A fase 1 do Mauro (INF 281 - Pesquisa Operacional 2): a programacao linear - a regiao viavel, o
// Simplex e a analise de sensibilidade.
//

#pragma once

#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"

/// O campo mostra um problema de programacao linear de duas variaveis: as restricoes sao retas, e o que
/// fica do lado de dentro de todas e a regiao viavel. As restricoes seguram a chuva la fora: dentro da
/// regiao quem ataca e o Simplex, que anda de vertice em vertice, sempre melhorando o objetivo, e solta um
/// anel em cada um. O meio da regiao ele nunca pisa.
///
/// A seta c diz para onde o objetivo cresce, e o otimo e o vertice mais longe nesse rumo: la o professor
/// deixou uma bala de caramelo, e quem le a seta chega antes do Simplex. Na segunda metade, a analise de
/// sensibilidade: uma restricao aperta, a regiao muda, e o Simplex recomeca de onde estava. Agora ha uma
/// bala em cada vertice, e so a do otimo nao e papel vazio.
namespace Simplex {

    constexpr const char* kFase = "StateOne";

    // Os gatilhos de fases.json. O leque do professor e o anel sao os mesmos nas outras fases dele.
    constexpr const char* kGatilhoDoLeque = "leque";
    constexpr const char* kGatilhoDoAnel = "anel";
    constexpr const char* kGatilhoDaGota = "restricao";
    constexpr const char* kGatilhoDoPivo = "pivo";

    /// Uma restricao: normal . p <= b, com p contado do centro da regiao, em pixels.
    struct Restricao {
        Vector2 normal;
        float b = 0.0f;
    };

    /// Quantas restricoes tem a regiao, e a distancia de cada uma ao centro (px).
    constexpr int kRestricoes = 6;
    constexpr float kMaisPerto = 200.0f;
    constexpr float kMaisLonge = 245.0f;

    /// A regiao da luta: as normais em volta do centro, cada uma um pouco girada, e a distancia sorteada.
    std::vector<Restricao> Regiao(Variacao::Sorteio& s);

    /// Se 'p' cumpre todas.
    bool Viavel(const std::vector<Restricao>& rs, Vector2 p);

    /// Os vertices da regiao, na ordem em que se da a volta nela. Vazio, o problema e inviavel.
    std::vector<Vector2> Vertices(const std::vector<Restricao>& rs);

    /// O vertice em que c . p e maior (-1 sem vertice).
    int Otimo(const std::vector<Vector2>& vertices, Vector2 c);

    /// O caminho do Simplex: do vertice 'de' ate o otimo, sempre para o vizinho que mais melhora c . p. O
    /// primeiro e o proprio 'de'.
    std::vector<int> Caminho(const std::vector<Vector2>& vertices, int de, Vector2 c);

    /// O vertice mais perto de 'p' (-1 sem vertice): de onde a pos-otimizacao recomeca.
    int MaisPerto(const std::vector<Vector2>& vertices, Vector2 p);

    /// O proximo objetivo: aponta para longe de 'pivo' (contado do centro), para o Simplex ter o que andar.
    Vector2 Objetivo(Vector2 pivo, Variacao::Sorteio& s);

    // ---- A analise de sensibilidade ----

    /// Quando cada restricao aperta (s da fase), quanto ela anda, e em quanto tempo - com o aviso antes.
    constexpr float kSensibilidadeDesde = 11.0f;
    constexpr float kSegundoAperto = 15.5f;
    constexpr float kAperto = 80.0f;
    constexpr float kAvisoDoAperto = 1.0f;
    constexpr float kDuracaoDoAperto = 1.1f;

    /// Quanto a restricao que aperta em 'quando' ja andou aos 't' s: zero antes, kAperto depois.
    float Apertado(float t, float quando);

    struct Degrau {
        float rapidezDoPivo = 340.0f;
        float paradaNoVertice = 0.48f;
        int tirosDoAnel = 10;
        float velocidadeDoAnel = 140.0f;
        int tirosDoOtimo = 16;
        float entreGotas = 0.22f;          ///< a chuva do lado de fora
        float velocidadeDaGota = 255.0f;
        float entreLeques = 2.0f;
        int tirosDoLeque = 5;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}
