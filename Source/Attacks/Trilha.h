//
// Por onde alguem passou: o caminho que as copias refazem e que o rabo da cobra segue.
//

#pragma once

#include <deque>
#include <vector>

#include "../Motor/Math.h"

/// Os passos de quem joga, do mais velho ao mais novo. Na Fase Final as copias coladas por cima refazem o caminho com
/// atraso (Em); na prova da cobra, os pedacos do rabo ficam a distancias iguais atras dele (Atras).
class Trilha {
public:
    /// Quem anda esta em 'onde' no instante 'quando'. Parado, nada entra: a trilha guarda por onde ele passou.
    void Pisar(Vector2 onde, float quando);
    /// Onde ele estava em 'quando'; antes do primeiro passo guardado, o primeiro.
    [[nodiscard]] Vector2 Em(float quando) const;
    /// 'quantos' pontos do caminho, o primeiro a 'passo' px atras dele, e cada um a 'passo' px do anterior, contados pelo
    /// proprio caminho. Menos, se ele ainda nao andou tanto.
    [[nodiscard]] std::vector<Vector2> Atras(int quantos, float passo) const;
    [[nodiscard]] bool Vazia() const { return mPassos.empty(); }
    void Limpar() { mPassos.clear(); }

    /// O que se guarda: os ultimos kSegundos, e nunca menos de kCaminho px.
    static constexpr float kSegundos = 4.0f;
    static constexpr float kCaminho = 520.0f;

private:
    struct Passo {
        Vector2 onde;
        float quando = 0.0f;
        float andou = 0.0f;   ///< o caminho inteiro ate aqui (px)
    };
    std::deque<Passo> mPassos;
};
