//
// O teclado digital da tela de matricula.
//

#include "Teclado.h"

namespace Teclado {

namespace {

    constexpr int kColunaDoVisitante = 4;

    Tecla Numero(const char d, const int coluna, const int linha) {
        return Tecla{Acao::Digito, d, std::string(1, d), coluna, linha};
    }

    Tecla Comando(const Acao acao, const std::string& rotulo, const int linha) {
        return Tecla{acao, '0', rotulo, 3, linha};   // a coluna 3 e a das acoes
    }

    const std::vector<Tecla>& Montar() {
        static const std::vector<Tecla> teclas = {
            Numero('1', 0, 0), Numero('2', 1, 0), Numero('3', 2, 0),
            Numero('4', 0, 1), Numero('5', 1, 1), Numero('6', 2, 1),
            Numero('7', 0, 2), Numero('8', 1, 2), Numero('9', 2, 2),
                               Numero('0', 1, 3),

            Comando(Acao::Entrar, "ENTRAR", 0),
            Comando(Acao::Apagar, "APAGAR", 1),
            Comando(Acao::Voltar, "VOLTAR", 2),

            // Fora do bloco: quem procura o ENTRAR nao passa por ele.
            Tecla{Acao::Visitante, '0', "MODO VISITANTE", kColunaDoVisitante, 4},
        };
        return teclas;
    }

    /// Os indices do Modo Visitante, e as colunas em cima dele.
    const Navegacao::Separados& Embaixo() {
        static const Navegacao::Separados separados{{0, 1, 2, 3}, Grade()[kColunaDoVisitante]};
        return separados;
    }

    /// O lado de cada tecla, em colunas. O Modo Visitante conta como a do 0, a tecla mais perto dele.
    const std::vector<float>& Lados() {
        static const std::vector<float> lados = [] {
            std::vector<float> l;
            for (const Tecla& t : Teclas()) l.push_back(t.acao == Acao::Visitante ? 1.0f : static_cast<float>(t.coluna));
            return l;
        }();
        return lados;
    }

    /// A grade sem o Modo Visitante, por onde os lados andam.
    const Navegacao::Grade& SoOBloco() {
        static const Navegacao::Grade bloco = [] {
            Navegacao::Grade g = Grade();
            g[kColunaDoVisitante].clear();
            return g;
        }();
        return bloco;
    }
}

const std::vector<Tecla>& Teclas() { return Montar(); }

Navegacao::Grade Grade() {

    const std::vector<Tecla>& teclas = Teclas();

    int maiorColuna = 0;
    for (const auto& t : teclas) if (t.coluna > maiorColuna) maiorColuna = t.coluna;

    Navegacao::Grade grade(static_cast<size_t>(maiorColuna) + 1);

    // Em ordem de linha dentro de cada coluna, e nao na ordem em que as teclas aparecem na lista.
    for (int linha = 0; ; ++linha) {
        bool achouAlguma = false;
        for (size_t i = 0; i < teclas.size(); ++i) {
            if (teclas[i].linha != linha) continue;
            grade[static_cast<size_t>(teclas[i].coluna)].push_back(i);
            achouAlguma = true;
        }
        if (!achouAlguma) break;
    }

    return grade;
}

size_t Cima(const size_t atual)  { return Navegacao::SubirComSeparados(Grade(), atual, Embaixo(), Lados()); }
size_t Baixo(const size_t atual) { return Navegacao::DescerComSeparados(Grade(), atual, Embaixo(), Lados()); }

size_t Esquerda(const size_t atual) { return Navegacao::Esquerda(SoOBloco(), atual); }
size_t Direita(const size_t atual)  { return Navegacao::Direita(SoOBloco(), atual); }

size_t Inicial() {
    return 0;   // o "1"
}

}
