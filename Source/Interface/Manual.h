//
// O manual do jogo: as paginas da tela "Como Jogar".
//

#pragma once

#include <string>
#include <vector>

#include "../Entrada/Painel.h"

/// O texto mora em Assets/como-jogar.json, e nao no C++.
namespace Manual {

    /// O botao que um topico mostra desenhado.
    enum class Comando { Nenhum, Manche, Um, Dois, Tres, Foco, Start, Select };

    /// Um assunto da pagina: uma imagem ou um botao, um titulo curto e uma ou duas frases.
    struct Topico {
        /// O nome da folha em Assets/Manual (Ferramentas/gerar_manual.py), sem a extensao.
        std::string imagem;
        /// No lugar da imagem: o botao, desenhado como o jogador o tem na mao.
        Comando botao = Comando::Nenhum;
        std::string titulo;
        std::string texto;
    };

    struct Pagina {
        std::string titulo;
        /// Todos com imagem, ou todos com botao.
        std::vector<Topico> topicos;
        /// "mostrar": "mencoes" - a pagina e a grade dos selos, com o nome e como ganhar cada um
        /// (Mencoes::ComoGanhar), e os topicos, se houver, ficam de fora.
        bool mencoes = false;
        /// "mostrar": "dupla" - uma pagina do Modo Dupla, das que a dupla ve depois do tutorial dela.
        bool dupla = false;

        [[nodiscard]] bool DeBotoes() const { return !topicos.empty() && topicos.front().botao != Comando::Nenhum; }
    };

    struct Lido {
        std::vector<Pagina> paginas;
        /// Uma frase por problema, para o log: o arquivo nunca derruba o jogo.
        std::vector<std::string> problemas;
    };

    /// Le o texto de como-jogar.json. O topico incompleto e a pagina sem titulo ou sem topicos sao
    /// descartados, com o motivo em problemas; os topicos que nao cabem na tela tambem.
    Lido LerManual(const std::string& textoJson);

    /// O texto com o nome dos botoes que o jogador 1 tem na mao: "{botao 2}" vira "Botão 2" no gabinete,
    /// "B" no computador e "Círculo" no controle da PlayStation. Valem "{manche}", "{botao 1}" a
    /// "{botao 4}", "{start}" e "{select}".
    std::string Texto(const std::string& texto, Painel::Jeito jeito);

    /// O desenho do botao na mao de 'quem', com 'oQueFaz' ao lado (DrawRodapeComponent). 'comando' nao pode
    /// ser Nenhum.
    Painel::Acao AcaoDe(Comando comando, Painel::Jogador quem, std::string oQueFaz);

    /// Quantos topicos cabem numa pagina: os de imagem, lado a lado, e os de botao, em duas colunas.
    constexpr int kImagensNoMaximo = 3;
    constexpr int kBotoesNoMaximo = 8;

    /// Os quadros de cada imagem, tocados em laco (QUADROS, em Ferramentas/gerar_manual.py).
    constexpr int kQuadrosDaImagem = 8;

    /// A pagina 'passo' depois da 'atual', parando nas pontas: o manual e uma sequencia, e dar a
    /// volta da ultima para a primeira desorienta.
    int Virar(int atual, int passo, int quantas);

    /// "3 de 6": onde o leitor esta.
    std::string Indicador(int atual, int quantas);

    /// A pagina das mencoes (Pagina::mencoes), a que quem entra com uma matricula nova ve antes da
    /// selecao de fases; -1 quando o manual nao tem nenhuma.
    int PaginaDasMencoes(const std::vector<Pagina>& paginas);

    /// A primeira pagina da dupla (Pagina::dupla), ou -1 se nao houver.
    int PaginaDaDupla(const std::vector<Pagina>& paginas);

    /// A ultima da sequencia de paginas da dupla que comeca em 'primeira'.
    int UltimaDaDupla(const std::vector<Pagina>& paginas, int primeira);
}
