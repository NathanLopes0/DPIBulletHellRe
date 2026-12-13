//
// A compilacao (o combo de tiro, S12) valendo na luta: a cada 10 s os poderes de tiro agem juntos
// (Poder::AgirAgora), e sai a Duvida compilada - tantas Duvidas juntas quantos poderes de tiro o
// caderno tem, uma em cima da outra, num anel so: grandes, lentas e mirando onde o professor vai estar.
// Os poderes que contam Duvidas veem cada uma delas, e cada um leva a sua parte: a consulta do SELECT,
// a busca da arvore, a mira da predicao. No caminho, o -O2 elimina o codigo morto: o tiro solto do
// professor que ela toca cai.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <optional>
#include <vector>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Combos.h"
#include "../../../Curso/Aprendizados/Poderes/CombosEmCampo.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"
#include "../../../Interface/Hud.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Compilacao;

    /// O anel da Duvida compilada (px): o tamanho dela.
    constexpr float kRaioDoAnel = PlayerProjectile::kRaioDoTiro * kEscala;
    /// A que ainda anda junto: nao mais rapida que isto vezes kRapidez (a arvore e a predicao a
    /// aceleram quando a levam).
    constexpr float kAindaJunta = 1.2f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Compilacao final : public Poder {
    public:
        Compilacao(Campo& campo, const int vale) : mCarimbo(campo), mVale(vale), mRotulo(campo.Texto(12, 80)) {
            mRotulo->SetText("a.out");
            mRotulo->SetColor(ParaVector3(kBranco));
        }

        void Reger(Campo& /*campo*/, const std::vector<Poder*>& classe) override { mClasse = classe; }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            Medir(campo.ProfessorMaisPerto(campo.Centro()), deltaTime);
            Eliminar(campo);
            const int vezes = kRitmo.Vezes(Agora());
            if (vezes <= mVezes) return;
            mVezes = vezes;
            Compilar(campo);
        }

        void Desenhar(Campo& campo) override {
            // O anel em volta da Duvida compilada, com o nome do executavel embaixo.
            const std::vector<PlayerProjectile*> juntas = Juntas(campo);
            mRotulo->SetIsVisible(!juntas.empty());
            if (juntas.empty()) return;
            const Vector2 onde = juntas.front()->GetPosition();
            DrawLinhasComponent& l = campo.Linhas();
            Circulo(l, onde, kRaioDoAnel, Campo::Cor(230), 20);
            Circulo(l, onde, kRaioDoAnel + 4.0f, Campo::Cor(110), 20);
            mRotulo->GetOwner()->SetPosition(onde + Vector2(0.0f, kRaioDoAnel + 12.0f));
        }

        /// Enchendo ate a proxima compilacao; acesa enquanto ela sai.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return kRitmo.EmT(Agora());
        }

        [[nodiscard]] const Aprendizados::Ritmo* SeuRitmo() const override { return &kRitmo; }

    private:
        Carimbo mCarimbo;
        int mVale = Aprendizados::Combos::kParaCombo;
        DrawTextComponent* mRotulo = nullptr;
        std::vector<Poder*> mClasse;
        int mVezes = 0;
        /// As Duvidas da compilada (PlayerProjectile::Id).
        std::vector<std::uint64_t> mDuvidas;
        /// O professor medido, onde estava no quadro passado e a media da velocidade dele (px/s), como
        /// a predicao mede (Aprendizados::Predicao::Media).
        const Boss* mProfessor = nullptr;
        bool mTemUltimo = false;
        Vector2 mUltimo;
        Vector2 mVelocidade;

        void Medir(const Boss* professor, const float deltaTime) {
            if (professor != mProfessor) {
                mProfessor = professor;
                mTemUltimo = false;
                mVelocidade = Vector2::Zero;
            }
            if (!professor || deltaTime <= 0.0f) return;
            const Vector2 agora = CentroDe(*professor);
            if (mTemUltimo) mVelocidade = Aprendizados::Predicao::Media(mVelocidade, agora - mUltimo, deltaTime);
            mUltimo = agora;
            mTemUltimo = true;
        }

        void Compilar(Campo& campo) {
            // Os poderes de tiro agem juntos...
            for (Poder* p : mClasse) p->AgirAgora(campo);
            // ...e sai a Duvida compilada, do aluno, rumo a onde o professor mais perto vai estar: grande,
            // lenta, e tantas juntas.
            const Vector2 de = campo.Centro();
            const Boss* alvo = campo.ProfessorMaisPerto(de);
            Vector2 rumo = alvo ? Aprendizados::Predicao::Encontro(de, CentroDe(*alvo), mVelocidade, kRapidez) - de
                                : Vector2(0.0f, -1.0f);
            if (rumo.LengthSq() < 1.0f) rumo = Vector2(0.0f, -1.0f);
            rumo.Normalize();
            mDuvidas.clear();
            for (int k = 0; k < mVale; ++k) {
                PlayerProjectile* duvida = campo.aluno.DispararExtra(de, rumo);
                if (!duvida) break;
                duvida->SetScale(duvida->GetScale() * kEscala);
                if (auto* corpo = duvida->GetComponent<RigidBodyComponent>()) corpo->SetVelocity(rumo * kRapidez);
                mDuvidas.push_back(duvida->Id());
            }
            mCarimbo.Bater("gcc -O2", de + Vector2(0.0f, -56.0f), Campo::Cor());
            campo.Tocar("toque.wav", 60);
        }

        /// O -O2 elimina o codigo morto: o tiro solto do professor que a Duvida compilada toca cai.
        void Eliminar(Campo& campo) {
            const std::vector<PlayerProjectile*> juntas = Juntas(campo);
            if (juntas.empty()) return;
            for (BossProjectile* p : campo.TirosSoltos()) {
                const auto* colisor = p->GetComponent<CircleColliderComponent>();
                const Vector2 onde = colisor ? colisor->GetCenter() : p->GetPosition();
                const float raio = colisor ? colisor->GetRadius() : 0.0f;
                if (!juntas.front()->AlcancaCirculo(onde, raio)) continue;
                p->Kill();
                campo.batalha.Faiscar(onde, Hud::Faisca::Derrubada);
            }
        }

        /// As Duvidas da compilada ainda vivas e juntas (lentas), a primeira na frente. As que se foram
        /// saem da lista.
        std::vector<PlayerProjectile*> Juntas(Campo& campo) {
            std::vector<PlayerProjectile*> juntas;
            if (mDuvidas.empty()) return juntas;
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return juntas;
            std::vector<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Murchando()) continue;
                if (std::find(mDuvidas.begin(), mDuvidas.end(), tiro->Id()) == mDuvidas.end()) continue;
                vivas.push_back(tiro->Id());
                const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                const float rapidez = corpo ? corpo->GetVelocity().Length() : 0.0f;
                if (rapidez <= kRapidez * kAindaJunta) juntas.push_back(tiro.get());
            }
            mDuvidas = std::move(vivas);
            return juntas;
        }
    };
}

    std::unique_ptr<Poder> CriarCompilacao(Campo& campo, const Aprendizados::Caderno& caderno) {
        return std::make_unique<Compilacao>(campo, Aprendizados::Compilacao::Vale(caderno));
    }
}
