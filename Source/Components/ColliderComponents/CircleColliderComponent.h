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

    [[nodiscard]] const Vector2& GetCenter() const;
    [[nodiscard]] bool Intersect(const CircleColliderComponent& b) const;

    /// O centro do circulo fica a 'deslocamento' do dono, e nao em cima dele: a hitbox que descola do
    /// desenho (o lancamento do Lucas Ferreira). Zero, o de sempre.
    void DefinirDeslocamento(const Vector2& deslocamento) { mDeslocamento = deslocamento; }
    [[nodiscard]] const Vector2& Deslocamento() const { return mDeslocamento; }

private:
    float mRadius;
    Vector2 mDeslocamento = Vector2::Zero;
    mutable Vector2 mCentro = Vector2::Zero;
};

#endif // DPIBULLETHELLRE_CIRCLECOLLIDERCOMPONENT_H.
