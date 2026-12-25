//
// As planilhas que o jogo escreve em Saves/ (as tentativas e os dados do semestre): acrescentar e regravar.
//

#pragma once

#include <string>
#include <vector>

namespace PlanilhaNoDisco {

    /// O arquivo inteiro; vazio se ele nao abre.
    std::string LerTudo(const std::string& caminho);

    /// Acrescenta, e nao reescreve: o que ja esta no arquivo nunca e tocado - so o cabecalho, quando o formato muda
    /// (Tentativas::TrocarCabecalho). O arquivo de outras colunas e guardado de lado, e o novo comeca do zero.
    bool Acrescentar(const std::string& caminho, const std::string& cabecalho, const std::vector<std::string>& linhas);

    /// O que e derivado, refeito inteiro, com a mesma troca atomica da planilha de notas: ninguem abre um resumo
    /// pela metade.
    bool Regravar(const std::string& caminho, const std::string& conteudo);
}
