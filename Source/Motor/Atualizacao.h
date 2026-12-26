//
// A versao publicada e a da pasta: o que decide se o jogo se atualiza ao abrir.
//

#pragma once

#include <string>
#include <vector>

/// So as contas, sem rede nem disco. Quem baixa e troca e o Atualizador.
namespace Atualizacao {

    /// O parametro com que o atualizador abre o jogo de volta: esta abertura nao procura versao nova,
    /// senao uma troca que falha sempre recomecaria sem parar.
    constexpr const char* kSemAtualizar = "--sem-atualizar";

    /// O versao.txt do pacote (Ferramentas/executavel-windows.sh).
    struct Versao {
        std::string numero;       ///< a primeira linha: "2.31"
        long long download = 0;   ///< o tamanho do zip em bytes, so no publicado; zero se nao diz
        /// Quantos commits a versao tem por tras; zero nos pacotes de antes, que nao dizem.
        long long ordem = 0;
    };
    Versao Ler(const std::string& texto);

    /// Se esta abertura procura uma versao nova: so a de quem abre o jogo para jogar, sem parametro
    /// nenhum ou com o --semestre do atalho. O gabinete (sem rede), as simulacoes e os experimentos
    /// ficam na versao que tem.
    bool DeveProcurar(const std::vector<std::string>& argumentos);

    /// Se 'publicada' e outra versao, e da para baixa-la. Uma resposta que nao e um versao.txt (a
    /// pagina de entrada de uma rede, por exemplo) nao conta. Quando as duas dizem a ordem, so a maior
    /// e nova: um pacote feito de um commit que ainda nao chegou a master nao volta para tras.
    bool HaNova(const Versao& daPasta, const Versao& publicada);

    /// Quanto do download ja veio, de 0 a 1.
    float Fracao(long long baixados, long long total);

    /// "8,2 de 17,6 MB".
    std::string Andamento(long long baixados, long long total);
}
