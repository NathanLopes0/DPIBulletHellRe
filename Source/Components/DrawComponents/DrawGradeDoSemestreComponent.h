//
// A grade do semestre no canto da luta: o painel, as celulas das provas e a recarga dos aprendizados.
//

#pragma once

#include <vector>

#include "DrawComponent.h"
#include "../../Curso/Aprendizados/Ritmo.h"
#include "../../Interface/QuadroDoSemestre.h"
#include "../../Motor/Math.h"

/// O painel do canto de cima a direita da luta no semestre (GradeDoSemestre, requisitos-semestre.md
/// S8): uma caixa escura com a linha das provas - a da vez com a moldura dourada, as feitas na cor do
/// resultado, as que vem apagadas, e uma orelha vermelha nas do Dificil - e, embaixo, a barra da
/// recarga de cada aprendizado, na cor do aluno (V6): enche ate ele agir de novo e, enquanto ele age,
/// fica acesa, esvaziando. Os aprendizados vao de tres em tres por linha: do quarto em diante, o
/// painel cresce uma linha. Os textos sao da GradeDoSemestre; aqui, o resto.
/// O dono fica no meio do painel.
class DrawGradeDoSemestreComponent : public DrawComponent {
public:
    /// O painel e as celulas (px).
    static constexpr float kLargura = 336.0f;
    /// A altura com uma linha de aprendizados (ou nenhum); cada linha a mais soma kEntreLinhas.
    static constexpr float kAltura = 64.0f;
    static constexpr float kMargem = 8.0f;
    static constexpr float kTopoDasCelulas = 7.0f;
    static constexpr float kAlturaDaCelula = 24.0f;
    static constexpr float kEntreCelulas = 4.0f;
    /// O meio da primeira linha dos aprendizados, do topo do painel.
    static constexpr float kMeioDosAprendizados = 47.0f;
    /// Os aprendizados de cada linha, e de uma linha para a outra (px): com cinco - o maximo, antes
    /// da sexta prova -, o nome de cada um ainda cabe inteiro.
    static constexpr int kPorLinha = 3;
    static constexpr float kEntreLinhas = 16.0f;
    /// A barra da recarga.
    static constexpr float kLarguraDaRecarga = 24.0f;
    static constexpr float kAlturaDaRecarga = 6.0f;

    DrawGradeDoSemestreComponent(class Actor* owner, int drawOrder);

    /// O que desenhar: as celulas das provas, e quantos aprendizados o caderno tem.
    void Definir(std::vector<QuadroDoSemestre::Celula> celulas, int aprendizados);
    /// A recarga de cada aprendizado agora, na ordem do caderno (AprendizadosEmCampo::Recargas).
    void Recarregar(std::vector<Aprendizados::Recarga> recargas) { mRecargas = std::move(recargas); }

    /// Do canto de cima a esquerda do painel: o meio da celula 'k' de 'n', e a largura de cada uma.
    [[nodiscard]] static Vector2 MeioDaCelula(int k, int n);
    [[nodiscard]] static float LarguraDaCelula(int n);
    /// Do canto de cima a esquerda do painel: onde comeca a fatia do aprendizado 'k' de 'n' (no meio
    /// da altura da linha dele), e a largura de cada fatia - a de uma linha cheia, com mais de tres.
    [[nodiscard]] static Vector2 ComecoDaAnotacao(int k, int n);
    [[nodiscard]] static float LarguraDaAnotacao(int n);
    /// A altura do painel com 'n' aprendizados.
    [[nodiscard]] static float Altura(int n);
    /// Quanto a barra da recarga ocupa, no comeco da fatia.
    [[nodiscard]] static float LarguraDaRecarga() { return kLarguraDaRecarga; }

    void Draw(SDL_Renderer* renderer) override;

private:
    std::vector<QuadroDoSemestre::Celula> mCelulas;
    int mAprendizados = 0;
    std::vector<Aprendizados::Recarga> mRecargas;
};
