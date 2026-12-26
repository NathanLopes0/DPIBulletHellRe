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
    return {{Forma::Disco, Painel::Nome(botao), {}}, {Forma::Tecla, Painel::NomeDaTecla(quem, botao), {}}, quem};
}

/// O que esta impresso nos quatro botoes de um controle, na ordem dos Botoes 1, 2, 3 e 4: o de
/// baixo, o da direita, o da esquerda e o de cima. Na Nintendo o A e o da direita, e quem le o controle
/// (Manches) o segue pela letra: o Botao 1 e sempre o A.
const char* Impressos(const Painel::Jeito jeito) {
    switch (jeito) {
        case Painel::Jeito::PS3:
        case Painel::Jeito::PS4:
        case Painel::Jeito::PS5:
            return "xoqt";
        case Painel::Jeito::Xbox360:
        case Painel::Jeito::Xbox:
        case Painel::Jeito::Nintendo:
            return "ABXY";
        case Painel::Jeito::SoOPainel:
        case Painel::Jeito::ComATecla:
            break;
    }
    return "1234";
}

/// O nome do que esta impresso.
std::string NomeDoImpresso(const char c) {
    switch (c) {
        case 'x': return "X";
        case 'o': return "Círculo";
        case 'q': return "Quadrado";
        case 't': return "Triângulo";
        default:  return std::string(1, c);
    }
}

/// A imagem do botao no controle, pela dele no painel.
Painel::Figura NoControle(const Painel::Figura& noPainel, const Painel::Jeito jeito) {
    using Forma = Painel::Figura::Forma;
    Painel::Figura f = noPainel;
    f.controle = jeito;
    if (noPainel.forma == Forma::Manche) {
        f.forma = Forma::Direcional;
    } else if (noPainel.forma == Forma::Disco) {
        f.forma = Forma::Face;
        f.icone = Impressos(jeito)[noPainel.texto.front() - '1'];
        f.texto.clear();
    } else if (noPainel.forma == Forma::Capsula) {
        const bool start = noPainel.texto == Painel::Nome(Painel::Sistema::Start);
        const auto icone = [&](const char c) {
            f.forma = Forma::Face;
            f.icone = c;
            f.texto.clear();
        };
        switch (jeito) {
            case Painel::Jeito::PS4:      f.texto = start ? "OPTIONS" : "SHARE"; break;
            case Painel::Jeito::PS5:      f.texto = start ? "OPTIONS" : "CREATE"; break;
            case Painel::Jeito::Xbox360:  f.texto = start ? "START" : "BACK"; break;
            case Painel::Jeito::Xbox:     icone(start ? '=' : '#'); break;
            case Painel::Jeito::Nintendo: icone(start ? '+' : '-'); break;
            case Painel::Jeito::PS3:
            case Painel::Jeito::SoOPainel:
            case Painel::Jeito::ComATecla:
                break;
        }
    }
    return f;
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

bool EControle(const Jeito jeito) { return jeito != Jeito::SoOPainel && jeito != Jeito::ComATecla; }

std::string NoTexto(const Jogador quem, const Botao botao, const Jeito jeito) {
    if (EControle(jeito)) return NomeDoImpresso(Simbolo(quem, botao, jeito));
    return jeito == Jeito::SoOPainel ? std::string("Botão ") + Nome(botao) : std::string(NomeDaTecla(quem, botao));
}

const char* NomeDoGatilho(const Jeito jeito) {
    switch (jeito) {
        case Jeito::Xbox360:
        case Jeito::Xbox:
            return "LT";
        case Jeito::Nintendo:
            return "ZL";
        case Jeito::PS3:
        case Jeito::PS4:
        case Jeito::PS5:
        case Jeito::SoOPainel:
        case Jeito::ComATecla:
            break;
    }
    return "L2";
}

std::string FocoNoTexto(const Jogador quem, const Jeito jeito) {
    if (EControle(jeito)) return NomeDoGatilho(jeito);
    return jeito == Jeito::SoOPainel ? std::string("Botão 4") : std::string(NomeDaTeclaDoFoco(quem));
}

std::string NoTexto(const Jogador quem, const Sistema botao, const Jeito jeito) {
    const bool start = botao == Sistema::Start;
    switch (jeito) {
        case Jeito::ComATecla: return NomeDaTecla(quem, botao);
        case Jeito::PS4:       return start ? "Options" : "Share";
        case Jeito::PS5:       return start ? "Options" : "Create";
        case Jeito::Xbox360:   return start ? "Start" : "Back";
        case Jeito::Xbox:      return start ? "Menu" : "View";
        case Jeito::Nintendo:  return start ? "Mais" : "Menos";   // a fonte nao tem o "+"
        case Jeito::PS3:
        case Jeito::SoOPainel:
            break;
    }
    return start ? "Start" : "Select";
}

std::string MancheNoTexto(const Jogador quem, const Jeito jeito) {
    if (EControle(jeito)) return "Direcional";
    return jeito == Jeito::SoOPainel ? "Manche" : NomeDoManche(quem);
}

char Simbolo(const Jogador quem, const Botao botao, const Jeito jeito) {
    if (jeito != Jeito::ComATecla) return Impressos(jeito)[Coluna(botao)];
    const std::string nome = NomeDaTecla(quem, botao);
    return nome.size() == 1 ? nome.front() : '_';
}

Acao::Acao(const Jogador quem, const Botao botao, std::string oQueFaz)
    : pecas{PecaDoBotao(quem, botao)}, oQueFaz(std::move(oQueFaz)) {}

Acao::Acao(std::vector<Peca> pecas, std::string oQueFaz) : pecas(std::move(pecas)), oQueFaz(std::move(oQueFaz)) {}

std::vector<Figura> Figuras(const Acao& acao, const Jeitos& jeitos) {
    std::vector<Figura> figuras;
    for (const Acao::Peca& p : acao.pecas) {
        const Jeito jeito = jeitos.De(p.quem);
        figuras.push_back(EControle(jeito) ? NoControle(p.noPainel, jeito) : jeito == Jeito::SoOPainel ? p.noPainel : p.naTecla);
    }
    return figuras;
}

Acao Manche(const Jogador quem, std::string oQueFaz, const Lados lados) {
    const Acao::Peca peca{{Figura::Forma::Manche, "", lados}, {Figura::Forma::Direcoes, Posicao(quem).letrasDoManche, lados}, quem};
    return Acao{std::vector<Acao::Peca>{peca}, std::move(oQueFaz)};
}

Acao BotaoQuatro(const Jogador quem, std::string oQueFaz) {
    const Acao::Peca peca{{Figura::Forma::Disco, "4", {}}, {Figura::Forma::Tecla, NomeDaTeclaDoFoco(quem), {}}, quem};
    return Acao{std::vector<Acao::Peca>{peca}, std::move(oQueFaz)};
}

Acao BotaoDeSistema(const Jogador quem, const Sistema botao, std::string oQueFaz) {
    const Acao::Peca peca{{Figura::Forma::Capsula, Nome(botao), {}}, {Figura::Forma::Tecla, NomeDaTecla(quem, botao), {}}, quem};
    return Acao{std::vector<Acao::Peca>{peca}, std::move(oQueFaz)};
}

Acao OsDois(const Botao botao, std::string oQueFaz) {
    return Acao{std::vector<Acao::Peca>{PecaDoBotao(Jogador::Um, botao), PecaDoBotao(Jogador::Dois, botao)}, std::move(oQueFaz)};
}

} // namespace Painel
