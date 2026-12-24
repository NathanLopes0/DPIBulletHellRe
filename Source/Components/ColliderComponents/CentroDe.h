//
// Onde esta o corpo de um ator.
//

#pragma once

#include "../../Actors/Actor.h"
#include "CircleColliderComponent.h"

/// O centro do corpo de 'quem': o do colisor em circulo; sem colisor, a posicao dele.
[[nodiscard]] inline Vector2 CentroDe(const Actor& quem) {
    const auto* colisor = quem.GetComponent<CircleColliderComponent>();
    return colisor ? colisor->GetCenter() : quem.GetPosition();
}
