//
// O pipeline (INF 250, o Ricardo) valendo na luta: cada Duvida enche um dos cinco estagios - IF, ID,
// EX, MEM e WB. Cheio, sai uma Duvida a mais a cada duas; sem atirar, uma bolha esvazia um estagio, e
// levar tiro e um hazard: flush.
//

#include "Campo.h"

#include <algorithm>
#include <cstdint>
#include <deque>
#include <unordered_set>

#include "../Battle.h"
#include "../ProjectileManager.h"
#include "../../../Actors/Player/Player.h"
#include "../../../Actors/Player/PlayerProjectile.h"
#include "../../../Components/DrawComponents/DrawLinhasComponent.h"
#include "../../../Components/DrawComponents/DrawTextComponent.h"
#include "../../../Components/RigidBodyComponent.h"
#include "../../../Curso/Aprendizados/Poderes/INF250.h"

namespace PoderesDoAluno {
namespace {

    using namespace Aprendizados::Pipeline;

    /// Os estagios, numa coluna do lado direito do aluno (o SELECT fica do esquerdo): o lado de cada
    /// um, o vao entre eles e a largura do nome do estagio, por fora deles (px).
    constexpr float kCasa = 11.0f;
    constexpr float kVao = 3.0f;
    constexpr float kAltura = static_cast<float>(kEstagios) * kCasa + static_cast<float>(kEstagios - 1) * kVao;
    constexpr float kNome = 40.0f;
    /// A luz de quem esta cheio e a do flush (px).
    constexpr float kLuz = 46.0f;
    /// A Duvida a mais sai logo atras da que a puxou (s), ao lado dela.
    constexpr float kAtraso = 0.06f;
    /// O flush apaga os estagios neste tempo (s).
    constexpr float kVidaDoFlush = 0.4f;

    class Pipeline final : public Poder {
    public:
        explicit Pipeline(Campo& campo)
            : mCarimbo(campo), mRotulo(campo.Texto(17, 60)),
              mLugar(campo.Reservar(Campo::Lado::ADireita, kCasa + kNome, kAltura, Campo::Vez::Sempre)) {
            mRotulo->SetColor(ParaVector3(campo.Cor()));
        }

        void Atualizar(Campo& campo, const float deltaTime) override {
            mCarimbo.Andar(deltaTime);
            if (mFlush >= 0.0f && (mFlush += deltaTime) > kVidaDoFlush) mFlush = -1.0f;
            ProjectileManager* gerente = campo.batalha.GerenteDeProjeteis();
            if (!gerente) return;
            const float t = Agora();
            // As Duvidas novas do aluno (as dele e as dos outros poderes; as que este solta nao contam).
            std::unordered_set<std::uint64_t> vivas;
            bool nova = false;
            for (const auto& tiro : gerente->GetPlayerProjectiles()) {
                if (!campo.MinhaNoAr(tiro.get())) continue;
                vivas.insert(tiro->Id());
                if (!mVistas.insert(tiro->Id()).second || tiro->Murchando()) continue;
                nova = true;
                if (!Duvida(mEstado)) continue;
                // Cheio: a cada kCadaQuantas, uma a mais, no rumo da que a puxou.
                Vector2 rumo(0.0f, -1.0f);
                if (const auto* corpo = tiro->GetComponent<RigidBodyComponent>();
                    corpo && corpo->GetVelocity().LengthSq() > 1.0f) {
                    rumo = corpo->GetVelocity();
                    rumo.Normalize();
                }
                mPendentes.push_back({t + kAtraso, rumo});
            }
            SoAsVivas(mVistas, vivas);
            // A bolha: sem Duvida por kBolha, um estagio esvazia.
            if (!nova) SemDuvida(mEstado, deltaTime);
            while (!mPendentes.empty() && mPendentes.front().quando <= t) {
                const Vector2 rumo = mPendentes.front().rumo;
                mPendentes.pop_front();
                const Vector2 lado(-rumo.y, rumo.x);
                const Vector2 onde = campo.aluno.GetPosition() + lado * Player::kAfastamentoDoReforco;
                if (PlayerProjectile* extra = campo.aluno.DispararExtra(onde, rumo)) mVistas.insert(extra->Id());
            }
        }

        /// Levar tiro e um hazard: o pipeline esvazia todo.
        void AoSerAcertado(Campo& campo) override {
            mPendentes.clear();
            if (!Hazard(mEstado)) return;
            mFlush = 0.0f;
            mCarimbo.Bater("flush", campo.LugarDoCarimbo(), kBranco);
        }

        void Desenhar(Campo& campo) override {
            const std::optional<Vector2> lugar = campo.Onde(mLugar);
            mRotulo->SetIsVisible(lugar && mEstado.estagios > 0);
            if (!lugar) return;
            DrawLinhasComponent& l = campo.Linhas();
            const Vector2 c = campo.Centro();
            // Os cinco, de baixo (IF) para cima (WB); cheio, todos em branco; no flush, os que havia
            // apagando.
            const float x = lugar->x;
            const bool cheio = mEstado.estagios >= kEstagios;
            const Vector2 meio(x + kCasa / 2.0f, c.y);
            if (cheio) l.Clarear(meio, kLuz, campo.Cor(120));
            if (mFlush >= 0.0f) Clarao(l, meio, kLuz, mFlush / kVidaDoFlush, kBranco);
            for (int k = 0; k < kEstagios; ++k) {
                const float y = c.y + kAltura / 2.0f - kCasa - static_cast<float>(k) * (kCasa + kVao);
                const bool aceso = k < mEstado.estagios;
                SDL_Color cor = aceso ? (cheio ? kBranco : campo.Cor(230)) : campo.Cor(90);
                if (mFlush >= 0.0f) cor = ComAlfa(kBranco, 1.0f - mFlush / kVidaDoFlush);
                Retangulo(l, Vector2(x, y), Vector2(x + kCasa, y + kCasa), cor);
                if (aceso) l.Preencher(Vector2(x, y), Vector2(x + kCasa, y + kCasa), ComAlfa(cor, 0.7f));
            }
            // O nome do ultimo estagio cheio, ao lado dele.
            if (mEstado.estagios == 0) return;
            const float y = c.y + kAltura / 2.0f - kCasa / 2.0f - static_cast<float>(mEstado.estagios - 1) * (kCasa + kVao);
            mRotulo->SetText(Estagio(mEstado.estagios - 1));
            mRotulo->SetColor(ParaVector3(cheio ? kBranco : campo.Cor()));
            mRotulo->GetOwner()->SetPosition(Vector2(x + kCasa + 19.0f, y));
        }

        /// Os estagios cheios; cheio, aceso.
        [[nodiscard]] Aprendizados::Recarga Recarga(const Campo& /*campo*/) const override {
            return {mEstado.estagios >= kEstagios, static_cast<float>(mEstado.estagios) / static_cast<float>(kEstagios)};
        }

        /// Agir agora (a compilacao, S12): os cinco estagios ja cheios.
        void AgirAgora(Campo& /*campo*/) override {
            mEstado.estagios = Aprendizados::Pipeline::kEstagios;
            mEstado.semDuvida = 0.0f;
        }

    private:
        Carimbo mCarimbo;
        DrawTextComponent* mRotulo = nullptr;
        Campo::Reserva mLugar;
        /// As Duvidas do aluno ja vistas (e as que este pipeline soltou).
        std::unordered_set<std::uint64_t> mVistas;
        /// Os estagios, a conta das que puxam e a bolha (Aprendizados::Pipeline::Estado).
        Estado mEstado;
        float mFlush = -1.0f;
        struct Pendente {
            float quando = 0.0f;
            Vector2 rumo;
        };
        std::deque<Pendente> mPendentes;
    };
}

    std::unique_ptr<Poder> CriarPipeline(Campo& campo) { return std::make_unique<Pipeline>(campo); }
}
