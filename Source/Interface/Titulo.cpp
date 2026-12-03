//
// O titulo do menu em pecas: o D, o P, o I e o "Bullet Hell", cada um no seu lugar.
//

#include "Titulo.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Titulo {

namespace {
    /// A linha de cima: o quadro comeca na metade de cima da imagem.
    bool EmCima(const Retangulo& q, const float altura) {
        return q.y < altura / 2.0f;
    }
}

std::vector<Colocada> Montar(const std::vector<Retangulo>& quadros, const float largura, const float altura,
                             const bool natal) {
    std::vector<Colocada> saida;
    saida.reserve(quadros.size());
    for (const Retangulo& q : quadros) {
        saida.push_back({q.x + q.w / 2.0f - largura / 2.0f, q.y + q.h / 2.0f - altura / 2.0f, 1.0f});
    }
    if (!natal) return saida;

    // A caixa da linha de cima: ela encolhe em volta do meio dela e o topo desce.
    float esquerda = std::numeric_limits<float>::max(), direita = std::numeric_limits<float>::lowest();
    float topo = std::numeric_limits<float>::max();
    for (const Retangulo& q : quadros) {
        if (!EmCima(q, altura)) continue;
        esquerda = std::min(esquerda, q.x);
        direita = std::max(direita, q.x + q.w);
        topo = std::min(topo, q.y);
    }
    if (esquerda > direita) return saida;
    const float meio = (esquerda + direita) / 2.0f;
    const float topoNovo = topo + kDescidaNoNatal;

    for (size_t i = 0; i < quadros.size(); ++i) {
        const Retangulo& q = quadros[i];
        if (!EmCima(q, altura)) continue;
        const float cx = q.x + q.w / 2.0f;
        const float cy = q.y + q.h / 2.0f;
        saida[i].x = meio + (cx - meio) * kEscalaNoNatal - largura / 2.0f;
        saida[i].y = topoNovo + (cy - topo) * kEscalaNoNatal - altura / 2.0f;
        saida[i].escala = kEscalaNoNatal;
    }
    return saida;
}

int Balanco(const float tempo, const size_t letra) {
    constexpr float kVolta = 6.28318530718f;
    const float fase = tempo / kPeriodoDoBalanco - kAtrasoEntreLetras * static_cast<float>(letra);
    // Para cima primeiro, e em pixels inteiros.
    return static_cast<int>(std::lround(-kAlturaDoBalanco * std::sin(kVolta * fase)));
}

int XDaBala(const float tempo, const Faixa& faixa, const int bala, const float larguraDaTela,
            const float larguraDaBala) {
    const float caminho = larguraDaTela + larguraDaBala;
    if (caminho <= 0.0f || faixa.balas <= 0) return 0;
    const float andado = tempo * faixa.velocidade +
                         caminho * (faixa.atraso + static_cast<float>(bala) / static_cast<float>(faixa.balas));
    float noCaminho = std::fmod(andado, caminho);
    if (noCaminho < 0.0f) noCaminho += caminho;
    // Para a direita, entra pela esquerda; para a esquerda, pela direita.
    const float x = faixa.paraDireita ? noCaminho - larguraDaBala : larguraDaTela - noCaminho;
    return static_cast<int>(std::floor(x));
}

size_t PrimeiraLetra(const std::vector<Retangulo>& quadros, const float altura) {
    size_t melhor = quadros.size();
    for (size_t i = 0; i < quadros.size(); ++i) {
        if (!EmCima(quadros[i], altura)) continue;
        if (melhor == quadros.size() || quadros[i].x < quadros[melhor].x) melhor = i;
    }
    return melhor;
}

}
