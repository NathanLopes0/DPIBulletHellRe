//
// O ritmo dos poderes (Ritmo.h).
//

#include "Ritmo.h"

#include <algorithm>
#include <cmath>

namespace Aprendizados {

    Recarga Enchendo(const float de, const float ate, const float t) {
        if (ate <= de) return {false, t >= ate ? 1.0f : 0.0f};
        return {false, std::clamp((t - de) / (ate - de), 0.0f, 1.0f)};
    }

    int Ritmo::Vezes(const float t) const {
        if (t < primeiro || periodo <= 0.0f) return t < primeiro ? 0 : 1;
        return 1 + static_cast<int>(std::floor((t - primeiro) / periodo));
    }

    float Ritmo::Comeco(const int n) const {
        return primeiro + periodo * static_cast<float>(std::max(0, n));
    }

    bool Ritmo::Agindo(const float t) const {
        const int n = Vezes(t);
        return n > 0 && t < Comeco(n - 1) + duracao;
    }

    Recarga Ritmo::EmT(const float t) const {
        const int n = Vezes(t);
        if (n == 0) return Enchendo(0.0f, primeiro, t);
        const float comeco = Comeco(n - 1);
        if (t < comeco + duracao) return {true, std::clamp(1.0f - (t - comeco) / duracao, 0.0f, 1.0f)};
        return Enchendo(comeco + duracao, Comeco(n), t);
    }

    float Ritmo::Pular(const float t) const {
        const int n = Vezes(t);
        // Agindo, ou sem proxima vez (de periodo zero, ele age uma vez so): 't' mesmo.
        if (Agindo(t) || (periodo <= 0.0f && n > 0)) return t;
        // O comeco da vez n, em float, pode cair um tiquinho antes da conta de Vezes: o primeiro tempo
        // em que ela ja conta mais uma.
        float alvo = std::max(t, Comeco(n));
        while (Vezes(alvo) <= n) alvo = std::nextafter(alvo, alvo + 1.0f);
        return alvo;
    }

    float Ritmo::Adiantar(const float t, const float fracao) const {
        if (Agindo(t) || fracao <= 0.0f || (periodo <= 0.0f && Vezes(t) > 0)) return t;
        if (fracao >= 1.0f) return Pular(t);
        const int n = Vezes(t);
        // A espera inteira: ate a primeira vez, ou do fim da anterior ate a proxima.
        const float espera = n == 0 ? primeiro : periodo - duracao;
        const float alvo = t + espera * fracao;
        return alvo >= Comeco(n) ? Pular(t) : alvo;
    }

    Recarga RelogioDoPoder::NaGrade(const Recarga dele, const Ritmo* ritmo) const {
        if (desde == 0.0f || !ritmo || ritmo->Vezes(t) > 0) return dele;
        return Enchendo(desde, ritmo->primeiro, t);
    }

    void RelogioDoPoder::Puxar(const Ritmo& ritmo) {
        if (encher > 0.0f) t = ritmo.Adiantar(t, encher);
        if (pular) t = ritmo.Pular(t);
        encher = 0.0f;
        pular = false;
    }

    void RelogioDoPoder::Andar(const float dt, const bool agindo) {
        // Sem alavanca, a mesma soma do relogio da luta (Campo::Andar).
        if (naEspera == 1.0f && naVez == 1.0f) {
            t += dt;
            return;
        }
        t += agindo ? dt / naVez : dt * naEspera;
    }
}
