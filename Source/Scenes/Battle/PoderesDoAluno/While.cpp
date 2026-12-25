//
// O while (INF 110, o Andre) valendo na luta: enquanto o aluno segura o foco, o laco roda, e a cada volta uma
// Duvida entra nele e gira em volta do aluno. Cada uma barra um tiro. Ao soltar, break: elas vao no professor.
//

#include "FocoEmCampo.h"

#include <algorithm>
#include <cstdint>
#include <vector>

#include "TirosDoProfessor.h"
#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF110.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::While;

    /// O laco, tracejado em volta do aluno: a seta de quem volta ao comeco.
    constexpr int kTracos = 16;
    constexpr float kPontaDaSeta = 9.0f;

    class While final : public PoderDoFoco {
    public:
        explicit While(const Campo& campo) : PoderDoFoco(campo) {}

        /// As do laco barram os tiros que encostam nelas.
        void AntesDasColisoes(Campo& campo) override {
            if (mLaco.empty()) return;
            const std::vector<BossProjectile*> tiros = campo.TirosSoltos();
            for (PlayerProjectile* duvida : DoLaco(campo)) {
                const Vector2 onde = duvida->GetPosition();
                const auto tiro = std::find_if(tiros.begin(), tiros.end(), [&](const BossProjectile* p) {
                    // O da classe do aluno passa por ele, e nao gasta uma Duvida.
                    if (p->Classe() >= 0 && p->Classe() == campo.aluno.Classe()) return false;
                    return p->GetState() == ActorState::Active && Encosta(onde, CentroDoTiro(*p), RaioDoTiro(*p));
                });
                if (tiro == tiros.end()) continue;
                campo.batalha.Faiscar(CentroDoTiro(**tiro), Hud::Faisca::Dissolvido);
                (*tiro)->Kill();
                Largar(campo, duvida->Id());
                duvida->Gastar();
                campo.Tocar("toque.wav", 35);
                Agiu();
            }
        }

        void Desenhar(Campo& campo) override {
            if (!Segurando() && mLaco.empty()) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            // Uma volta tracejada, que roda com o laco e acaba numa seta.
            const float giro = Math::TwoPi * mRodando / kVolta;
            const auto noLaco = [&](const float volta) {
                return c + Vector2(Math::Cos(giro + Math::TwoPi * volta), Math::Sin(giro + Math::TwoPi * volta)) * kRaio;
            };
            for (int k = 0; k + 1 < kTracos; ++k) {
                const float de = static_cast<float>(k) / static_cast<float>(kTracos);
                l.Acrescentar(noLaco(de), noLaco(de + 0.55f / static_cast<float>(kTracos)), campo.Cor(130));
            }
            const float fim = static_cast<float>(kTracos - 1) / static_cast<float>(kTracos);
            const Vector2 rumo(-Math::Sin(giro + Math::TwoPi * fim), Math::Cos(giro + Math::TwoPi * fim));
            PontaDeSeta(l, noLaco(fim), rumo, kPontaDaSeta, campo.Cor(200));
        }

        /// Encher (as conexoes): o laco inteiro de uma vez, mesmo com o foco solto. Ele roda ate a proxima vez
        /// que o aluno soltar o foco.
        void Encher(Campo& campo, const float fracao) override {
            const int entram = std::max(1, static_cast<int>(fracao * static_cast<float>(kMaximo) + 0.5f));
            for (int k = 0; k < entram; ++k) Entrar(campo);
        }

        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            const float chega = Cabe() ? mConta.Fracao() : 0.0f;
            return {false, std::min(1.0f, (static_cast<float>(mLaco.size()) + chega) / static_cast<float>(kMaximo))};
        }

    private:
        void NoFoco(Campo& campo, const float segundos) override {
            if (!Cabe()) return;
            mConta.Andar(segundos);
            if (!mConta.Cheia()) return;
            mConta.Esvaziar();
            Entrar(campo);
        }

        /// break: as que sobraram vao no professor.
        void AoSoltar(Campo& campo) override {
            mConta.Esvaziar();
            const std::vector<PlayerProjectile*> duvidas = DoLaco(campo);
            if (duvidas.empty()) return;
            for (PlayerProjectile* duvida : duvidas) {
                if (auto* corpo = duvida->GetComponent<RigidBodyComponent>()) {
                    corpo->SetVelocity(campo.RumoAoProfessor(duvida->GetPosition()) * PlayerProjectile::kVelocidade);
                }
                Largar(campo, duvida->Id());
            }
            Carimbar(campo, "break;");
            campo.Tocar("toque.wav", 40);
            Agiu();
        }

        void Andar(Campo& campo, const float deltaTime) override {
            mRodando += deltaTime;
            const std::vector<PlayerProjectile*> duvidas = DoLaco(campo);
            // As que sumiram sozinhas - gastas num tiro ou numa parede - saem da conta.
            for (std::size_t k = 0; k < mLaco.size();) {
                const bool viva = std::any_of(duvidas.begin(), duvidas.end(), [&](const PlayerProjectile* d) { return d->Id() == mLaco[k]; });
                if (viva) ++k;
                else Largar(campo, mLaco[k]);
            }
            const Vector2 c = campo.Centro();
            const int n = static_cast<int>(duvidas.size());
            for (int k = 0; k < n; ++k) duvidas[static_cast<std::size_t>(k)]->SetPosition(c + Lugar(k, n, mRodando));
        }

        [[nodiscard]] bool Cabe() const { return static_cast<int>(mLaco.size()) < kMaximo; }

        /// Mais uma Duvida no laco.
        void Entrar(Campo& campo) {
            if (!Cabe()) return;
            PlayerProjectile* duvida = campo.aluno.DispararExtra(campo.Centro(), Vector2(0.0f, -1.0f));
            if (!duvida) return;
            if (auto* corpo = duvida->GetComponent<RigidBodyComponent>()) corpo->SetVelocity(Vector2::Zero);
            campo.Prender(duvida->Id());
            mLaco.push_back(duvida->Id());
        }

        /// 'id' por valor: quem chama as vezes passa uma da propria lista.
        void Largar(Campo& campo, const std::uint64_t id) {
            campo.Soltar(id);
            mLaco.erase(std::remove(mLaco.begin(), mLaco.end(), id), mLaco.end());
        }

        /// As do laco que ainda estao no ar, na ordem em que entraram.
        [[nodiscard]] std::vector<PlayerProjectile*> DoLaco(const Campo& campo) const {
            std::vector<PlayerProjectile*> vivas;
            const ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return vivas;
            for (const std::uint64_t id : mLaco) {
                for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                    if (tiro && tiro->Id() == id && campo.MinhaNoAr(tiro.get()) && !tiro->Murchando()) vivas.push_back(tiro.get());
                }
            }
            return vivas;
        }

        Aprendizados::Foco::Conta mConta{kVolta};
        /// As Duvidas que giram, pelo Id.
        std::vector<std::uint64_t> mLaco;
        float mRodando = 0.0f;
    };
}

    std::unique_ptr<Poder> CriarWhile(Campo& campo) { return std::make_unique<While>(campo); }
}
