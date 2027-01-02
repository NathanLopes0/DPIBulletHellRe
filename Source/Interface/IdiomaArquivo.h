//
// A ponte entre o idioma do jogo e o disco.
//

#pragma once

#include <string>

#include "Idioma.h"

namespace IdiomaArquivo {

    /// Le as traducoes de 'l' (todos os .json de Assets/Idiomas/<idioma>/) e passa o jogo para ela. Sem
    /// nenhuma, o jogo fica em portugues, e o log diz.
    void Usar(Idioma::Lingua l);

    /// O caminho de uma imagem que tem texto desenhado: a do idioma de agora, em
    /// Assets/Idiomas/<idioma>/<relativo>, ou a de sempre quando ele nao tem a sua. A folha (.json) e a mesma.
    std::string Imagem(const std::string& relativo);
}
