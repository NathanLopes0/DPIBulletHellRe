//
// Os tiros do professor, para os poderes que os acompanham de um quadro para o outro.
//

#pragma once

#include "../../../Motor/Math.h"

class BossProjectile;

namespace PoderesDoAluno {

    /// O centro do tiro, o do colisor; o raio dele; e a velocidade (px/s).
    Vector2 CentroDoTiro(const BossProjectile& tiro);
    float RaioDoTiro(const BossProjectile& tiro);
    Vector2 VelocidadeDoTiro(const BossProjectile& tiro);
    /// Dali em diante o tiro segue reto, a 'velocidade', sem o caminho que o professor lhe deu.
    void Desviar(BossProjectile& tiro, Vector2 velocidade);

    /// Um tiro do professor de que um poder se lembra. O ponteiro so serve de chave (o pool o recicla) e nunca
    /// e seguido: e o mesmo tiro se a idade dele andou o que andou o relogio da luta.
    struct Lembrado {
        Lembrado() = default;
        Lembrado(const BossProjectile& p, float agora);
        [[nodiscard]] bool E(const BossProjectile& p, float agora) const;

        const BossProjectile* tiro = nullptr;
        float idade = 0.0f;    ///< a do tiro (s) quando o poder o viu
        float quando = 0.0f;   ///< o relogio da luta (s) naquela hora
    };
}
