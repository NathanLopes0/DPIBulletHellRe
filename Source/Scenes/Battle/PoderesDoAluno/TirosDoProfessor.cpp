//
// Os tiros do professor, para os poderes que os acompanham (TirosDoProfessor.h).
//

#include "TirosDoProfessor.h"

#include <cmath>

#include "../../../Actors/Teachers/Bosses/BossesProjectiles/BossProjectile.h"
#include "../../../Components/ColliderComponents/CircleColliderComponent.h"
#include "../../../Components/RigidBodyComponent.h"

namespace PoderesDoAluno {

    Vector2 CentroDoTiro(const BossProjectile& tiro) {
        const auto* colisor = tiro.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetCenter() : tiro.GetPosition();
    }

    float RaioDoTiro(const BossProjectile& tiro) {
        const auto* colisor = tiro.GetComponent<CircleColliderComponent>();
        return colisor ? colisor->GetRadius() : 0.0f;
    }

    Vector2 VelocidadeDoTiro(const BossProjectile& tiro) {
        const auto* corpo = tiro.GetComponent<RigidBodyComponent>();
        return corpo ? corpo->GetVelocity() : Vector2(0.0f, 0.0f);
    }

    void Desviar(BossProjectile& tiro, const Vector2 velocidade) {
        tiro.DescartarMotion();
        if (auto* corpo = tiro.GetComponent<RigidBodyComponent>()) corpo->SetVelocity(velocidade);
    }

    Lembrado::Lembrado(const BossProjectile& p, const float agora) : tiro(&p), idade(p.TempoDeVida()), quando(agora) {}

    bool Lembrado::E(const BossProjectile& p, const float agora) const {
        constexpr float kFolga = 0.15f;
        return &p == tiro && std::fabs(p.TempoDeVida() - (idade + agora - quando)) <= kFolga;
    }
}
