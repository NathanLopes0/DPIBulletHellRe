//
// O instante entre apertar o botao e a tela trocar: a escolha pisca, e so depois a acao acontece.
//

#pragma once

#include <functional>
#include <utility>

#include "Conforto.h"

/// O pisca de quem escolheu, como num fliperama. Dura pouco (kDuracao; quem tem mais a mostrar pede uma espera
/// maior, e o pisca continua o mesmo), e quem aperta de novo pula: nada segura quem ja sabe o que quer. Puro: a cena diz quando comeca, o que fazer no fim, e desenha
/// com o Clarao e o Tempo.
class Confirmacao {
public:
    static constexpr float kDuracao = 0.26f;
    /// Quanto dura cada aceso e cada apagado.
    static constexpr float kPiscada = 0.052f;

    /// Comeca a piscar; 'noFim' roda uma vez, quando termina, 'espera' segundos depois. Com uma ja andando,
    /// nao faz nada.
    void Comecar(std::function<void()> noFim, const float espera = kDuracao) {
        if (Andando()) return;
        mNoFim = std::move(noFim);
        mEspera = espera;
        mTempo = 0.0f;
    }
    [[nodiscard]] bool Andando() const { return mTempo >= 0.0f; }
    /// Os segundos desde que comecou; negativo sem nenhuma andando.
    [[nodiscard]] float Tempo() const { return mTempo; }
    /// A escolha esta acesa agora? Comeca acesa: o botao responde no mesmo quadro.
    [[nodiscard]] bool Clarao() const { return ClaraoEm(mTempo); }
    /// O mesmo, 'tempo' segundos depois da escolha (Tempo).
    [[nodiscard]] static bool ClaraoEm(const float tempo) {
        return tempo >= 0.0f && tempo < kDuracao && Conforto::Firme(static_cast<int>(tempo / kPiscada) % 2 == 0);
    }

    void Atualizar(const float deltaTime) {
        if (!Andando()) return;
        mTempo += deltaTime;
        if (mTempo >= mEspera) Terminar();
    }
    /// O botao de novo: a acao acontece ja.
    void Pular() {
        if (Andando()) Terminar();
    }

private:
    void Terminar() {
        mTempo = -1.0f;
        // Sai do membro antes de rodar: a acao pode comecar outra.
        const std::function<void()> noFim = std::exchange(mNoFim, nullptr);
        if (noFim) noFim();
    }

    float mTempo = -1.0f;
    float mEspera = kDuracao;
    std::function<void()> mNoFim;
};
