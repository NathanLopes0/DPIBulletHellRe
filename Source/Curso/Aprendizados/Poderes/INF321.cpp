//
// As regras dos poderes da INF 321 (INF321.h).
//

#include "INF321.h"

#include <algorithm>
#include <cmath>

namespace Aprendizados {

    bool Css::Estiliza(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    Css::Media Css::DoMomento(const bool andando, const bool foco) {
        if (foco) return Media::Foco;
        return andando ? Media::Andando : Media::Parado;
    }

    const char* Css::Regra(const Media m) {
        switch (m) {
            case Media::Parado:  return "{ display: grid }";
            case Media::Andando: return "{ transform: rotate }";
            case Media::Foco:    return "{ width: 200% }";
        }
        return "";
    }

    Vector2 Css::NaVolta(const float t) {
        const float u = std::clamp(t / kVolta, 0.0f, 1.0f);
        const float a = -Math::Pi / 2.0f + Math::TwoPi * u;
        return Vector2(std::cos(a), std::sin(a)) * kGiro;
    }

    bool Promise::Promete(const int n) { return n >= 0 && n % kCadaQuantas == kCadaQuantas - 1; }

    Promise::Fase Promise::EmQue(const float idade) {
        if (idade < kVoo) return Fase::Voando;
        return idade < kVoo + kPendente ? Fase::Pendente : Fase::Resolvida;
    }

    bool Transition::MeiaVolta(const int antes, const int agora) {
        if (antes <= 0 || agora <= 0) return false;
        const int d = ((agora - antes) % 8 + 8) % 8;
        return d >= 3 && d <= 5;
    }

    bool Transition::Rumo::Andar(const float dt, const int direcao) {
        if (direcao == 0) {
            mParado += dt;
            if (mParado > kEsquece) {
                mAntes = 0;
                mCorrendo = 0.0f;
            }
            return false;
        }
        mParado = 0.0f;
        const bool virou = MeiaVolta(mAntes, direcao);
        const bool vale = virou && mCorrendo >= kCorrida;
        mCorrendo = virou ? dt : mCorrendo + dt;
        mAntes = direcao;
        return vale;
    }

    Vector2 Redirecionado::Volta(const Vector2 v) {
        const float rapidez = v.Length();
        if (rapidez < 1.0f) return Vector2(0.0f, -kParado);
        Vector2 rumo(-v.x / rapidez, -std::fabs(v.y) / rapidez);
        // Pelo menos 30 graus para cima: o seno de 30 e 0,5.
        if (rumo.y > -0.5f) {
            const float lado = rumo.x < 0.0f ? -1.0f : 1.0f;
            rumo = Vector2(lado * 0.8660254f, -0.5f);
        }
        return rumo * rapidez;
    }

    int LocalStorage::Ler(const int salvas, const int comeca, const int cabem) {
        return std::min(cabem, comeca + std::max(0, salvas));
    }
}
