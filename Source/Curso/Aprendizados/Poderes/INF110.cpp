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

    Vector2 Goto::Rumo(const int direcao) {
        if (direcao < 1 || direcao > 8) return Vector2::Zero;
        const float a = static_cast<float>(direcao - 1) * Math::Pi / 4.0f;
        return Vector2(std::cos(a), std::sin(a));
    }

    std::optional<Vector2> Goto::Destino(const Vector2 de, const Vector2 rumo, const std::vector<Perigo>& perigos,
                                         const Vector2 minimo, const Vector2 maximo) {
        if (rumo.LengthSq() < 1.0e-6f) return std::nullopt;
        // Do mais longe ao mais perto: o primeiro lugar livre e dentro dos limites.
        const int passos = static_cast<int>(std::floor(kAlcance / kPasso + 1.0e-3f));
        for (int k = passos; k >= 1; --k) {
            const Vector2 p = de + rumo * (kPasso * static_cast<float>(k));
            if (p.x < minimo.x || p.x > maximo.x || p.y < minimo.y || p.y > maximo.y) continue;
            const bool livre = std::none_of(perigos.begin(), perigos.end(), [&](const Perigo& perigo) {
                const float longe = kLivre + perigo.raio;
                return (perigo.centro - p).LengthSq() < longe * longe;
            });
            if (livre) return p;
        }
        return std::nullopt;
    }

    bool Goto::Armado(const float t, const float ultimo) {
        return t >= (ultimo < 0.0f ? kEspera : ultimo + kEspera);
    }

    Recarga Goto::EmT(const float t, const float ultimo) {
        if (Armado(t, ultimo)) return {true, 1.0f};
        const float de = ultimo < 0.0f ? 0.0f : ultimo;
        return Enchendo(de, de + kEspera, t);
    }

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
}
