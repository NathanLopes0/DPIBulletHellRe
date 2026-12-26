//
// A previa das cartas: o poder em miniatura, para a carta da escolha. Quem mostra a carta so
// precisa deste; a previa de cada poder mora no arquivo da materia dele, aqui em Previas/.
//

#pragma once

#include <string>
#include <vector>

#include "../Catalogo.h"

namespace Aprendizados {

    /// O poder em miniatura, para a carta da escolha: um campo de 1 x 1 (o professor em cima, o
    /// aluno embaixo) em pontos, tracos e rotulos curtos - como a previa dos
    /// poderes de orientador (Poder::Previa), mas sem legenda: a carta ja diz o que ele faz. Volta ao comeco a cada kCicloDaPrevia.
    enum class Marca { Aluno, Professor, TiroDoProfessor, Duvida, Efeito, Apagado, Estrela, Foco };
    struct Ponto {
        Marca marca = Marca::Duvida;
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Traco {
        Marca cor = Marca::Efeito;
        float x0 = 0.0f;
        float y0 = 0.0f;
        float x1 = 0.0f;
        float y1 = 0.0f;
    };
    struct Rotulo {
        std::string texto;
        float x = 0.0f;
        float y = 0.0f;
    };
    struct Quadro {
        std::vector<Ponto> pontos;
        std::vector<Traco> tracos;
        /// No maximo kRotulos, para a carta guardar o texto de cada um.
        std::vector<Rotulo> rotulos;
    };
    constexpr float kCicloDaPrevia = 3.2f;
    constexpr int kRotulos = 2;
    /// O quadro do aprendizado 'id', 'tempo' segundos depois do comeco.
    Quadro Previa(Id id, float tempo);
}
