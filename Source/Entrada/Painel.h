//
// Created by Claude on 08/10/2026.
//

#pragma once

#include <SDL_scancode.h>
#include <SDL_stdinc.h>

#include <string>
#include <vector>

/// O painel de controle do gabinete: duas posicoes, cada uma com um manche, os botoes de jogo e os
/// dois de sistema (START e SELECT). O jogo usa tres dos botoes de jogo. Nao ha mais nada la - nem
/// teclado, nem mouse.
namespace Painel {

/// A posicao no painel. O gabinete tem duas, uma ao lado da outra.
enum class Jogador { Um, Dois };

/// Os botoes que existem de verdade no gabinete. Cada posicao tem os tres.
enum class Botao { Um, Dois, Tres };

/// Para onde o manche esta empurrado. Nao ha diagonal: quem precisa de uma
/// soma as duas, como o jogador faz.
enum class Direcao { Cima, Baixo, Esquerda, Direita };

/// Os dois botoes de sistema de cada posicao, fora dos de jogo: o START pausa a batalha, e o SELECT
/// abre as opcoes.
enum class Sistema { Start, Select };

/// Tudo o que existe, para quem precisa percorrer.
constexpr Jogador kJogadores[] = {Jogador::Um, Jogador::Dois};
constexpr Sistema kSistemas[] = {Sistema::Start, Sistema::Select};
constexpr Botao kBotoes[] = {Botao::Um, Botao::Dois, Botao::Tres};
constexpr Direcao kDirecoes[] = {Direcao::Cima, Direcao::Baixo,
                                 Direcao::Esquerda, Direcao::Direita};

/// A tecla que esta posicao do painel manda por este botao.
[[nodiscard]] SDL_Scancode Tecla(Jogador quem, Botao botao);

/// A tecla que esta posicao manda quando o manche vai para este lado.
[[nodiscard]] SDL_Scancode Tecla(Jogador quem, Direcao direcao);

/// O numero do botao no gabinete: "1". Nao depende da posicao - o gabinete tem os botoes 1, 2 e 3 dos
/// dois lados.
[[nodiscard]] const char* Nome(Botao botao);

/// Como a tecla do botao se chama na tela: "ESPAÇO".
[[nodiscard]] const char* NomeDaTecla(Jogador quem, Botao botao);

/// Como as teclas do manche se chamam na tela, de uma vez: "SETAS", "WASD".
[[nodiscard]] const char* NomeDoManche(Jogador quem);

/// Se o botao esta apertado neste quadro. Nao e borda: quem precisa de borda guarda o estado
/// anterior, como as cenas ja fazem.
[[nodiscard]] bool Apertado(const Uint8* teclado, Jogador quem, Botao botao);

/// Se o manche esta empurrado para este lado neste quadro.
[[nodiscard]] bool Apertado(const Uint8* teclado, Jogador quem, Direcao direcao);

// ---- Os botoes de sistema ----
// O START pausa a batalha (Pausa.h) - no computador o ESC faz o mesmo, sem aparecer escrito -, e o
// SELECT abre as opcoes (Game::AbrirOpcoes). Valem de qualquer das duas posicoes.

/// A tecla que esta posicao manda por este botao de sistema.
[[nodiscard]] SDL_Scancode Tecla(Jogador quem, Sistema botao);

/// "START", "SELECT": o mesmo nas duas posicoes.
[[nodiscard]] const char* Nome(Sistema botao);

/// Como a tecla dele se chama na tela: "P".
[[nodiscard]] const char* NomeDaTecla(Jogador quem, Sistema botao);

/// Se esta posicao aperta este botao de sistema neste quadro.
[[nodiscard]] bool Apertado(const Uint8* teclado, Jogador quem, Sistema botao);

/// Se qualquer das duas posicoes o aperta.
[[nodiscard]] bool AlgumApertado(const Uint8* teclado, Sistema botao);

// ---- O botao de foco ----
// Segurado, o aluno anda mais devagar (Player::kFatorDoFoco) e ve a propria hitbox - o classico dos
// bullet hell, para passar por um vao apertado. No gabinete, o botao de jogo mais perto do manche.

/// A tecla que esta posicao manda pelo botao de foco.
[[nodiscard]] SDL_Scancode TeclaDoFoco(Jogador quem);

/// "FOCO", e a tecla dele: "SHIFT", "Q".
[[nodiscard]] const char* NomeDoFoco();
[[nodiscard]] const char* NomeDaTeclaDoFoco(Jogador quem);

/// Se esta posicao segura o foco neste quadro.
[[nodiscard]] bool FocoApertado(const Uint8* teclado, Jogador quem);

/// O que o jogador tem na mao: o painel do gabinete, em que cada botao e o numero dele; o teclado; ou um
/// controle que o jogo reconhece (Controles.h), com os botoes dele. Um so, nunca dois: o que a tela mostra
/// e o que a mao encontra.
enum class Jeito {
    SoOPainel,   ///< o gabinete, e o joystick que o jogo nao reconhece: um disco "2"
    ComATecla,   ///< o teclado: uma tecla "B"
    PS3,         ///< os simbolos da PlayStation, com START e SELECT
    PS4,         ///< ... com OPTIONS e SHARE
    PS5,         ///< ... com OPTIONS e CREATE
    Xbox360,     ///< A, B, X e Y, com START e BACK
    Xbox,        ///< ... com os icones do Menu e do View (do One em diante)
    Nintendo     ///< A, B, X e Y nos lugares da Nintendo, com + e -
};

/// O jeito de cada posicao: na dupla, um pode estar no controle e o outro no teclado.
struct Jeitos {
    Jeitos(const Jeito osDois) : um(osDois), dois(osDois) {}   // de proposito sem explicit: um vale pelos dois
    Jeitos(const Jeito um, const Jeito dois) : um(um), dois(dois) {}
    [[nodiscard]] Jeito De(const Jogador quem) const { return quem == Jogador::Dois ? dois : um; }
    [[nodiscard]] bool operator==(const Jeitos& o) const { return um == o.um && dois == o.dois; }
    [[nodiscard]] bool operator!=(const Jeitos& o) const { return !(*this == o); }
    Jeito um;
    Jeito dois;
};

/// Se e um controle reconhecido, com os botoes dele.
[[nodiscard]] bool EControle(Jeito jeito);

/// Como um texto corrido chama o botao: "Botão 2" no gabinete, "B" no computador, "Círculo" no controle da
/// PlayStation. Cabe depois de um artigo ("aperte o ...").
[[nodiscard]] std::string NoTexto(Jogador quem, Botao botao, Jeito jeito);

/// O gatilho esquerdo do controle, que e o foco nele: "L2", "LT", "ZL". O botao de cima (o Botao 4 das telas)
/// tambem foca.
[[nodiscard]] const char* NomeDoGatilho(Jeito jeito);

/// O mesmo para o botao de foco ("Botão 4", "SHIFT", "L2"), os de sistema ("Start", "P", "Options") e
/// o manche ("Manche", "SETAS", "Direcional").
[[nodiscard]] std::string FocoNoTexto(Jogador quem, Jeito jeito);
[[nodiscard]] std::string NoTexto(Jogador quem, Sistema botao, Jeito jeito);
[[nodiscard]] std::string MancheNoTexto(Jogador quem, Jeito jeito);

/// O caractere do botao desenhado com tracos (Botoes::Tracos): '2' no gabinete, 'B' no computador, e
/// '_' na barra de espaco, cujo nome nao cabe no botao. No controle, a letra dele, ou 'x', 'o', 'q' e 't'
/// para a cruz, o circulo, o quadrado e o triangulo.
[[nodiscard]] char Simbolo(Jogador quem, Botao botao, Jeito jeito);

/// Os lados do manche que valem para uma acao.
struct Lados {
    bool cima = true;
    bool baixo = true;
    bool esquerda = true;
    bool direita = true;
};
constexpr Lados kTodosOsLados{};
constexpr Lados kCimaEBaixo{true, true, false, false};
constexpr Lados kParaOsLados{false, false, true, true};
constexpr Lados kSoParaCima{true, false, false, false};

/// A imagem de um botao (o rodape a desenha: DrawRodapeComponent).
struct Figura {
    enum class Forma {
        Disco,     ///< um botao do gabinete, com o numero
        Capsula,   ///< o START ou o SELECT do gabinete, com o nome
        Manche,    ///< o manche do gabinete, com uma seta em cada lado que vale
        Tecla,     ///< uma tecla do computador, com o nome
        Direcoes,  ///< as teclas do manche no computador, no lugar delas no teclado
        Face,      ///< um botao redondo do controle, com o que esta impresso nele ('icone')
        Direcional ///< o direcional do controle, com os lados que valem acesos
    };
    Forma forma = Forma::Disco;
    /// O que se escreve nela. Nas Direcoes, uma letra por lado, na ordem de Direcao ("WSAD"); vazio, setas.
    std::string texto;
    Lados lados;
    /// Na Face: como em Simbolo; e '+', '-', '=' (o Menu do Xbox) e '#' (o View).
    char icone = 0;
    /// De que controle e a Face: a cor muda com ele.
    Jeito controle = Jeito::SoOPainel;
};

/// Um item do rodape: o que apertar e o que isso faz.
struct Acao {
    /// O mesmo botao nas duas maquinas.
    struct Peca {
        Figura noPainel;
        Figura naTecla;
        /// De quem e o botao: o controle dele e que se desenha. A imagem no controle sai da do painel.
        Jogador quem = Jogador::Um;
    };

    Acao(Jogador quem, Botao botao, std::string oQueFaz);

    /// O que nao e um botao so: o manche, dois botoes juntos, ou um recado sem botao nenhum.
    Acao(std::vector<Peca> pecas, std::string oQueFaz);

    std::vector<Peca> pecas;   ///< mais de uma: apertadas juntas
    std::string oQueFaz;
};

/// As imagens do item no que cada jogador tem na mao, na ordem.
[[nodiscard]] std::vector<Figura> Figuras(const Acao& acao, const Jeitos& jeitos);

/// O manche como item de rodape, com os lados que valem.
[[nodiscard]] Acao Manche(Jogador quem, std::string oQueFaz, Lados lados = kTodosOsLados);

/// O botao de foco (o Botao 4 do painel) como item de rodape. Na batalha ele e o foco; nas telas, um
/// botao como os outros.
[[nodiscard]] Acao BotaoQuatro(Jogador quem, std::string oQueFaz);

/// Um botao de sistema como item de rodape.
[[nodiscard]] Acao BotaoDeSistema(Jogador quem, Sistema botao, std::string oQueFaz);

/// O mesmo botao das duas posicoes, apertado junto: o toca aqui.
[[nodiscard]] Acao OsDois(Botao botao, std::string oQueFaz);

} // namespace Painel
