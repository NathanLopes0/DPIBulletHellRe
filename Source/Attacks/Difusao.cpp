//
// O modelo de difusao do Michel: a imagem que sai do ruido.
//

#include "Difusao.h"

#include <algorithm>

#include "../Regras/Variacao.h"

namespace {

    /// Do campo (y para baixo) para o espaco do caminho de um tiro que sai para baixo.
    Vector2 NoCaminho(const Vector2 noCampo) {
        return Vector2(noCampo.y, -noCampo.x);
    }

}

namespace Difusao {

std::vector<Vector2> Pixels(const Desenho& d) {
    size_t largura = 0;
    for (const auto& l : d.linhas) largura = std::max(largura, l.size());

    std::vector<Vector2> pixels;
    const float meio = (static_cast<float>(largura) - 1.0f) / 2.0f;
    for (size_t linha = 0; linha < d.linhas.size(); ++linha) {
        for (size_t coluna = 0; coluna < d.linhas[linha].size(); ++coluna) {
            if (d.linhas[linha][coluna] != '#') continue;
            pixels.emplace_back((static_cast<float>(coluna) - meio) * d.espacamento,
                                d.altura + static_cast<float>(linha) * d.espacamento);
        }
    }
    return pixels;
}

std::vector<std::vector<Vector2>> Caminhos(const Desenho& d) {
    const std::vector<Vector2> pixels = Pixels(d);
    // O que sobra do percurso para ir do professor ao "quase", passando pelo ruido.
    const float resto = d.percurso - kQuase;
    for (const Vector2& p : pixels) {
        if (p.Length() + kQuase >= resto) return {};
    }

    Variacao::Sorteio sorteio(d.semente);
    std::vector<std::vector<Vector2>> caminhos;
    caminhos.reserve(pixels.size());
    for (const Vector2& p : pixels) {
        const float volta = sorteio.Real(0.0f, Math::TwoPi);
        const Vector2 quase = p + Vector2(Math::Cos(volta), Math::Sin(volta)) * kQuase;

        // O ponto do ruido: num rumo qualquer, a distancia em que ir ate ele e dali ao "quase" da
        // exatamente o resto (a elipse com um foco no professor e o outro no "quase").
        const float abertura = Math::ToRadians(sorteio.Real(-kAberturaDoRuido, kAberturaDoRuido));
        const Vector2 rumo(Math::Sin(abertura), Math::Cos(abertura));
        const float distancia = (resto * resto - quase.LengthSq())
                              / (2.0f * (resto - Vector2::Dot(quase, rumo)));

        caminhos.push_back({NoCaminho(rumo * distancia), NoCaminho(quase), NoCaminho(p),
                            NoCaminho(p + Vector2(0.0f, d.queda))});
    }
    return caminhos;
}

}
