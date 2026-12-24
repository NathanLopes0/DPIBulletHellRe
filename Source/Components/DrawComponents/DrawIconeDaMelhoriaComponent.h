//
// O icone de uma melhoria das horas complementares.
//

#pragma once

#include "DrawComponent.h"
#include "../../Aluno/HorasDoSemestre.h"

/// O desenho de uma melhoria (HorasDoSemestre.h), centrado no ator, em pixels grandes (Pixels.h): as duas
/// setas da troca de carta (Monitoria), a prova de segunda chamada (Prova Substitutiva), o frasco do
/// laboratorio (Bolsa de Pesquisa), o papel do medico (Atestado) e as divisas (Veterano).
class DrawIconeDaMelhoriaComponent : public DrawComponent {

public:
    DrawIconeDaMelhoriaComponent(class Actor* owner, HorasDoSemestre::Melhoria melhoria, int drawOrder);
    void Draw(SDL_Renderer* renderer) override;

    /// O lado do desenho inteiro (px).
    static constexpr int kTamanho = 56;

private:
    HorasDoSemestre::Melhoria mMelhoria;
};
