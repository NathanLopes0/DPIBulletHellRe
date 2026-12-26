//
// Created by nslop on 15/10/2025.
//

#ifndef DPIBULLETHELLRE_PROJECTILEMANAGER_H
#define DPIBULLETHELLRE_PROJECTILEMANAGER_H

#include <algorithm>
#include <vector>
#include <memory>
#include "../../Motor/Math.h"

class Actor;
class Scene;
class PlayerProjectile;
class BossProjectile;
class Player;

class ProjectileManager {

public:
    explicit ProjectileManager(Scene* owner);
    ~ProjectileManager();

    // ---- Ciclo de Vida ----
    void Update(float deltaTime);

    // ---- Receber Projéteis criados por Bosses e Players ----
    void AddPlayerProjectile(std::unique_ptr<PlayerProjectile> projectile);

    // ---- Função de conveniência (receber vários projectiles de uma vez só) ----
    void AddBossProjectiles(std::vector<std::unique_ptr<BossProjectile>> projectiles);

    // Acesso para usar para colisão.
    [[nodiscard]] const std::vector<std::unique_ptr<PlayerProjectile>>& GetPlayerProjectiles() const { return mPlayerProjectiles; }
    [[nodiscard]] const std::vector<std::unique_ptr<BossProjectile>>& GetBossProjectiles() const { return mBossProjectiles; }

    void ClearBossProjectiles() const;

    /// Os tiros do professor andam, neste quadro, so 'fator' (0 a 1) do que andariam: o overclock do semestre.
    /// O pedido vale um quadro, e dois nao somam - fica o mais lento. O que o professor poe no lugar a cada
    /// quadro, num posto ou no cenario, nao muda.
    void Frear(const float fator) { mFreio = std::min(mFreio, fator); }
    /// O mesmo, so para os tiros a ate 'raio' px de 'centro' (o code freeze do semestre).
    void FrearEmVolta(const Vector2 centro, const float raio, const float fator) { mAreas.push_back({centro, raio, fator}); }
    /// Quanto do passo o tiro do professor que esta em 'onde' andou no ultimo quadro (1, inteiro): o freio do
    /// campo todo, ou o da area em que ele esta, se for mais lento. A velocidade que o corpo dele guarda nao muda
    /// com o freio: quem preve onde ele vai estar (o piloto) desconta por aqui.
    [[nodiscard]] float FreadoEm(Vector2 onde) const;

    /// Tira de cena os projeteis de um corpo que vai ser destruido. Existe por causa de um crash, e
    /// o crash vale contado.
    void DescartarProjeteisDe(const Actor* dono) const;

    // Executa uma passada de limpeza fora do Update().
    void Cleanup();

private:
    void CleanupProjectiles(); // para remover projéteis mortos

    Scene* mOwnerScene{};

    // ---- O Manager vira dono de todos os projéteis na tela (os Actors passam propriedade pra ele) ----
    std::vector<std::unique_ptr<PlayerProjectile>> mPlayerProjectiles;
    std::vector<std::unique_ptr<BossProjectile>> mBossProjectiles;

    /// O freio pedido neste quadro (Frear), e o que valeu no ultimo; 1, nenhum.
    float mFreio = 1.0f;
    float mFreado = 1.0f;
    /// O mesmo, das areas (FrearEmVolta).
    struct AreaLenta {
        Vector2 centro;
        float raio = 0.0f;
        float fator = 1.0f;
    };
    std::vector<AreaLenta> mAreas;
    std::vector<AreaLenta> mAreasFreadas;

};

#endif // DPIBULLETHELLRE_PROJECTILEMANAGER_H.