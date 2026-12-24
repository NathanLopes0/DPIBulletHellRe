//
// O off-by-one (o combo de raspao, S12) valendo na luta: a conta dos poderes de raspao comeca em 1, a faixa do
// raspao fica mais larga, e cada raspao solta uma Duvida a mais no professor.
//

#include "Campo.h"

#include <vector>

#include "../../../Actors/Player/Player.h"
#include "../../../Curso/Aprendizados/Conexoes.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"
#include "../../../Regras/Raspao.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::OffByOne;

    /// O carimbo so aparece de novo depois deste tempo (s).
    constexpr float kEntreCarimbos = 2.0f;

    class OffByOne final : public Poder {
    public:
        explicit OffByOne(Campo& campo) : mCarimbo(campo), mCota(kMaximo, kJanela) {}

        void Reger(Campo& campo, const std::vector<Poder*>& classe) override {
            for (Poder* p : classe) p->ComecarDeUm();
            campo.aluno.DefinirAlcanceDoRaspao(Raspao::kAlcance * kMaisLarga);
        }

        void AoRaspar(Campo& /*campo*/, const BossProjectile& /*tiro*/, const Aprendizados::Raspoes::TiroRente& /*rente*/) override {
            ++mRaspoes;
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            mDesdeOCarimbo += deltaTime;
            for (; mRaspoes > 0; --mRaspoes) {
                if (!mCota.Gastar(campo.Relogio())) continue;
                campo.aluno.DispararExtra(campo.Centro(), campo.RumoAoProfessor(campo.Centro()));
                Agiu();
                if (mDesdeOCarimbo < kEntreCarimbos) continue;
                mDesdeOCarimbo = 0.0f;
                mCarimbo.Bater("i <= n", campo.LugarDoCarimbo(), campo.Cor());
            }
        }

        /// A faixa mais larga e o que se ve dele (FaixaDoRaspao).
        void Desenhar(Campo& /*campo*/) override {}

        /// Quantas Duvidas ainda cabem na janela.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& campo) const override {
            return {false, static_cast<float>(mCota.Restam(campo.Relogio())) / static_cast<float>(kMaximo)};
        }

    private:
        Carimbo mCarimbo;
        Aprendizados::Conexoes::Cota mCota;
        /// Os raspoes deste quadro, que ainda nao viraram Duvida.
        int mRaspoes = 0;
        float mDesdeOCarimbo = kEntreCarimbos;
    };
}

    std::unique_ptr<Poder> CriarOffByOne(Campo& campo) { return std::make_unique<OffByOne>(campo); }
}
