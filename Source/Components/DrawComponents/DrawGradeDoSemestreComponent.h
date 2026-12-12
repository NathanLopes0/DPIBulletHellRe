//
// A grade do semestre no canto da luta: o painel, as celulas das provas e os pontos do nivel.
//

#pragma once

#include <vector>

#include "DrawComponent.h"
#include "../../Interface/QuadroDoSemestre.h"
#include "../../Motor/Math.h"

/// O painel do canto de cima a direita da luta no semestre (GradeDoSemestre, requisitos-semestre.md
/// S8): uma caixa escura com a linha das provas - a da vez com a moldura dourada, as feitas na cor do
/// resultado, as que vem apagadas, e uma orelha vermelha nas do Dificil - e, embaixo, os pontos do
/// nivel de cada aprendizado, na cor do aluno. Os textos sao da GradeDoSemestre; aqui, o resto.
/// O dono fica no meio do painel.
class DrawGradeDoSemestreComponent : public DrawComponent {
public:
    /// O painel e as celulas (px).
    static constexpr float kLargura = 336.0f;
    static constexpr float kAltura = 64.0f;
    static constexpr float kMargem = 8.0f;
    static constexpr float kTopoDasCelulas = 7.0f;
    static constexpr float kAlturaDaCelula = 24.0f;
    static constexpr float kEntreCelulas = 4.0f;
    /// O meio da linha dos aprendizados, do topo do painel.
    static constexpr float kMeioDosAprendizados = 47.0f;
    /// Os pontos do nivel: o lado de cada um e o espaco entre eles.
    static constexpr float kPonto = 6.0f;
    static constexpr float kEntrePontos = 3.0f;

    DrawGradeDoSemestreComponent(class Actor* owner, int drawOrder);

    /// O que desenhar: as celulas das provas, e o nivel de cada aprendizado, na ordem do caderno.
    void Definir(std::vector<QuadroDoSemestre::Celula> celulas, std::vector<int> niveis);

    /// Do canto de cima a esquerda do painel: o meio da celula 'k' de 'n', e a largura de cada uma.
    [[nodiscard]] static Vector2 MeioDaCelula(int k, int n);
    [[nodiscard]] static float LarguraDaCelula(int n);
    /// Do canto de cima a esquerda do painel: onde comeca a fatia do aprendizado 'k' de 'n' (no meio
    /// da altura da linha), e a largura de cada fatia.
    [[nodiscard]] static Vector2 ComecoDaAnotacao(int k, int n);
    [[nodiscard]] static float LarguraDaAnotacao(int n);
    /// Quanto os pontos do nivel ocupam, no comeco da fatia.
    [[nodiscard]] static float LarguraDosPontos();

    void Draw(SDL_Renderer* renderer) override;

private:
    std::vector<QuadroDoSemestre::Celula> mCelulas;
    std::vector<int> mNiveis;
};
