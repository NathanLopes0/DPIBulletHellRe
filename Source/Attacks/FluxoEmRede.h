//
// A fase 2 do Mauro (INF 281): os problemas em redes - o fluxo maximo e o corte minimo.
//

#pragma once

#include <array>
#include <cstddef>
#include <vector>

#include "../Motor/Math.h"
#include "../Regras/Dificuldade.h"
#include "../Regras/Variacao.h"

/// O campo e uma rede: os pacotes saem da fonte, embaixo do professor, seguem os arcos e chegam ao destino,
/// no pe do campo. A cada tantos que chegam, o destino atira. Atirar no professor nao para isso; o que para
/// e o teorema: o fluxo maximo e o corte minimo. Os arcos finos, de capacidade 1, sao o gargalo, e as
/// Duvidas os rompem. Cortados todos os do corte, nenhum pacote passa, a rede se desfaz em balas de
/// caramelo, e depois vem outra, com o gargalo noutro lugar.
namespace FluxoEmRede {

    constexpr const char* kFase = "StateTwo";
    constexpr const char* kGatilhoDoPacote = "pacote";

    enum No { kFonte = 0, kA1, kA2, kB1, kB2, kDestino, kNos };

    struct Arco {
        int de = 0;
        int para = 0;
        int capacidade = 0;
    };

    /// A capacidade do arco do gargalo e a dos outros.
    constexpr int kGargalo = 1;
    constexpr int kLargo = 3;

    /// O fluxo maximo da fonte ao destino: quanto passa em cada arco (na ordem deles) e o total.
    struct Fluxo {
        std::vector<int> porArco;
        int total = 0;
    };
    Fluxo Maximo(const std::vector<Arco>& arcos);

    /// Os arcos do corte minimo (os indices): os que saem do lado da fonte quando o fluxo e o maximo.
    std::vector<std::size_t> CorteMinimo(const std::vector<Arco>& arcos);

    /// A rede da vez: os arcos, e em que nivel esta o gargalo. As tres primeiras vezes trocam o gargalo de
    /// lugar, comecando pelo mais facil de ver; 'espelhada' troca o lado do arco que cruza.
    std::vector<Arco> DaVez(int vez, bool espelhada);

    /// Onde fica cada no, em fracao do campo.
    Vector2 Lugar(int no);

    /// Quanto o destino pisca antes de atirar (s): ele fica no pe do campo, onde o aluno anda.
    constexpr float kAvisoDoDestino = 0.7f;

    struct Degrau {
        float entrePacotes = 0.32f;
        float rapidezDoPacote = 185.0f;
        int entreguesPorAnel = 4;          ///< a cada tantos que chegam, o destino atira
        int tirosDoDestino = 9;
        float velocidadeDoDestino = 170.0f;
        float vidaDoGargalo = 9.0f;        ///< Duvidas ate romper
        float descanso = 1.5f;             ///< entre uma rede cortada e a seguinte
        float entreLeques = 2.0f;
        int tirosDoLeque = 5;
    };
    Degrau DegrauDo(Dificuldade::Nivel n);
}
