//
// O que os poderes de raspao dividem na luta (RaspaoEmCampo.h).
//

#include "RaspaoEmCampo.h"

#include <algorithm>
#include <cmath>

#include "../../../Actors/Player/Player.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"

namespace PoderesDoAluno {

    namespace R = Aprendizados::Raspoes;

    void FaixaDoRaspao::Raspou(const R::TiroRente& rente) {
        const Vector2 d = rente.tiro - rente.aluno;
        mAngulo = std::atan2(d.y, d.x);
        mIdade = 0.0f;
    }

    void FaixaDoRaspao::Atualizar(const float deltaTime) { mIdade = std::min(kVida, mIdade + deltaTime); }

    void FaixaDoRaspao::Desenhar(const Campo& campo) const {
        DrawLinhasComponent& l = campo.Linhas();
        const Vector2 c = campo.Centro();
        const float raio = campo.aluno.AlcanceDoRaspao();
        Circulo(l, c, raio, campo.Cor(90), 24);
        if (mIdade >= kVida) return;
        // O arco do lado em que o tiro passou.
        constexpr int kPedacos = 5;
        constexpr float kMeioArco = 0.7f;
        const float alfa = 1.0f - mIdade / kVida;
        const auto em = [&](const int k) {
            const float a = mAngulo + kMeioArco * (2.0f * static_cast<float>(k) / static_cast<float>(kPedacos) - 1.0f);
            return c + Vector2(std::cos(a), std::sin(a)) * (raio + 3.0f);
        };
        for (int k = 0; k < kPedacos; ++k) Grossa(l, em(k), em(k + 1), 4.0f, ComAlfa(kBranco, alfa));
    }

    void ACadaRaspoes::Atualizar(Campo& campo, const float deltaTime) {
        mCarimbo.Andar(deltaTime);
        mConta.Andar(deltaTime);
        if (mConta.Fechou() && Agir(campo, mUltimo)) {
            mConta.Recomecar();
            Agiu();
        }
        Andar(campo, deltaTime);
    }

    void ACadaRaspoes::AoRaspar(Campo& campo, const BossProjectile& /*tiro*/, const R::TiroRente& rente) {
        if (!mConta.Somar()) return;
        mUltimo = rente;
        Contou(campo, rente, mConta.Quantos());
    }
}
