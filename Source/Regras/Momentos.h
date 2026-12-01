//
// Os momentos da dupla: quando o professor fecha o cadeado duplo, ou chama alguem para a prova oral.
//

#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

/// Um momento por fase regular (requisitos-coop-2.md, 2.7): o cadeado na primeira, o cerco na
/// segunda, e um dos dois, sorteado, na terceira - nunca na prova final. Cada um a partir de kComeco
/// segundos da fase, mais ate kFolga sorteados, para a dupla nao decorar o instante. Tudo sai da
/// semente da luta (Variacao.h): a mesma semente, os mesmos momentos. Nao conhece batalha nem SDL.
namespace Momentos {

    enum class Tipo { Nenhum, Cadeado, Cerco };

    constexpr float kComeco = 6.0f;
    constexpr float kFolga = 3.0f;

    /// O professor sem resposta (D24): depois do cadeado aberto ou do cerco quebrado, por kSemResposta
    /// segundos cada Duvida respondida vale kFatorSemResposta. Nao soma com o estudo em grupo: vale o
    /// maior dos dois.
    constexpr float kSemResposta = 5.0f;
    constexpr float kFatorSemResposta = 2.0f;

    /// Se a materia tem os momentos: nem o TCC (o Hugo tem o escudo dele), nem a secreta (o Lucas
    /// Ferreira mexe no proprio jogo), nem o tutorial.
    bool Cabem(bool orientacao, bool secreta, bool tutorial);

    /// A ordem de uma fase pelo nome do estado: 1, 2 e 3 as regulares (StateOne, StateTwo,
    /// StateThree); 0 a prova final e qualquer outra.
    int Ordem(const std::string& estado);

    struct Plano {
        Tipo tipo = Tipo::Nenhum;
        /// Segundos desde o comeco da fase.
        float quando = 0.0f;
        /// O aluno da prova oral, se a mira do professor nao estiver presa em ninguem.
        std::size_t visado = 0;
    };

    /// O momento da 'vez'-esima fase de ordem 'ordem' (a luta volta a primeira depois da final) na
    /// luta da semente 'semente'.
    Plano DaFase(std::uint32_t semente, int ordem, int vez);
}
