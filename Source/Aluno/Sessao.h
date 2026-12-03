//
// Quem esta jogando, de cada lado do painel.
//

#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "../Personagem/Personagens.h"
#include "Progresso.h"

/// Nao conhece Game, Scene nem SDL: guarda o que pertence a um jogador e responde as perguntas que
/// surgem quando ha dois.
namespace Sessao {

/// O que pertence a um jogador, e nao a partida.
struct Dados {
    /// A forma canonica, ou Matricula::kVisitante.
    std::string matricula;

    Progresso progresso;

    /// Vazia quer dizer "a padrao". Cada jogador tem a sua.
    Personagens::Aparencia aparencia;
};

/// Quantos jogam esta partida. Um e o caso normal, e tudo tem de valer nele.
enum class Modo { Um, Dois };

[[nodiscard]] size_t Quantos(Modo modo);

/// A matricula ja esta em uso por outra posicao?
[[nodiscard]] bool JaEstaEmUso(const std::vector<Dados>& sessoes, size_t posicao,
                               const std::string& matricula);

/// A matricula de quem jogou do outro lado, para o registro de dupla.
[[nodiscard]] std::string ParceiroDe(const std::vector<Dados>& sessoes, size_t posicao);

/// O que vem depois de uma posicao terminar de entrar.
enum class Passo {
    OutroJogador,   ///< ainda falta alguem se identificar
    Jogar           ///< todos entraram
};

/// Quem acabou de entrar foi o ultimo? A regra mora aqui, e nao nas duas telas que terminam a
/// entrada.
[[nodiscard]] Passo Proximo(Modo modo, size_t posicaoQueTerminou);

/// O que o "voltar" da tela da matricula faz (o Botao 2 com o campo vazio, a tecla VOLTAR, o Esc).
enum class Volta {
    Menu,               ///< na vez do primeiro: desiste da entrada e volta ao menu principal
    JogadorAnterior     ///< na vez do segundo: a vez volta para o primeiro, na ultima tela dele
};

/// Na vez do segundo, voltar e um passo so: o colega que apertou sem querer nao derruba a dupla
/// inteira, e o jogador 1 nao perde o que ja fez. So o jogador 1 desiste da entrada.
[[nodiscard]] Volta VoltarDaMatricula(size_t posicaoDaVez);

/// O tutorial da dupla (requisitos-coop-2.md, D25) abre so para a dupla em que nenhum dos dois ja o
/// fez: quem ja fez ensina o colega jogando, e nao passa por ele de novo. E de quem tem matricula,
/// como o de sempre - o visitante nao grava, entao nao pede nem conta como quem ja fez; dois
/// visitantes nao o veem. 'atividade' e a que fica na ficha de quem fez (Game::kTutorialDaDupla).
[[nodiscard]] bool PrecisaDoTutorialDaDupla(const std::vector<Dados>& sessoes, const std::string& atividade);

} // namespace Sessao
