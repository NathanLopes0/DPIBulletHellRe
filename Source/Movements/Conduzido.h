//
// O movimento "Conduzido": o professor vai aonde ele mesmo diz.
//

#pragma once

#include <cmath>
#include <optional>

#include "../Motor/Math.h"

/// A parte sem SDL da ConduzidoStrategy (MovementStrategies.h): para onde o professor vai agora.
///
/// A prova diz para onde ele quer ir a cada quadro (Boss::AlvoDoMovimento), e o pedido pode mudar o
/// tempo todo. Sem parada, ele vai atras do pedido de agora. Com parada ('b' do movimento no
/// fases.json), ele anda e para: vai ate um lugar, fica la pelo menos 'parada' segundos - a vez de o
/// aluno acerta-lo -, e so entao vai ao pedido de agora (se ele ficou longe o bastante: um passo curto
/// nao vale a viagem). Cada trecho tem no maximo kTrechoMaximo: um pedido longe e uma caminhada de
/// varios trechos iguais, com uma parada entre um e outro. No caminho ele nao muda de ideia.
namespace Conduzido {

    /// Menos que isso do destino e ja chegou (a estrategia poe o professor em cima do alvo).
    constexpr float kChegou = 2.0f;
    /// Um pedido mais perto que isso do lugar dele nao o tira do lugar.
    constexpr float kPassoMinimo = 40.0f;
    /// O trecho mais longo de uma vez so.
    constexpr float kTrechoMaximo = 280.0f;

    struct Passo {
        std::optional<Vector2> destino;
        float chegouEm = -1.0f;   ///< quando chegou ao destino; -1 enquanto anda
    };

    /// Para onde o professor vai agora. 'aqui' e onde ele esta; 'pedido', para onde a prova quer
    /// que ele va; 't', o relogio da fase. Sem pedido, ele fica onde esta (e o passo recomeca).
    inline std::optional<Vector2> Destino(Passo& p, const Vector2& aqui, const std::optional<Vector2>& pedido,
                                          const float t, const float parada) {
        if (!pedido) {
            p = Passo{};
            return std::nullopt;
        }
        if (parada <= 0.0f) {
            p.destino = pedido;
            return pedido;
        }
        // Um trecho de 'de' rumo ao pedido: a caminhada em trechos iguais de no maximo kTrechoMaximo.
        const auto trecho = [&](const Vector2& de) {
            const Vector2 falta = *pedido - de;
            const float d = falta.Length();
            if (d <= kTrechoMaximo) return *pedido;
            return de + falta * (1.0f / std::ceil(d / kTrechoMaximo));
        };
        if (!p.destino) {
            p.destino = trecho(aqui);
            p.chegouEm = -1.0f;
        }
        if (p.chegouEm < 0.0f && (aqui - *p.destino).Length() <= kChegou) p.chegouEm = t;
        if (p.chegouEm >= 0.0f && t - p.chegouEm >= parada && (*pedido - *p.destino).Length() >= kPassoMinimo) {
            p.destino = trecho(*p.destino);
            p.chegouEm = -1.0f;
        }
        return p.destino;
    }
}
