//
// O cerco da prova oral.
//

#include "Cerco.h"

#include <algorithm>
#include <cmath>

namespace Cerco {

    namespace {
        const float kPasso = Math::TwoPi / static_cast<float>(kPecas);
    }

    Vector2 CentroNoCampo(const Vector2 visado, const Campo& campo) {
        if (campo.direita <= campo.esquerda || campo.baixo <= campo.topo) return visado;
        const float margem = kRaioInicial + kRaioDaPeca;
        const auto prender = [margem](const float v, const float de, const float ate) {
            // Campo menor que a roda: o meio dele.
            if (ate - de < 2.0f * margem) return (de + ate) / 2.0f;
            return std::clamp(v, de + margem, ate - margem);
        };
        return Vector2(prender(visado.x, campo.esquerda, campo.direita), prender(visado.y, campo.topo, campo.baixo));
    }

    void Estado::Comecar(const Vector2 visado, const float tempo, const Campo campo) {
        mCampo = campo;
        mCentro = CentroNoCampo(visado, campo);
        mTempo = std::max(0.1f, tempo);
        mDecorrido = 0.0f;
        mAviso = kAviso;
        mQuebrada.fill(false);
    }

    void Estado::Cancelar() {
        mTempo = 0.0f;
        mDecorrido = 0.0f;
        mAviso = 0.0f;
        mQuebrada.fill(false);
    }

    float Estado::Raio() const {
        if (!Ativo()) return 0.0f;
        const float u = std::clamp(mDecorrido / mTempo, 0.0f, 1.0f);
        return kRaioInicial + (kRaioFinal - kRaioInicial) * u;
    }

    float Estado::Resto() const {
        return Ativo() ? std::clamp(1.0f - mDecorrido / mTempo, 0.0f, 1.0f) : 0.0f;
    }

    Vector2 Estado::Peca(const int peca) const {
        const float a = kPasso * static_cast<float>(peca);
        return mCentro + Vector2(Math::Cos(a), Math::Sin(a)) * Raio();
    }

    bool Estado::Inteira(const int peca) const {
        return Ativo() && peca >= 0 && peca < kPecas && !mQuebrada[static_cast<std::size_t>(peca)];
    }

    int Estado::Quebradas() const {
        return static_cast<int>(std::count(mQuebrada.begin(), mQuebrada.end(), true));
    }

    bool Estado::Quebrar(const int peca) {
        if (!Valendo() || !Inteira(peca)) return false;
        mQuebrada[static_cast<std::size_t>(peca)] = true;
        return true;
    }

    int Estado::Setor(const Vector2 ponto) const {
        const Vector2 d = ponto - mCentro;
        float a = Math::Atan2(d.y, d.x);
        if (a < 0.0f) a += Math::TwoPi;
        return static_cast<int>(std::lround(a / kPasso)) % kPecas;
    }

    bool Estado::NaBrecha(const Vector2 ponto) const {
        return Valendo() && mQuebrada[static_cast<std::size_t>(Setor(ponto))];
    }

    Vector2 Estado::Prender(const Vector2 ponto, const float raio) const {
        if (!Valendo()) return ponto;
        const Vector2 d = ponto - mCentro;
        const float distancia = d.Length();
        const float limite = std::max(0.0f, Raio() - raio);
        if (distancia <= limite || NaBrecha(ponto)) return ponto;
        if (distancia <= 0.0f) return mCentro;
        return mCentro + d * (limite / distancia);
    }

    bool Estado::Barra(const Vector2 ponto, const float raio) const {
        if (!Valendo()) return false;
        if ((ponto - mCentro).Length() > Raio() + kRaioDaPeca + raio) return false;
        return !NaBrecha(ponto);
    }

    Fim Estado::Avancar(const float dt, const Vector2 visado) {
        if (!Ativo()) return Fim::Nao;
        if (mAviso > 0.0f) {
            mCentro = CentroNoCampo(visado, mCampo);
            mAviso = std::max(0.0f, mAviso - dt);
            return Fim::Nao;
        }
        // Fora da roda: pela brecha, passou; sem brecha nenhuma, foi parar la de outro jeito.
        if ((visado - mCentro).Length() > Raio() + kRaioDaPeca) {
            const Fim fim = Quebradas() > 0 ? Fim::Saiu : Fim::Desfeito;
            Cancelar();
            return fim;
        }
        mDecorrido += dt;
        if (mDecorrido >= mTempo) {
            Cancelar();
            return Fim::Fechou;
        }
        return Fim::Nao;
    }
}
