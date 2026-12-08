//
// Created by nslop on 23/07/2024.
//

#include "CircleColliderComponent.h"
#include "../../Actors/Actor.h"

CircleColliderComponent::CircleColliderComponent(class Actor *owner, float radius, int updateOrder)
        : ColliderComponent(owner, updateOrder),
        mRadius(radius) {

}

const Vector2& CircleColliderComponent::GetCenter() const {
    if (!mEspelho) return mOwner->GetPosition();
    const Vector2& dono = mOwner->GetPosition();
    mCentro = Vector2(2.0f * *mEspelho - dono.x, dono.y);
    return mCentro;
}

float CircleColliderComponent::GetRadius() const {
    return mOwner->GetScale() * mRadius;
}

bool CircleColliderComponent::Intersect(const CircleColliderComponent &b) const {

    // Checa os dois colisores.
    if (!mIsEnabled || !b.mIsEnabled) return false;

    Vector2 diff = GetCenter() - b.GetCenter();
    float distSq = diff.LengthSq();

    float radiiSq = GetRadius() + b.GetRadius();
    radiiSq *= radiiSq;

    return distSq <= radiiSq;
}