//
// A ponte entre os dados gerais do Modo Semestre e o disco.
//

#pragma once

#include <vector>

#include "DadosDoSemestre.h"

namespace DadosDoSemestreArquivo {

    /// Acrescenta as linhas a <base>/Saves/semestre_dados.csv, com o dia de hoje e 'versaoDoJogo', e refaz o
    /// semestre_resumo.html quando alguma pede. Nunca lanca: a que nao coube no disco agora (o arquivo aberto no
    /// Excel, por exemplo) espera a proxima.
    void Gravar(std::vector<DadosDoSemestre::Linha> linhas, const char* versaoDoJogo);
}
