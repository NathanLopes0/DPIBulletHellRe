//
// As regras dos poderes da INF 110, o Andre (INF110.h).
//

#include "INF110.h"

#include <algorithm>
#include <cmath>

namespace Aprendizados {

    bool Return::Chama(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    float Return::Rapidez(const int seguidas) {
        const int aMais = std::max(0, seguidas - 1);
        return std::min(kTeto, kRapidez * (1.0f + kAMaisPorChamada * static_cast<float>(aMais)));
    }

    Vector2 Return::Queda(const Vector2 de, const float meio, const float desde) {
        // Cai reto; quem ja esta abaixo do meio sobe ate ele.
        const float d = std::max(0.0f, desde) * kQueda;
        const float y = de.y < meio ? std::min(meio, de.y + d) : std::max(meio, de.y - d);
        return Vector2(de.x, y);
    }

    bool Ponteiro::Aponta(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    Vector2 Ponteiro::Virar(const Vector2 velocidade, const Vector2 ate, const float dt) {
        const float rapidez = velocidade.Length();
        if (rapidez < 1.0e-3f || ate.LengthSq() < 1.0e-6f) return velocidade;
        const float agora = std::atan2(velocidade.y, velocidade.x);
        const float quer = std::atan2(ate.y, ate.x);
        // A menor volta de um ao outro, em (-pi, pi].
        float falta = std::remainder(quer - agora, Math::TwoPi);
        const float max = kGiro * Math::Pi / 180.0f * std::max(0.0f, dt);
        falta = std::clamp(falta, -max, max);
        const float a = agora + falta;
        return Vector2(std::cos(a), std::sin(a)) * rapidez;
    }

    void Malloc::Memoria::Vazar() {
        if (Abertos() >= kCabem) mAbertos.erase(mAbertos.begin());
        mAbertos.push_back(0.0f);
    }

    int Malloc::Memoria::Andar(const float dt) {
        int acertos = 0;
        for (float& idade : mAbertos) {
            const float antes = idade;
            idade = std::min(kDura, idade + dt);
            acertos += static_cast<int>(std::floor(idade / kEntre)) - static_cast<int>(std::floor(antes / kEntre));
        }
        mAbertos.erase(std::remove_if(mAbertos.begin(), mAbertos.end(), [](const float idade) { return idade >= kDura; }),
                       mAbertos.end());
        return acertos;
    }

    float Malloc::Memoria::Resta() const { return mAbertos.empty() ? 0.0f : 1.0f - mAbertos.back() / kDura; }

    bool Breakpoint::Pode(const float t, const float ultimo) { return ultimo < 0.0f || t - ultimo >= kEntre; }

    Recarga Breakpoint::EmT(const float t, const float ultimo) {
        if (ultimo < 0.0f) return {false, 1.0f};
        const float desde = t - ultimo;
        if (desde < kParada) return {true, 1.0f - desde / kParada};
        return Enchendo(ultimo, ultimo + kEntre, t);
    }

    int Breakpoint::Linha(const int vez) { return 42 + 7 * std::max(0, vez); }

    void ErroDeCompilacao::Compilador::Acertou() {
        if (++mAcertos < kAcertos) return;
        mAcertos = 0;
        Derrubou();
    }

    void ErroDeCompilacao::Compilador::Derrubou() { mErros = std::min(kErros, mErros + 1); }

    bool ErroDeCompilacao::Compilador::Andar(const float dt) {
        mEspera = std::max(0.0f, mEspera - dt);
        if (mErros < kErros || mEspera > 0.0f) return false;
        mErros = 0;
        mEspera = kEntre;
        return true;
    }

    float ErroDeCompilacao::Compilador::Fracao() const {
        const float erros = static_cast<float>(mErros) + static_cast<float>(mAcertos) / static_cast<float>(kAcertos);
        return std::min({1.0f, erros / static_cast<float>(kErros), 1.0f - mEspera / kEntre});
    }

    float Acumulador::Onda(const int n) {
        return kOnda + kPorGasto * static_cast<float>(AMais(n)) / static_cast<float>(kPasso);
    }

    int Acumulador::AMais(const int n) { return std::clamp(kPasso * n, 0, kTeto); }

    Vector2 While::Lugar(const int k, const int n, const float t) {
        // A primeira sai de cima do aluno, e o laco roda no sentido do relogio.
        const float a = Math::TwoPi * (t / kVolta + static_cast<float>(k) / static_cast<float>(std::max(1, n))) - Math::Pi / 2.0f;
        return Vector2(kRaio * std::cos(a), kRaio * std::sin(a));
    }

    bool While::Encosta(const Vector2 duvida, const Vector2 tiro, const float raio) {
        const float perto = kRaioDaDuvida + std::max(0.0f, raio);
        return (tiro - duvida).LengthSq() <= perto * perto;
    }
}
