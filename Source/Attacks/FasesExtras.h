//
// As fases extras do Modo Semestre: as que o professor ganha entre a terceira e a prova final.
//

#pragma once

#include <string>
#include <vector>

#include "FasesDeAtaque.h"

/// Da terceira prova do semestre em diante, o professor joga uma ou duas fases a mais
/// (requisitos-semestre.md, D4). Elas moram num arquivo a parte, Assets/Attacks/<professor>/
/// fases-semestre.json, com o formato do fases.json, e aqui se emendam nas de sempre: a terceira passa
/// para a primeira extra, e a nota decide no fim da ultima. Fora do semestre ninguem as pede, e o
/// professor e o do fases.json. Funcoes puras: quem le o arquivo e monta o professor e
/// FasesDeAtaqueArquivo.cpp.
namespace FasesExtras {

    /// Os nomes delas, na ordem em que entram: "StateFour" e "StateFive".
    const std::vector<std::string>& Nomes();

    /// O que esta errado nas fases lidas de um fases-semestre.json: um nome que nao e o de uma fase
    /// extra, a quinta sem a quarta, ou um "proximo" escrito - quem vem depois de quem e Juntar que diz.
    std::vector<std::string> Conferir(const std::vector<DescricaoDeFase>& extras);

    /// As fases de uma luta.
    struct Conjunto {
        std::vector<DescricaoDeFase> fases;
        int extras = 0;   ///< quantas entraram: as pedidas, ou as que ha
    };

    /// 'base' com as 'quantas' primeiras de 'extras' depois da terceira. A terceira aponta para a
    /// primeira extra, cada extra para a seguinte, e a ultima fica com o fim que era o da terceira. Com
    /// menos extras do que as pedidas, entram as que ha; sem nenhuma, ou sem a terceira na 'base', o
    /// conjunto e a propria 'base'.
    Conjunto Juntar(const std::vector<DescricaoDeFase>& base, const std::vector<DescricaoDeFase>& extras, int quantas);

    /// A fase em cujo fim a nota decide (Nota::AposTerceiraFase) numa luta com 'extras' fases extras: a
    /// terceira, a quarta ou a quinta.
    const char* UltimaRegular(int extras);

    /// Quanto do bonus de fase limpa (Nota::kBonusDeFaseLimpa) a fase 'fase' paga nessa luta: as
    /// regulares repartem entre todas o que as tres de sempre pagavam, e a prova final paga o dela.
    float FatorDaFaseLimpa(const std::string& fase, int extras);
}
