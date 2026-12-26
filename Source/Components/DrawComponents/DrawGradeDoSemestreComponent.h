//
// A grade do semestre no canto da luta: o painel, as celulas das provas e a recarga dos aprendizados.
//

#pragma once

#include <cstddef>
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
/// painel cresce uma linha. Na dupla (S11), os do primeiro aluno e, embaixo de um risco, os do segundo,
/// cada um na cor dele. Os textos sao da GradeDoSemestre; aqui, o resto.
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
    /// Os aprendizados de cada linha, e de uma linha para a outra (px): assim o nome de cada um cabe
    /// inteiro. Antes da oitava prova sao sete, e mais os combos.
    static constexpr int kPorLinha = 3;
    static constexpr float kEntreLinhas = 16.0f;
    /// A barra da recarga.
    static constexpr float kLarguraDaRecarga = 24.0f;
    static constexpr float kAlturaDaRecarga = 6.0f;

    DrawGradeDoSemestreComponent(class Actor* owner, int drawOrder);

    /// O que desenhar: as celulas das provas, e quantos aprendizados tem o caderno de cada aluno.
    void Definir(std::vector<QuadroDoSemestre::Celula> celulas, const std::vector<int>& porAluno);
    /// A recarga de cada aprendizado do aluno 'quem' agora, na ordem do caderno dele
    /// (AprendizadosEmCampo::Recargas).
    void Recarregar(std::size_t quem, std::vector<Aprendizados::Recarga> recargas);

    /// Do canto de cima a esquerda do painel: o meio da celula 'k' de 'n', e a largura de cada uma.
    [[nodiscard]] static Vector2 MeioDaCelula(int k, int n);
    [[nodiscard]] static float LarguraDaCelula(int n);
    /// Do canto de cima a esquerda do painel: onde comeca a fatia do aprendizado 'k' de 'n' (no meio
    /// da altura da linha dele), e a largura de cada fatia - a de uma linha cheia, com mais de tres.
    /// 'antes': as linhas do outro aluno, em cima destas.
    [[nodiscard]] static Vector2 ComecoDaAnotacao(int k, int n, int antes = 0);
    [[nodiscard]] static float LarguraDaAnotacao(int n);
    /// As linhas de um caderno com 'n' aprendizados: ao menos uma.
    [[nodiscard]] static int Linhas(int n);
    /// A altura do painel com 'linhas' linhas de aprendizados, as de todos os alunos.
    [[nodiscard]] static float Altura(int linhas);
    /// Quanto a barra da recarga ocupa, no comeco da fatia.
    [[nodiscard]] static float LarguraDaRecarga() { return kLarguraDaRecarga; }

    void Draw(SDL_Renderer* renderer) override;

private:
    /// Os aprendizados de um aluno: quantos sao e a barra de cada um.
    struct Caderno {
        int quantos = 0;
        std::vector<Aprendizados::Recarga> recargas;
    };
    void DesenharAsRecargas(SDL_Renderer* renderer, Vector2 canto, std::size_t quem, int antes) const;

    std::vector<QuadroDoSemestre::Celula> mCelulas;
    /// Um por aluno.
    std::vector<Caderno> mCadernos;
};
