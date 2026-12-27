//
// Created by gensh on 01/11/2025.
//

#include "BossAttackState.h"
#include "Boss.h"

#include "../Actor.h"
#include "../../Components/AIComponents/FSMComponent.h"
#include "../../Scenes/Battle/Battle.h"
#include "../../Regras/Nota.h"

BossAttackState::BossAttackState(FSMComponent* fsm,
                                 const std::string& name,
                                 float duration,
                                 const std::string& nextStateName)
    : FSMState(fsm, name),
      mDuration(duration),
      mNextStateName(nextStateName)
{
}

void BossAttackState::HandleStateTransition(float stateTime)
{
    // 1.
    if (stateTime < mDuration) {
        return;
    }

    // O segundo corpo nao transiciona, e nao decide a batalha.
    auto* corpo = dynamic_cast<Boss*>(mFSM->GetOwner());
    if (corpo && corpo->EhClone()) {
        return;
    }

    // Na luta de mais de uma decisao (a prova final do semestre), quem nao chega a nota desta fase para nela.
    if (const float minima = corpo ? corpo->NotaMinimaNoFimDe(mName) : 0.0f; minima > 0.0f) {
        if (const auto battle = dynamic_cast<Battle*>(corpo->GetScene())) {
            battle->FecharPendencias();
            if (battle->NotaAtual() < minima) {
                battle->EncerrarBatalha(false);
                return;
            }
        }
    }

    // Adicionar aqui lógicas personalizadas de mudança de estado. A nota decide no fim da ultima
    // fase regular: a terceira, ou a setima do Lucas Ferreira.
    if (mName == (corpo ? corpo->UltimaFaseRegular() : "StateThree")) {
        const auto scene = mFSM->GetOwner()->GetScene();

        if (const auto battle = dynamic_cast<Battle*>(scene)) {

            // A nota vem do Battle: e a da batalha em curso, nao a gravada - e com o que estava
            // pendente ja resolvido (a transacao aberta fecha antes de a nota decidir).
            battle->FecharPendencias();
            switch (Nota::AposTerceiraFase(battle->NotaAtual(), battle->FinalDesbloqueada())) {

                case Nota::Desfecho::VaiParaFinal:
                    mNextStateName = "StateFinal";
                    break;

                case Nota::Desfecho::Aprovado:
                    battle->EncerrarBatalha(true);
                    break;

                case Nota::Desfecho::Reprovado:
                    battle->EncerrarBatalha(false);
                    break;
            }
        }
    }

    if (mName == "StateFinal") {
        const auto scene = mFSM->GetOwner()->GetScene();

        if (const auto battle = dynamic_cast<Battle*>(scene)) {
            // Aqui a batalha acaba de qualquer jeito.
            battle->FecharPendencias();
            battle->EncerrarBatalha(battle->NotaAtual() >= Nota::kNotaAprovacao);
        }
    }

    // Se mNextStateName estiver vazio, ele "trava" neste estado.
    if (!mNextStateName.empty()) {
        mFSM->SetState(mNextStateName);
    }

}
