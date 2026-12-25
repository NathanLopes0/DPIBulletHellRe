//
// O manual do jogo: as paginas da tela "Como Jogar".
//

#pragma once

#include <string>
#include <vector>

#include "../Entrada/Painel.h"

/// O texto mora em Assets/como-jogar.json, e nao no C++.
namespace Manual {

    struct Pagina {
        std::string titulo;
        std::vector<std::string> linhas;
        /// Linhas que so aparecem fora do gabinete: as que falam de teclas.
        std::vector<std::string> noComputador;
        /// "mostrar": "mencoes" - a pagina e a grade dos selos, com o nome e como ganhar cada um
        /// (Mencoes::ComoGanhar), e as linhas, se houver, ficam de fora.
        bool mencoes = false;
        /// "mostrar": "dupla" - a pagina do Modo Dupla, a que a dupla ve depois do tutorial dela. As
        /// linhas sao as de sempre.
        bool dupla = false;
    };

    struct Lido {
        std::vector<Pagina> paginas;
        /// Uma frase por problema, para o log: o arquivo nunca derruba o jogo.
        std::vector<std::string> problemas;
    };

    /// Le o texto de como-jogar.json. Pagina sem titulo ou sem linhas e descartada, com o motivo em
    /// problemas.
    Lido LerManual(const std::string& textoJson);

    /// As linhas da pagina nesta maquina. No gabinete, so as de sempre: o painel nao tem teclado, e
    /// nenhum texto anuncia tecla que ele nao tem. O botao escrito entre chaves ("{botao 2}", "{manche}",
    /// "{start}") sai com o nome dele nesta maquina: "Botão 2" no gabinete, "B" no computador (as do
    /// jogador 1).
    std::vector<std::string> Linhas(const Pagina& p, bool arcade);
    /// O mesmo, com os nomes do que o jogador 1 tem na mao: no controle da PlayStation, "Círculo".
    std::vector<std::string> Linhas(const Pagina& p, bool arcade, Painel::Jeito jeito);

    /// Quantas linhas uma pagina mostra no maximo: e quantas a tela reserva.
    constexpr int kLinhasNoMaximo = 8;

    /// A pagina 'passo' depois da 'atual', parando nas pontas: o manual e uma sequencia, e dar a
    /// volta da ultima para a primeira desorienta.
    int Virar(int atual, int passo, int quantas);

    /// "3 de 6": onde o leitor esta.
    std::string Indicador(int atual, int quantas);

    /// A pagina das mencoes (Pagina::mencoes), a que quem entra com uma matricula nova ve antes da
    /// selecao de fases; -1 quando o manual nao tem nenhuma.
    int PaginaDasMencoes(const std::vector<Pagina>& paginas);

    /// A pagina da dupla (Pagina::dupla), ou -1 se nao houver.
    int PaginaDaDupla(const std::vector<Pagina>& paginas);
}
