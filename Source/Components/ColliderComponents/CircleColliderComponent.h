//
// Created by nslop on 23/07/2024.
//

#ifndef DPIBULLETHELLRE_CIRCLECOLLIDERCOMPONENT_H
#define DPIBULLETHELLRE_CIRCLECOLLIDERCOMPONENT_H

#include "ColliderComponent.h"
#include "../Component.h"
#include "../../Motor/Math.h"

#include <optional>

class CircleColliderComponent : public ColliderComponent {

public:
    CircleColliderComponent(Actor* owner, float radius, int updateOrder = 10);

    [[nodiscard]] float GetRadius() const;

    [[nodiscard]] const Vector2& GetCenter() const;
    [[nodiscard]] bool Intersect(const CircleColliderComponent& b) const;

    /// O centro do circulo fica no espelho do dono, do outro lado da linha x = 'meio': a hitbox que
    /// foi para o gemeo (o Ctrl+D da prova final do Lucas Ferreira, Player::DefinirGemeo). Sem
    /// 'meio', o de sempre: em cima do dono.
    void DefinirEspelho(const std::optional<float> meio) { mEspelho = meio; }
    [[nodiscard]] std::optional<float> Espelho() const { return mEspelho; }

private:
    float mRadius;
    std::optional<float> mEspelho;
    mutable Vector2 mCentro = Vector2::Zero;
};

#endif // DPIBULLETHELLRE_CIRCLECOLLIDERCOMPONENT_H.
