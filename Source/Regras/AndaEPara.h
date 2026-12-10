//
// O professor que anda e para: o passo de quem e conduzido pela prova.
//

#pragma once

#include <cmath>
#include <optional>

#include "../Motor/Math.h"

/// A prova diz para onde o professor quer ir a cada quadro, e o pedido muda o tempo todo. Ir atras
/// de cada pedido faz um professor que nunca para - e o aluno nunca tem a vez de acerta-lo. Aqui
/// ele vai ate um lugar, fica la parado pelo menos 'parado' segundos, e so entao vai ao pedido de
/// agora (se ele ficou longe o bastante: um passo curto nao vale a viagem). Cada trecho tem no
/// maximo kPassoMaximo: um pedido longe e uma caminhada de varios trechos, com uma parada entre um e
/// outro. No caminho ele nao muda de ideia.
namespace AndaEPara {

    /// Menos que isso do destino e ja chegou (o Conduzido poe o professor em cima do alvo).
    constexpr float kChegou = 2.0f;
    /// Um pedido mais perto que isso do lugar dele nao o tira do lugar.
    constexpr float kPassoMinimo = 40.0f;
    /// O trecho mais longo de uma vez so.
    constexpr float kPassoMaximo = 280.0f;

    struct Passo {
        std::optional<Vector2> destino;
        float chegouEm = -1.0f;   ///< quando chegou ao destino; -1 enquanto anda
    };

    /// Para onde o professor vai agora. 'aqui' e onde ele esta; 'pedido', para onde a prova quer
    /// que ele va; 't', o relogio da fase. Sem pedido, ele fica onde esta (e o passo recomeca).
    inline std::optional<Vector2> Atualizar(Passo& p, const Vector2& aqui, const std::optional<Vector2>& pedido,
                                            const float t, const float parado) {
        if (!pedido) {
            p = Passo{};
            return std::nullopt;
        }
        // Um trecho de 'de' rumo ao pedido: a caminhada em trechos iguais de no maximo kPassoMaximo.
        const auto trecho = [&](const Vector2& de) {
            const Vector2 falta = *pedido - de;
            const float d = falta.Length();
            if (d <= kPassoMaximo) return *pedido;
            return de + falta * (1.0f / std::ceil(d / kPassoMaximo));
        };
        if (!p.destino) {
            p.destino = trecho(aqui);
            p.chegouEm = -1.0f;
        }
        if (p.chegouEm < 0.0f && (aqui - *p.destino).Length() <= kChegou) p.chegouEm = t;
        if (p.chegouEm >= 0.0f && t - p.chegouEm >= parado && (*pedido - *p.destino).Length() >= kPassoMinimo) {
            p.destino = trecho(*p.destino);
            p.chegouEm = -1.0f;
        }
        return p.destino;
    }
}
