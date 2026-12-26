//
// A musica feita para uma luta.
//

#include "PartesDaMusica.h"

#include <cmath>

std::optional<double> PartesDaMusica::Entrar(const double duracao, const double musica) {
    mInicio += mDuracao;
    mDuracao = duracao;
    if (std::fabs(musica - mInicio) <= kFolga) return std::nullopt;
    return mInicio;
}

double RitmoDaMusica::Andar(const float dt, const bool parado) {
    mQuadros.push_back({dt, parado});
    float todo = 0.0f;
    for (const Quadro& q : mQuadros) todo += q.dt;
    for (; mQuadros.size() > 1 && todo - mQuadros.front().dt >= kInstante; mQuadros.pop_front()) todo -= mQuadros.front().dt;

    // As duas somas pela mesma ordem: sem nenhum quadro parado elas sao iguais, e o ritmo e 1 exato. So nele o leitor
    // toca a musica como ela e.
    todo = 0.0f;
    float andou = 0.0f;
    for (const Quadro& q : mQuadros) {
        todo += q.dt;
        if (!q.parado) andou += q.dt;
    }
    return todo > 0.0f ? static_cast<double>(andou) / todo : 1.0;
}
