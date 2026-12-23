//
// Os raspoes dos poderes da classe Raspao: o tiro que passou rente, e a conta de cada poder.
//

#pragma once

#include "Ritmo.h"
#include "../../Motor/Math.h"

/// O poder desta classe age quando o aluno passa de raspao em tantos tiros do professor (Regras/Raspao.h
/// diz o que e um raspao). O risco e do aluno: nenhum deles o protege do tiro que acerta.
namespace Aprendizados::Raspoes {

    /// O tiro que passou rente, no quadro em que entrou na faixa do raspao.
    struct TiroRente {
        Vector2 aluno;        ///< o centro do aluno
        Vector2 tiro;         ///< o centro do tiro
        Vector2 velocidade;   ///< a do tiro (px/s)
        /// De que lado do aluno ele passa: -1 a esquerda, 1 a direita.
        [[nodiscard]] int Lado() const { return tiro.x < aluno.x ? -1 : 1; }
    };

    /// Depois de agir, cada poder da classe descansa por tanto (s), e o raspao que vier nao conta para ele. Com o
    /// campo cheio passa mais de um tiro rente por segundo; com ele vazio, um a cada tantos: sem o descanso, o
    /// mesmo poder agiria dez vezes mais na ultima prova que na primeira.
    constexpr float kDescanso = 6.0f;

    class Descanso {
    public:
        void Comecar() { mResta = kDescanso; }
        void Andar(float dt);
        [[nodiscard]] bool Valendo() const { return mResta > 0.0f; }
        /// A barra no descanso: acesa, esvaziando.
        [[nodiscard]] Recarga NaGrade() const { return {true, mResta / kDescanso}; }

    private:
        float mResta = 0.0f;
    };

    /// A conta de um poder: a cada tantos raspoes, ele age.
    class Conta {
    public:
        explicit Conta(const int raspoes) : mRaspoes(raspoes) {}
        /// O combo da classe (o off-by-one): a conta comeca em 1, e nao em zero - ja, e cada vez que recomeca.
        void ComecarDeUm();
        /// Mais um raspao. Devolve se contou: fechada, ou no descanso, a conta nao anda.
        bool Somar();
        void Andar(const float dt) { mDescanso.Andar(dt); }
        /// Se ela fechou, e o poder ainda nao agiu.
        [[nodiscard]] bool Fechou() const { return mQuantos >= mRaspoes; }
        /// O poder agiu: ela recomeca, depois do descanso.
        void Recomecar();
        [[nodiscard]] int Quantos() const { return mQuantos; }
        /// A barra: enche com a conta; depois de agir, a do descanso.
        [[nodiscard]] Recarga NaGrade() const;

    private:
        int mRaspoes;
        int mComeca = 0;
        int mQuantos = 0;
        Descanso mDescanso;
    };
}
