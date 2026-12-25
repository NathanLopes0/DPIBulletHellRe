//
// Para onde a selecao vai quando alguem aperta uma seta.
//

#pragma once

#include <cstddef>
#include <vector>

/// So a regra de para onde a selecao anda; nao conhece botao, tecla, materia nem SDL.
namespace Navegacao {

    /// Colunas[c][linha] = o indice do botao naquela posicao. Montada por quem cria os botoes, no
    /// mesmo laco que os posiciona.
    using Grade = std::vector<std::vector<size_t>>;

    /// O vizinho de cima, dando a volta dentro da propria coluna.
    size_t Cima(const Grade& grade, size_t atual);

    /// O vizinho de baixo, dando a volta dentro da propria coluna.
    size_t Baixo(const Grade& grade, size_t atual);

    /// O vizinho da esquerda, dando a volta para a ultima coluna. A linha e preservada quando da, e
    /// limitada ao tamanho da coluna de destino quando nao da.
    size_t Esquerda(const Grade& grade, size_t atual);

    /// O vizinho da direita, dando a volta para a primeira coluna.
    size_t Direita(const Grade& grade, size_t atual);

    /// Os mesmos vizinhos dos lados quando as linhas de duas colunas nao se alinham: alturas[indice] e o y de
    /// cada botao, e a selecao vai para o mais perto na altura - no empate, o de cima.
    size_t Esquerda(const Grade& grade, size_t atual, const std::vector<float>& alturas);
    size_t Direita(const Grade& grade, size_t atual, const std::vector<float>& alturas);

    /// Cima e baixo quando ha botoes separados embaixo de varias colunas (a materia secreta, embaixo das optativas):
    /// das pontas das colunas 'acima' a selecao vai para o separado mais perto na horizontal, e dele volta para a
    /// coluna mais perto. lados[indice] e o x de cada botao.
    struct Separados {
        std::vector<size_t> acima;    ///< as colunas em cima deles
        std::vector<size_t> botoes;   ///< os indices dos botoes separados
    };
    size_t SubirComSeparados(const Grade& grade, size_t atual, const Separados& separados, const std::vector<float>& lados);
    size_t DescerComSeparados(const Grade& grade, size_t atual, const Separados& separados, const std::vector<float>& lados);

    /// Em que coluna e linha esta um indice. Devolve false se nao estiver na grade - o que nao
    /// deveria acontecer, e por isso e dito em vez de adivinhado.
    bool Onde(const Grade& grade, size_t atual, size_t& coluna, size_t& linha);
}
