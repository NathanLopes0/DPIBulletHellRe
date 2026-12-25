//
// Created by nslop on 23/07/2024.
//

#ifndef DPIBULLETHELLRE_CIRCLECOLLIDERCOMPONENT_H
#define DPIBULLETHELLRE_CIRCLECOLLIDERCOMPONENT_H

#include "ColliderComponent.h"
#include "../Component.h"
#include "../../Motor/Math.h"

class CircleColliderComponent : public ColliderComponent {

public:
    CircleColliderComponent(Actor* owner, float radius, int updateOrder = 10);

    [[nodiscard]] float GetRadius() const;
    /// Outro raio, na escala 1: a hitbox que encolhe no foco (a palavra vazia, do semestre).
    void DefinirRaio(const float raio) { mRadius = raio; }

    [[nodiscard]] const Vector2& GetCenter() const;
    [[nodiscard]] bool Intersect(const CircleColliderComponent& b) const;

private:
    float mRadius;
};

#endif // DPIBULLETHELLRE_CIRCLECOLLIDERCOMPONENT_H.
