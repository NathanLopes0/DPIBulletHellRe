//
// A grade do semestre no canto da luta (requisitos-semestre.md, S8).
//

#pragma once

#include <vector>

#include "../../Curso/Aprendizados/Ritmo.h"

class DrawGradeDoSemestreComponent;
class Font;
class Scene;
namespace Materias { struct Lista; }
namespace Semestre { class Andamento; }

/// O painel do canto de cima a direita da luta, so no semestre: as seis provas - a nota das feitas,
/// a da vez em dourado, as que vem apagadas - e, embaixo, os aprendizados com a recarga de cada um
/// (QuadroDoSemestre::Grade e Anotacoes; o desenho e o DrawGradeDoSemestreComponent). E montado uma
/// vez; durante a prova, so a recarga muda (Recarregar). Fica atras dos tiros e do aluno, como o
/// placar da fase do outro lado (V4).
class GradeDoSemestre {
public:
    /// 'direita': onde acaba a area do aluno - a grade fica antes do trilho da direita, espelhando o
    /// placar da fase, que fica depois do da esquerda.
    GradeDoSemestre(Scene& cena, Font* fonte, float direita, const Semestre::Andamento& andamento,
                    const Materias::Lista& materias);

    /// Da borda de cima da tela, e do trilho da direita (px): os do placar da fase.
    static constexpr float kMargem = 16.0f;
    /// Atras dos projeteis (88 a 92) e do aluno (100), na altura do placar da fase.
    static constexpr int kOrdem = 60;

    /// A recarga de cada aprendizado agora, na ordem do caderno (AprendizadosEmCampo::Recargas).
    void Recarregar(std::vector<Aprendizados::Recarga> recargas);

private:
    DrawGradeDoSemestreComponent* mDesenho = nullptr;
};
