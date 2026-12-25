//
// Onde cada imagem de botao e cada palavra do rodape ficam.
//

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "../Entrada/Painel.h"

/// O rodape de uma tela: a faixa de baixo, so dele, com o que cada botao faz ali. Aqui ficam as contas;
/// quem desenha e o DrawRodapeComponent. Nao conhece SDL nem cena.
namespace Rodape {

    /// A altura da faixa reservada, no pe da tela ou da placa (px). Nada mais da tela entra nela.
    constexpr int kAltura = 48;
    /// O que sobra de cada lado dentro da faixa (px).
    constexpr int kFolga = 16;
    /// A letra de sempre, e a menor a que o rodape encolhe para caber.
    constexpr int kLetra = 20;
    constexpr int kMenorLetra = 11;

    /// A largura de um texto numa letra (Font::LarguraDe).
    using Medir = std::function<float(const std::string& texto, int letra)>;

    /// O tamanho de uma imagem de botao com a letra 'letra' (px).
    struct Tamanho {
        float largura = 0.0f;
        float altura = 0.0f;
    };
    [[nodiscard]] Tamanho DaFigura(const Painel::Figura& figura, int letra, const Medir& medir);

    /// A letra de dentro da imagem: a do nome comprido e menor que a de um numero.
    [[nodiscard]] int LetraDaFigura(const Painel::Figura& figura, int letra);

    /// O lado de cada teclinha das Direcoes (px).
    [[nodiscard]] float LadoDaTeclinha(int letra);

    /// Um pedaco do rodape. O 'x' e o da ponta esquerda, contado do meio do rodape.
    struct Pedaco {
        bool eFigura = false;
        Painel::Figura figura;   ///< se eFigura
        std::string texto;       ///< se nao
        float x = 0.0f;
        float largura = 0.0f;
        bool eRotulo = false;    ///< de quem e o rodape ("J1")
    };

    struct Montagem {
        int letra = kLetra;
        float largura = 0.0f;
        std::vector<Pedaco> pedacos;
    };

    /// Poe os itens numa linha so, centrada, com a maior letra ate 'letra' que cabe em 'cabe' pixels.
    /// 'rotulo': de quem e o rodape, na frente ("J1"); vazio, de todos.
    [[nodiscard]] Montagem Montar(const std::vector<Painel::Acao>& acoes, const Painel::Jeitos& jeitos, const std::string& rotulo,
                                  int letra, float cabe, const Medir& medir);
}
