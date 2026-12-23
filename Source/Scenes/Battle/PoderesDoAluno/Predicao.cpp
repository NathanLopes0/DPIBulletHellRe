//
// A predicao de desvio (INF 250, o Ricardo) valendo na luta: uma Duvida em cada quatro sai no rumo de
// onde o professor vai estar, e nao de onde ele esta.
//

#include "Campo.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_set>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Actors/Teachers/Boss.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Predicao;

    /// A mira: o tracejado e a cruz no encontro (px).
    constexpr float kTraco = 8.0f;
    constexpr float kVaoDoTraco = 6.0f;
    constexpr float kRaioDaMira = 10.0f;

    Vector2 CentroDe(const Actor& quem) {
        const auto* colisor = quem.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : quem.GetPosition();
    }

    class Predicao final : public Poder {
    public:
        explicit Predicao(Campo& campo) : mCarimbo(campo) {}

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mMira >= 0.0f && (mMira += deltaTime) > kVidaDaMira) mMira = -1.0f;
            const Boss* professor = campo.ProfessorMaisPerto(campo.Centro());
            Medir(professor, deltaTime);
            // As pedidas nao se acumulam: valem as do ultimo pedido.
            if (const int pedidas = campo.Atender(Campo::Pedido::Prever)) mPedidas = pedidas;
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            // As Duvidas novas do aluno: a quarta de cada quatro preve.
            std::unordered_set<std::uint64_t> vivas;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!tiro || tiro->GetState() != ActorState::Active || tiro->Dono() != &campo.aluno) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Murchando()) continue;
                // A quarta de cada quatro, e as que a conexao pediu.
                const bool daVez = Preve(mDuvidas++);
                if (!daVez && mPedidas <= 0) continue;
                if (!daVez) --mPedidas;
                if (!professor) continue;
                auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                if (!corpo) continue;
                const float rapidez = corpo->GetVelocity().Length();
                if (rapidez < 1.0f) continue;
                const Vector2 de = tiro->GetPosition();
                const Vector2 encontro = Encontro(de, CentroDe(*professor), mVelocidade, rapidez);
                Vector2 rumo = encontro - de;
                if (rumo.LengthSq() < 1.0f) continue;
                rumo.Normalize();
                corpo->SetVelocity(rumo * rapidez);
                mDe = de;
                mEncontro = encontro;
                mMira = 0.0f;
                mCarimbo.Bater("previsto", encontro + Vector2(0.0f, kRaioDaMira + 16.0f), campo.Cor());
            }
            for (auto it = mVistas.begin(); it != mVistas.end();) {
                it = vivas.count(*it) ? std::next(it) : mVistas.erase(it);
            }
        }

        void Desenhar(Campo& campo) override {
            if (mMira < 0.0f) return;
            DrawLinhasComponent& l = campo.Linhas();
            const SDL_Color cor = ComAlfa(campo.Cor(), 1.0f - mMira / kVidaDaMira);
            // O tracejado da Duvida ao encontro, e a cruz onde ele vai estar.
            Vector2 d = mEncontro - mDe;
            const float comprimento = d.Length();
            if (comprimento > 1.0f) {
                d = d * (1.0f / comprimento);
                for (float s = 0.0f; s < comprimento - kRaioDaMira; s += kTraco + kVaoDoTraco) {
                    const float z = std::min(comprimento - kRaioDaMira, s + kTraco);
                    l.Acrescentar(mDe + d * s, mDe + d * z, cor);
                }
            }
            Circulo(l, mEncontro, kRaioDaMira, cor, 16);
            for (const Vector2 lado : {Vector2(1.0f, 0.0f), Vector2(0.0f, 1.0f)}) {
                l.Acrescentar(mEncontro + lado * (kRaioDaMira - 4.0f), mEncontro + lado * (kRaioDaMira + 5.0f), cor);
                l.Acrescentar(mEncontro - lado * (kRaioDaMira - 4.0f), mEncontro - lado * (kRaioDaMira + 5.0f), cor);
            }
        }

        /// Enchendo a cada Duvida ate a quarta; acesa enquanto a mira aparece.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            if (mMira >= 0.0f) return {true, 1.0f - mMira / kVidaDaMira};
            return {false, static_cast<float>(mDuvidas % 4) / 3.0f};
        }

        /// Agir agora (a compilacao, S12): a proxima Duvida ja mira no encontro.
        void AgirAgora(Campo& /*campo*/) override {
            while (!Preve(mDuvidas)) ++mDuvidas;
        }

    private:
        Carimbo mCarimbo;
        std::unordered_set<std::uint64_t> mVistas;
        int mDuvidas = 0;
        int mPedidas = 0;
        /// O professor medido, onde estava no quadro passado e a media da velocidade dele (px/s).
        const Boss* mProfessor = nullptr;
        bool mTemUltimo = false;
        Vector2 mUltimo;
        Vector2 mVelocidade;
        /// A ultima predicao: de onde saiu, o encontro e ha quanto tempo (s); negativo apagada.
        Vector2 mDe;
        Vector2 mEncontro;
        float mMira = -1.0f;

        /// A velocidade do professor e a media de kMedia s de passos dele.
        void Medir(const Boss* professor, const float deltaTime) {
            if (professor != mProfessor) {
                mProfessor = professor;
                mTemUltimo = false;
                mVelocidade = Vector2::Zero;
            }
            if (!professor || deltaTime <= 0.0f) return;
            const Vector2 agora = CentroDe(*professor);
            if (mTemUltimo) mVelocidade = Media(mVelocidade, agora - mUltimo, deltaTime);
            mUltimo = agora;
            mTemUltimo = true;
        }
    };
}

    std::unique_ptr<Poder> CriarPredicao(Campo& campo) { return std::make_unique<Predicao>(campo); }
}
