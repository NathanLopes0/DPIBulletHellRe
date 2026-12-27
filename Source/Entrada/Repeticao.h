//
// O botao segurado que anda sozinho: numa lista comprida, um aperto por linha cansa.
//

#pragma once

/// Como a Borda, mas segurado ele bate de novo: depois de kEspera, a cada kEntre.
class Repeticao {
public:
    static constexpr float kEspera = 0.36f;
    static constexpr float kEntre = 0.075f;

    /// 'apertadaNoComeco': o botao que ja vinha segurado da tela anterior nao conta, nem repete, ate soltar.
    constexpr Repeticao(const bool apertadaNoComeco = false) : mPreso(apertadaNoComeco) {}

    /// 't': os segundos desde qualquer comeco, sempre o mesmo.
    bool Bateu(const bool agora, const float t) {
        if (!agora) {
            mAntes = mPreso = false;
            return false;
        }
        if (mPreso) return false;
        if (!mAntes) {
            mAntes = true;
            mProxima = t + kEspera;
            return true;
        }
        if (t < mProxima) return false;
        mProxima = t + kEntre;
        return true;
    }

private:
    bool mPreso;
    bool mAntes = false;
    float mProxima = 0.0f;
};
