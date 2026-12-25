//
// Created by Claude on 08/10/2026.
//

#include "Painel.h"

#include <iterator>
#include <utility>

namespace {

/// A tecla de um botao e como ela se chama na tela.
struct TeclaDoBotao {
    SDL_Scancode codigo;
    const char* nome;
};

/// Um posto do painel: um manche e tres botoes, que e tudo o que uma posicao tem. As duas posicoes
/// do gabinete sao duas instancias disto.
struct Posto {
    const char* nomeDoManche;
    const char* letrasDoManche; ///< uma por lado, na ordem de Painel::Direcao; vazio, as setas
    SDL_Scancode manche[4];     ///< na ordem de Painel::Direcao
    TeclaDoBotao botoes[3];     ///< na ordem de Painel::Botao
    TeclaDoBotao sistema[2];    ///< na ordem de Painel::Sistema: START e SELECT
    TeclaDoBotao foco;          ///< segurado, anda devagar
};

/// As duas posicoes, e o unico lugar do projeto onde teclas aparecem. As teclas sao as de um
/// teclado de computador porque e nele que o jogo e testado.
const Posto& Posicao(const Painel::Jogador quem) {
    static const Posto kUm{
        "SETAS", "",
        {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT},
        {{SDL_SCANCODE_SPACE, "ESPAÇO"}, {SDL_SCANCODE_B, "B"}, {SDL_SCANCODE_N, "N"}},
        {{SDL_SCANCODE_P, "P"}, {SDL_SCANCODE_O, "O"}},
        {SDL_SCANCODE_LSHIFT, "SHIFT"}};

    static const Posto kDois{
        "WASD", "WSAD",
        {SDL_SCANCODE_W, SDL_SCANCODE_S, SDL_SCANCODE_A, SDL_SCANCODE_D},
        {{SDL_SCANCODE_F, "F"}, {SDL_SCANCODE_E, "E"}, {SDL_SCANCODE_H, "H"}},
        {{SDL_SCANCODE_T, "T"}, {SDL_SCANCODE_R, "R"}},
        {SDL_SCANCODE_Q, "Q"}};

    switch (quem) {
        case Painel::Jogador::Um:   return kUm;
        case Painel::Jogador::Dois: return kDois;
    }
    return kUm;
}

/// As listas de Painel.h e as colunas daqui contam a mesma coisa, e e preciso que contem. Esta e a
/// unica amarra dura entre o enum e a tabela.
static_assert(sizeof(Posto::botoes) / sizeof(TeclaDoBotao) == std::size(Painel::kBotoes),
              "a tabela tem uma coluna por botao: ver Painel::kBotoes");
static_assert(sizeof(Posto::manche) / sizeof(SDL_Scancode) == std::size(Painel::kDirecoes),
              "a tabela tem uma coluna por direcao do manche: ver Painel::kDirecoes");

/// A coluna do botao na tabela.
int Coluna(const Painel::Botao botao) {
    switch (botao) {
        case Painel::Botao::Um:   return 0;
        case Painel::Botao::Dois: return 1;
        case Painel::Botao::Tres: return 2;
    }
    return 0;
}

/// A coluna da direcao na tabela, pelo mesmo motivo.
int Coluna(const Painel::Direcao direcao) {
    switch (direcao) {
        case Painel::Direcao::Cima:     return 0;
        case Painel::Direcao::Baixo:    return 1;
        case Painel::Direcao::Esquerda: return 2;
        case Painel::Direcao::Direita:  return 3;
    }
    return 0;
}

/// As duas imagens de um botao de jogo.
Painel::Acao::Peca PecaDoBotao(const Painel::Jogador quem, const Painel::Botao botao) {
    using Forma = Painel::Figura::Forma;
    return {{Forma::Disco, Painel::Nome(botao), {}}, {Forma::Tecla, Painel::NomeDaTecla(quem, botao), {}}};
}

} // namespace

namespace Painel {

SDL_Scancode Tecla(const Jogador quem, const Botao botao) {
    return Posicao(quem).botoes[Coluna(botao)].codigo;
}

SDL_Scancode Tecla(const Jogador quem, const Direcao direcao) {
    return Posicao(quem).manche[Coluna(direcao)];
}

const char* Nome(const Botao botao) {
    switch (botao) {
        case Botao::Um:   return "1";
        case Botao::Dois: return "2";
        case Botao::Tres: return "3";
    }
    return "";
}

const char* NomeDaTecla(const Jogador quem, const Botao botao) {
    return Posicao(quem).botoes[Coluna(botao)].nome;
}

const char* NomeDoManche(const Jogador quem) {
    return Posicao(quem).nomeDoManche;
}

bool Apertado(const Uint8* teclado, const Jogador quem, const Botao botao) {
    if (!teclado) return false;
    return teclado[Tecla(quem, botao)] != 0;
}

bool Apertado(const Uint8* teclado, const Jogador quem, const Direcao direcao) {
    if (!teclado) return false;
    return teclado[Tecla(quem, direcao)] != 0;
}

SDL_Scancode Tecla(const Jogador quem, const Sistema botao) {
    return Posicao(quem).sistema[botao == Sistema::Start ? 0 : 1].codigo;
}

const char* Nome(const Sistema botao) {
    return botao == Sistema::Start ? "START" : "SELECT";
}

const char* NomeDaTecla(const Jogador quem, const Sistema botao) {
    return Posicao(quem).sistema[botao == Sistema::Start ? 0 : 1].nome;
}

bool Apertado(const Uint8* teclado, const Jogador quem, const Sistema botao) {
    if (!teclado) return false;
    return teclado[Tecla(quem, botao)] != 0;
}

bool AlgumApertado(const Uint8* teclado, const Sistema botao) {
    for (const Jogador quem : kJogadores) {
        if (Apertado(teclado, quem, botao)) return true;
    }
    return false;
}

SDL_Scancode TeclaDoFoco(const Jogador quem) {
    return Posicao(quem).foco.codigo;
}

const char* NomeDoFoco() {
    return "FOCO";
}

const char* NomeDaTeclaDoFoco(const Jogador quem) {
    return Posicao(quem).foco.nome;
}

bool FocoApertado(const Uint8* teclado, const Jogador quem) {
    if (!teclado) return false;
    return teclado[TeclaDoFoco(quem)] != 0;
}

std::string NoTexto(const Jogador quem, const Botao botao, const Jeito jeito) {
    return jeito == Jeito::SoOPainel ? std::string("Botão ") + Nome(botao) : std::string(NomeDaTecla(quem, botao));
}

char Simbolo(const Jogador quem, const Botao botao, const Jeito jeito) {
    const std::string nome = jeito == Jeito::SoOPainel ? Nome(botao) : NomeDaTecla(quem, botao);
    return nome.size() == 1 ? nome.front() : '_';
}

Acao::Acao(const Jogador quem, const Botao botao, std::string oQueFaz)
    : pecas{PecaDoBotao(quem, botao)}, oQueFaz(std::move(oQueFaz)) {}

Acao::Acao(std::vector<Peca> pecas, std::string oQueFaz) : pecas(std::move(pecas)), oQueFaz(std::move(oQueFaz)) {}

std::vector<Figura> Figuras(const Acao& acao, const Jeito jeito) {
    std::vector<Figura> figuras;
    for (const Acao::Peca& p : acao.pecas) figuras.push_back(jeito == Jeito::SoOPainel ? p.noPainel : p.naTecla);
    return figuras;
}

Acao Manche(const Jogador quem, std::string oQueFaz, const Lados lados) {
    const Acao::Peca peca{{Figura::Forma::Manche, "", lados}, {Figura::Forma::Direcoes, Posicao(quem).letrasDoManche, lados}};
    return Acao{std::vector<Acao::Peca>{peca}, std::move(oQueFaz)};
}

Acao BotaoQuatro(const Jogador quem, std::string oQueFaz) {
    const Acao::Peca peca{{Figura::Forma::Disco, "4", {}}, {Figura::Forma::Tecla, NomeDaTeclaDoFoco(quem), {}}};
    return Acao{std::vector<Acao::Peca>{peca}, std::move(oQueFaz)};
}

Acao BotaoDeSistema(const Jogador quem, const Sistema botao, std::string oQueFaz) {
    const Acao::Peca peca{{Figura::Forma::Capsula, Nome(botao), {}}, {Figura::Forma::Tecla, NomeDaTecla(quem, botao), {}}};
    return Acao{std::vector<Acao::Peca>{peca}, std::move(oQueFaz)};
}

Acao OsDois(const Botao botao, std::string oQueFaz) {
    return Acao{std::vector<Acao::Peca>{PecaDoBotao(Jogador::Um, botao), PecaDoBotao(Jogador::Dois, botao)}, std::move(oQueFaz)};
}

} // namespace Painel
