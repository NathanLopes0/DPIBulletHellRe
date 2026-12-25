//
// Os broches das mencoes do Modo Semestre: a fileira do boletim, e o que vai ao lado do nome.
//

#pragma once

#include <array>

#include "../Aluno/Progresso.h"
#include "../Aluno/RecordeDoSemestre.h"
#include "../Motor/Math.h"

class DrawAnimatedComponent;
class DrawCaixaComponent;
class Scene;

/// Uma fileira centrada com um broche por mencao (RecordeDoSemestre::kBroches): aceso na cor dela quando o
/// aluno a tem, e em silhueta quando falta. A Turma Fechada fica dourada com a versao dourada dela. A folha
/// vem de Ferramentas/gerar_interface.py.
class FileiraDeBroches {
public:
    FileiraDeBroches(Scene& cena, const Vector2& meio, int ordem = 200);

    void Mostrar(const Progresso& progresso);
    void Esconder();
    /// A moldura em volta do broche 'qual'; negativo, em nenhum.
    void Apontar(int qual);

    /// Um broche sozinho, escondido ate MostrarODoNome: o que o aluno escolheu, ao lado do nome dele.
    static DrawAnimatedComponent* CriarODoNome(Scene& cena, const Vector2& onde, int ordem = 200);
    /// Devolve se ele tem um.
    static bool MostrarODoNome(DrawAnimatedComponent* broche, const Progresso& progresso);
    /// O lugar dele, a esquerda de um nome centrado em 'nome' com esta largura.
    static Vector2 AoLadoDe(const Vector2& nome, float largura);

    /// O lado de um broche na tela, e o espaco entre dois (px).
    static constexpr float kLado = 34.0f;
    static constexpr float kEntre = 10.0f;

private:
    /// O x do broche 'qual', a partir do meio da fileira.
    static float DeLado(std::size_t qual);

    Vector2 mMeio;
    std::array<DrawAnimatedComponent*, RecordeDoSemestre::kBroches> mBroches{};
    DrawCaixaComponent* mCursor = nullptr;
};
