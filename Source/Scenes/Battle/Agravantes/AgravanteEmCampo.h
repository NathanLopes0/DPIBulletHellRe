//
// O agravante da prova do semestre valendo na luta (requisitos-semestre.md, S7): um ouvinte da batalha que
// cria o agravante da materia, no nivel da etapa, e o chama a cada quadro. Ele poe coisa a mais em campo -
// tiros lentos da fabrica do proprio chefe, parte deles derrubavel - por cima da prova de sempre.
// So existe no semestre, na etapa com agravante e na materia que ja tem o dela: fora disso, a luta e a de
// sempre (P1).
//

#pragma once

#include <memory>

#include "../OuvinteDaBatalha.h"
#include "../../../Curso/Agravantes/Agravantes.h"
#include "../../../Motor/Math.h"

class Battle;
class BossProjectile;
class Player;

namespace PoderesDoAluno {
    class Campo;
}

namespace Agravantes {

    /// Um agravante em campo: anda no relogio da luta valendo e se desenha nas linhas do campo.
    class Agravante {
    public:
        virtual ~Agravante() = default;
        virtual void Atualizar(PoderesDoAluno::Campo& campo, float deltaTime) = 0;
        virtual void Desenhar(PoderesDoAluno::Campo& campo) = 0;
    };

    /// Solta um tiro lento do chefe em 'onde', a 'velocidade': o primeiro tipo de projetil dele (pelo
    /// nome), derrubavel um em cada kDerrubavelACada. Devolve o tiro; sem chefe ou sem fabrica, nulo.
    BossProjectile* Lancar(Battle& batalha, Vector2 onde, Vector2 velocidade, int& contagem);

    std::unique_ptr<Agravante> CriarMapaDeCalor(int nivel);
    std::unique_ptr<Agravante> CriarOverfitting(int nivel);
    std::unique_ptr<Agravante> CriarDeadlock(int nivel);
    std::unique_ptr<Agravante> CriarPaginacao(int nivel);
    std::unique_ptr<Agravante> CriarConvolucao(int nivel);
    std::unique_ptr<Agravante> CriarLacoInfinito(int nivel);
    std::unique_ptr<Agravante> CriarVazamento(int nivel);
    std::unique_ptr<Agravante> CriarMutacao(int nivel);
    std::unique_ptr<Agravante> CriarScopeCreep(int nivel);
}

class AgravanteEmCampo : public OuvinteDaBatalha {
public:
    AgravanteEmCampo(Battle& batalha, Player& aluno, Agravantes::Id id, int nivel);
    ~AgravanteEmCampo() override;

    void AoPassarOTempo(Battle& b, float deltaTime, bool emPausa) override;
    void AoFimDoQuadro(Battle& b) override;

    /// Embaixo dos efeitos dos aprendizados (30) e dos tiros: o agravante e o fundo.
    static constexpr int kOrdem = 25;

private:
    std::unique_ptr<PoderesDoAluno::Campo> mCampo;
    std::unique_ptr<Agravantes::Agravante> mAgravante;
};
