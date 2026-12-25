//
// O JOIN (INF 220, o Thiago) valendo na luta: a cada segundo com o foco segurado, os dois tiros mais perto do
// aluno se juntam no meio do caminho entre eles, e o que sai dali e uma Duvida, no professor.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <vector>

#include "TirosDoProfessor.h"
#include "../Battle.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF220.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Join;

    /// Daqui para a frente (a fracao da espera), o tracejado mostra quais dois vao se juntar.
    constexpr float kMostra = 0.5f;
    constexpr float kTraco = 7.0f;
    constexpr float kGrossura = 3.0f;
    /// Os dois, a caminho do meio (px).
    constexpr float kDisco = 6.0f;

    class Join final : public PoderDoFoco {
    public:
        explicit Join(const Campo& campo) : PoderDoFoco(campo) {}

        void Desenhar(Campo& campo) override {
            DrawLinhasComponent& l = campo.Linhas();
            if (Segurando() && mConta.Fracao() >= kMostra) {
                const std::vector<BossProjectile*> dois = campo.TirosEmVolta(kAlcance, 2);
                if (dois.size() == 2) {
                    Tracejado(l, CentroDoTiro(*dois[0]), CentroDoTiro(*dois[1]), kTraco, 0.0f, 2.0f,
                              campo.Cor(static_cast<Uint8>(60.0f + 120.0f * mConta.Fracao())));
                }
            }
            for (const Par& p : mPares) {
                const float u = p.idade / kJunta;
                const Vector2 meio = (p.a + p.b) * 0.5f;
                const Vector2 a = Vector2::Lerp(p.a, meio, u * u), b = Vector2::Lerp(p.b, meio, u * u);
                Grossa(l, a, b, kGrossura, campo.Cor(230));
                Disco(l, a, kDisco, campo.Cor(230));
                Disco(l, b, kDisco, campo.Cor(230));
            }
        }

        /// Puxado por uma conexao, junta os dois mais perto ja, mesmo com o foco solto.
        void AgirAgora(Campo& campo) override { Juntar(campo); }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override { return {false, mConta.Fracao()}; }

    private:
        /// Com menos de dois tiros perto, ele espera, com a barra cheia.
        void NoFoco(Campo& campo, const float segundos) override {
            mConta.Andar(segundos);
            if (mConta.Cheia() && Juntar(campo)) mConta.Esvaziar();
        }

        void Andar(Campo& campo, const float deltaTime) override {
            for (Par& p : mPares) {
                p.idade += deltaTime;
                if (p.idade < kJunta) continue;
                const Vector2 meio = (p.a + p.b) * 0.5f;
                campo.aluno.DispararExtra(meio, campo.RumoAoProfessor(meio));
            }
            mPares.erase(std::remove_if(mPares.begin(), mPares.end(), [](const Par& p) { return p.idade >= kJunta; }), mPares.end());
        }

        bool Juntar(Campo& campo) {
            const std::vector<BossProjectile*> dois = campo.TirosEmVolta(kAlcance, 2);
            if (dois.size() < 2) return false;
            const Par par{CentroDoTiro(*dois[0]), CentroDoTiro(*dois[1]), 0.0f};
            for (BossProjectile* p : dois) p->Kill();
            mPares.push_back(par);
            CarimbarEm(campo, "JOIN", (par.a + par.b) * 0.5f + Vector2(0.0f, -18.0f));
            campo.Tocar("toque.wav", 35);
            Agiu();
            return true;
        }

        Aprendizados::Foco::Conta mConta{kEntre};
        /// Os que estao se juntando: de onde veio cada um, e ha quanto tempo (s).
        struct Par {
            Vector2 a;
            Vector2 b;
            float idade = 0.0f;
        };
        std::vector<Par> mPares;
    };
}

    std::unique_ptr<Poder> CriarJoin(Campo& campo) { return std::make_unique<Join>(campo); }
}
