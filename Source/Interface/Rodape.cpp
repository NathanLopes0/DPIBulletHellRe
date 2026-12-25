//
// Onde cada imagem de botao e cada palavra do rodape ficam.
//

#include "Rodape.h"

#include <algorithm>
#include <cmath>

namespace {

    using Forma = Painel::Figura::Forma;

    /// 'v' pixels na letra de sempre, na letra 'letra'.
    float NaLetra(const float v, const int letra) {
        return std::round(v * static_cast<float>(letra) / static_cast<float>(Rodape::kLetra));
    }

    /// Na letra de sempre (px): a altura da tecla e do disco, a do manche, a do direcional do controle, e o que a tecla tem a mais que o nome.
    constexpr float kBotao = 30.0f;
    constexpr float kManche = 40.0f;
    constexpr float kDirecional = 34.0f;
    constexpr float kFolgaDoNome = 16.0f;
    /// Entre a imagem e o que ela faz, entre duas apertadas juntas, e de um item ao seguinte.
    constexpr float kAntesDoTexto = 8.0f;
    constexpr float kEntreJuntas = 5.0f;
    constexpr float kEntreItens = 32.0f;

    Rodape::Montagem NaLetraDada(const std::vector<Painel::Acao>& acoes, const Painel::Jeitos& jeitos, const std::string& rotulo,
                                 const int letra, const Rodape::Medir& medir) {
        Rodape::Montagem m;
        m.letra = letra;
        float x = 0.0f;
        const auto escrever = [&](const std::string& texto, const bool eRotulo) {
            Rodape::Pedaco p;
            p.texto = texto;
            p.eRotulo = eRotulo;
            p.x = x;
            p.largura = medir(texto, letra);
            x += p.largura;
            m.pedacos.push_back(p);
        };
        if (!rotulo.empty()) escrever(rotulo, true);
        for (const Painel::Acao& acao : acoes) {
            if (!m.pedacos.empty()) x += NaLetra(kEntreItens, letra);
            bool primeira = true;
            for (const Painel::Figura& figura : Painel::Figuras(acao, jeitos)) {
                if (!primeira) x += NaLetra(kEntreJuntas, letra);
                primeira = false;
                Rodape::Pedaco p;
                p.eFigura = true;
                p.figura = figura;
                p.x = x;
                p.largura = Rodape::DaFigura(figura, letra, medir).largura;
                x += p.largura;
                m.pedacos.push_back(p);
            }
            if (!primeira) x += NaLetra(kAntesDoTexto, letra);
            escrever(acao.oQueFaz, false);
        }
        m.largura = x;
        for (Rodape::Pedaco& p : m.pedacos) p.x -= x / 2.0f;
        return m;
    }
}

namespace Rodape {

    int LetraDaFigura(const Painel::Figura& figura, const int letra) {
        const bool nome = figura.texto.size() > 1;
        return std::max(8, static_cast<int>(NaLetra(figura.forma == Forma::Direcoes ? 14.0f : nome ? 15.0f : 20.0f, letra)));
    }

    float LadoDaTeclinha(const int letra) { return NaLetra(19.0f, letra); }

    Tamanho DaFigura(const Painel::Figura& figura, const int letra, const Medir& medir) {
        const float botao = NaLetra(kBotao, letra);
        switch (figura.forma) {
            case Forma::Disco:
            case Forma::Face:
                return {botao, botao};
            case Forma::Direcional:
                return {NaLetra(kDirecional, letra), NaLetra(kDirecional, letra)};
            case Forma::Manche:
                return {NaLetra(kManche, letra), NaLetra(kManche, letra)};
            case Forma::Direcoes: {
                const float lado = LadoDaTeclinha(letra);
                const Painel::Lados& l = figura.lados;
                const bool deitado = l.esquerda || l.direita, emPe = l.cima || l.baixo;
                // Como no teclado: a de cima sobre a do meio das outras tres.
                const float colunas = !deitado ? 1.0f : emPe ? 3.0f : 2.0f;
                const float linhas = l.cima && (l.baixo || deitado) ? 2.0f : 1.0f;
                // Um lado so e uma tecla do tamanho das outras.
                if (colunas * linhas < 1.5f) return {botao, botao};
                return {lado * colunas, lado * linhas};
            }
            case Forma::Capsula:
            case Forma::Tecla:
                break;
        }
        return {std::max(botao, medir(figura.texto, LetraDaFigura(figura, letra)) + NaLetra(kFolgaDoNome, letra)), botao};
    }

    Montagem Montar(const std::vector<Painel::Acao>& acoes, const Painel::Jeitos& jeitos, const std::string& rotulo,
                    const int letra, const float cabe, const Medir& medir) {
        Montagem m = NaLetraDada(acoes, jeitos, rotulo, letra, medir);
        for (int menor = letra - 1; m.largura > cabe && menor >= kMenorLetra; --menor) {
            m = NaLetraDada(acoes, jeitos, rotulo, menor, medir);
        }
        return m;
    }
}
