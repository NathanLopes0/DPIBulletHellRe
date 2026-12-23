//
// A grade do semestre no canto da luta (requisitos-semestre.md, S8).
//

#pragma once

#include <cstddef>
#include <vector>

#include "../../Curso/Aprendizados/Caderno.h"
#include "../../Curso/Aprendizados/Ritmo.h"
#include "../../Motor/Math.h"

class DrawGradeDoSemestreComponent;
class Font;
class Scene;
namespace Materias { struct Lista; }
namespace Semestre { class Andamento; }

/// O painel do canto de cima a direita da luta, so no semestre: as seis provas - a nota das feitas,
/// a da vez em dourado, as que vem apagadas - e, embaixo, os aprendizados de cada aluno com a recarga de
/// cada um (QuadroDoSemestre::Grade e Anotacoes; o desenho e o DrawGradeDoSemestreComponent). E montado uma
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

    /// A recarga de cada aprendizado do aluno 'quem' agora, na ordem do caderno dele
    /// (AprendizadosEmCampo::Recargas).
    void Recarregar(std::size_t quem, std::vector<Aprendizados::Recarga> recargas);

private:
    /// Os nomes dos aprendizados do aluno 'quem', embaixo das 'antes' linhas do outro; sem nenhum, o que
    /// a prova vale. 'canto': o de cima a esquerda do painel.
    static void EscreverOCaderno(Scene& cena, Font* fonte, Vector2 canto, const Aprendizados::Caderno& caderno,
                                 std::size_t quem, int antes);

    DrawGradeDoSemestreComponent* mDesenho = nullptr;
};
