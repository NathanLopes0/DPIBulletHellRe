//
// O pincel do desenho do fundo da batalha.
//

#include "PincelDoFundo.h"

#include <algorithm>
#include <array>
#include <cmath>

#include "../../Motor/Daltonizar.h"

namespace {
    /// Mais fino que isto, o traco se perde na textura pequena: ele engrossa e apaga na mesma medida.
    constexpr float kMenorTraco = 4.0f;
    /// Da metade do campo para baixo, onde quem joga desvia, o desenho apaga ate perder isto.
    constexpr float kApagaEmbaixo = 0.45f;
    constexpr int kFatias = 20;
}

SDL_Vertex PincelDoFundo::Ponto(const float x, const float y, const Rgb cor, const float luz) const {
    const float baixo = std::clamp((y / kAltura - 0.45f) / 0.5f, 0.0f, 1.0f);
    const float alfa = std::clamp(luz * (1.0f - kApagaEmbaixo * baixo), 0.0f, 1.0f) * 255.0f;
    return {{x, y}, Daltonizar::NaTela({cor.r, cor.g, cor.b, static_cast<Uint8>(alfa)}), {0.0f, 0.0f}};
}

void PincelDoFundo::Linha(const float x0, const float y0, const float x1, const float y1, float luz, const Rgb cor,
                          float grossura) const {
    const float comprimento = std::hypot(x1 - x0, y1 - y0);
    if (comprimento < 0.01f || luz <= 0.0f) return;
    if (grossura < kMenorTraco) {
        luz *= grossura / kMenorTraco;
        grossura = kMenorTraco;
    }
    const float nx = -(y1 - y0) / comprimento * grossura / 2.0f, ny = (x1 - x0) / comprimento * grossura / 2.0f;
    const SDL_Vertex v[4] = {Ponto(x0 + nx, y0 + ny, cor, luz), Ponto(x0 - nx, y0 - ny, cor, luz),
                             Ponto(x1 + nx, y1 + ny, cor, luz), Ponto(x1 - nx, y1 - ny, cor, luz)};
    constexpr int indices[6] = {0, 1, 2, 1, 2, 3};
    SDL_RenderGeometry(mR, nullptr, v, 4, indices, 6);
}

void PincelDoFundo::Seta(const float x0, const float y0, const float x1, const float y1, const float luz, const Rgb cor) const {
    Linha(x0, y0, x1, y1, luz, cor);
    const float rumo = std::atan2(y1 - y0, x1 - x0);
    for (const float lado : {2.6f, -2.6f}) {
        Linha(x1, y1, x1 + 14.0f * std::cos(rumo + lado), y1 + 14.0f * std::sin(rumo + lado), luz, cor);
    }
}

void PincelDoFundo::Cheia(const float x, const float y, const float w, const float h, const float luz, const Rgb cor) const {
    Linha(x, y + h / 2.0f, x + w, y + h / 2.0f, luz, cor, h);
}

void PincelDoFundo::Caixa(const float x, const float y, const float w, const float h, const float luz, const Rgb cor) const {
    Linha(x, y, x + w, y, luz, cor, 6.0f);
    Linha(x, y + h, x + w, y + h, luz, cor, 6.0f);
    Linha(x, y, x, y + h, luz, cor, 6.0f);
    Linha(x + w, y, x + w, y + h, luz, cor, 6.0f);
}

void PincelDoFundo::Elipse(const float x, const float y, const float rx, const float ry, const float luz, const Rgb cor,
                           const float grossura, const float ate) const {
    constexpr int kLados = 36;
    for (int i = 0; i < kLados; ++i) {
        const float p = ate * static_cast<float>(i) / kLados, q = ate * static_cast<float>(i + 1) / kLados;
        Linha(x + rx * std::cos(p), y + ry * std::sin(p), x + rx * std::cos(q), y + ry * std::sin(q), luz, cor, grossura);
    }
}

void PincelDoFundo::Roda(const float x, const float y, const float r, const float luz, const Rgb cor, const float miolo) const {
    // O miolo com a luz cheia, e um anel ate a borda, sem luz.
    std::array<SDL_Vertex, 1 + 2 * kFatias> v{};
    std::array<int, 9 * kFatias> indices{};
    v[0] = Ponto(x, y, cor, luz);
    std::size_t n = 0;
    for (int i = 0; i < kFatias; ++i) {
        const float g = kVolta * static_cast<float>(i) / kFatias, c = std::cos(g), s = std::sin(g);
        const int dentro = 1 + 2 * i, vizinho = 1 + 2 * ((i + 1) % kFatias);
        v[static_cast<std::size_t>(dentro)] = Ponto(x + miolo * c, y + miolo * s, cor, luz);
        v[static_cast<std::size_t>(dentro) + 1] = Ponto(x + r * c, y + r * s, cor, 0.0f);
        for (const int k : {0, dentro, vizinho, dentro, dentro + 1, vizinho, dentro + 1, vizinho, vizinho + 1}) indices[n++] = k;
    }
    SDL_RenderGeometry(mR, nullptr, v.data(), static_cast<int>(v.size()), indices.data(), static_cast<int>(indices.size()));
}

void PincelDoFundo::Disco(const float x, const float y, const float r, const float luz, const Rgb cor) const {
    Roda(x, y, r + 1.0f, luz, cor, std::max(0.0f, r - 1.0f));
}

void PincelDoFundo::Clarao(const float x, const float y, const float r, const float luz, const Rgb cor) const {
    Roda(x, y, r, luz, cor, 0.0f);
}

void PincelDoFundo::Escrita(const float x, const float y, const int letras, const float altura, const float luz,
                            const Rgb cor) const {
    // As palavras, de tres a oito letras, com um vao entre elas.
    const float letra = altura * 0.5f;
    for (int de = 0, palavra = 0; de < letras; ++palavra) {
        const int tamanho = std::min(3 + (palavra * 5 + letras) % 6, letras - de);
        Cheia(x + letra * static_cast<float>(de), y + altura * 0.3f, letra * static_cast<float>(tamanho), altura * 0.55f, luz * 0.6f, cor);
        de += tamanho + 1;
    }
}
