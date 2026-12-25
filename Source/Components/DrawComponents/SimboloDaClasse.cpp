//
// O simbolo de cada classe de aprendizado.
//

#include "SimboloDaClasse.h"

#include <algorithm>
#include <cmath>

#include "Pincel.h"

namespace {
    /// Quantos pixels do simbolo cabem no raio: o pequeno e o do verso tem o mesmo desenho, em tamanhos
    /// diferentes.
    constexpr float kPixelsNoRaio = 6.5f;

    /// Uma fileira do simbolo: de 'de' a 'ate' (em raios, a partir do meio), na altura de agora, com as
    /// pontas no pixel mais perto.
    struct Pincelada {
        SDL_Renderer* r;
        Vector2 centro;
        float raio;
        float largura;
        int lado;

        void operator()(const float y, const float de, const float ate) const {
            if (ate <= de) return;
            const auto x = [this](const float u) {
                const auto pixels = static_cast<float>(std::lround(u * raio / static_cast<float>(lado)));
                return static_cast<int>(std::lround(centro.x + pixels * static_cast<float>(lado) * largura));
            };
            int esquerda = x(de), w = x(ate) - x(de);
            // Mais fina que um pixel, ela e um pixel, no lugar do meio dela.
            if (w <= 0) {
                w = std::max(1, static_cast<int>(std::lround(static_cast<float>(lado) * largura)));
                esquerda = static_cast<int>(std::lround(centro.x + 0.5f * (de + ate) * raio * largura)) - w / 2;
            }
            const SDL_Rect fileira{esquerda, static_cast<int>(centro.y + y) - lado / 2, w, lado};
            SDL_RenderFillRect(r, &fileira);
        }
    };

    /// A meia largura da seta na altura 'v' (-1 em cima a 1 embaixo).
    float Seta(const float v) {
        if (v < -0.95f || v > 0.55f) return 0.0f;
        return v < 0.0f ? 0.78f * (v + 0.95f) / 0.95f : 0.27f;
    }

    /// A meia largura da estrela de quatro pontas: a astroide, com os lados para dentro.
    float Estrela(const float v) {
        const float a = std::fabs(v) / 0.98f;
        if (a >= 1.0f) return 0.0f;
        return 0.98f * std::pow(1.0f - std::pow(a, 2.0f / 3.0f), 1.5f);
    }

    /// A meia largura do escudo.
    float Escudo(const float v) {
        if (v < -0.85f || v > 0.95f) return 0.0f;
        if (v < 0.0f) return 0.74f;
        const float u = v / 0.95f;
        return 0.74f * std::sqrt(std::max(0.0f, 1.0f - u * u));
    }
}

namespace SimboloDaClasse {

    SDL_Color Cor(const Aprendizados::Tipo tipo) {
        switch (tipo) {
            case Aprendizados::Tipo::Tiro:       return SDL_Color{120, 200, 255, 255};
            case Aprendizados::Tipo::Raspao:     return SDL_Color{255, 190, 100, 255};
            case Aprendizados::Tipo::Defesa:     return SDL_Color{130, 215, 150, 255};
            case Aprendizados::Tipo::Campo:      return SDL_Color{200, 160, 255, 255};
            // O amarelo da estrela que cai do professor.
            case Aprendizados::Tipo::PontoExtra: return SDL_Color{255, 232, 84, 255};
            case Aprendizados::Tipo::Foco:       return SDL_Color{255, 150, 205, 255};
        }
        return SDL_Color{255, 255, 255, 255};
    }

    void Desenhar(SDL_Renderer* renderer, const Aprendizados::Tipo tipo, const Vector2& centro, const float raio,
                  const SDL_Color cor, const float alfa, const float largura) {
        const int lado = std::max(2, static_cast<int>(std::lround(raio / kPixelsNoRaio)));
        const Pincelada linha{renderer, centro, raio, largura, lado};
        const int alto = static_cast<int>(std::ceil(raio / static_cast<float>(lado))) * lado;
        for (int i = -alto; i <= alto; i += lado) {
            const auto y = static_cast<float>(i);
            const float v = y / raio;
            switch (tipo) {
                case Aprendizados::Tipo::Tiro: {
                    // A seta, e os dois rastros curtos embaixo dela.
                    Pincel::Cor(renderer, cor, alfa);
                    linha(y, -Seta(v), Seta(v));
                    if (v > 0.3f && v < 0.95f) {
                        Pincel::Cor(renderer, cor, alfa * 0.6f);
                        linha(y, -0.62f, -0.44f);
                        linha(y, 0.44f, 0.62f);
                    }
                    break;
                }
                case Aprendizados::Tipo::Raspao: {
                    // O aluno no meio, um ponto cheio, e de cada lado um tiro que passa rente, com o rastro mais
                    // fraco em cima.
                    const float ponto = std::sqrt(std::max(0.0f, 0.40f * 0.40f - v * v));
                    Pincel::Cor(renderer, cor, alfa);
                    if (ponto > 0.0f) linha(y, -ponto, ponto);
                    if (std::fabs(v) > 0.92f) break;
                    const float meia = v < 0.30f ? 0.11f : 0.22f * (0.92f - v) / 0.62f;
                    Pincel::Cor(renderer, cor, v < -0.10f ? alfa * 0.55f : alfa);
                    linha(y, -0.72f - meia, -0.72f + meia);
                    linha(y, 0.72f - meia, 0.72f + meia);
                    break;
                }
                case Aprendizados::Tipo::Defesa: {
                    // O escudo: o miolo translucido, a borda cheia e a cruz do meio.
                    const float fora = Escudo(v);
                    if (fora <= 0.0f) break;
                    const float dentro = v > -0.68f ? Escudo(v / 0.80f) * 0.78f : 0.0f;
                    Pincel::Cor(renderer, cor, alfa);
                    linha(y, -fora, -dentro);
                    linha(y, dentro, fora);
                    Pincel::Cor(renderer, cor, alfa * 0.35f);
                    linha(y, -dentro, dentro);
                    Pincel::Cor(renderer, cor, alfa);
                    if (v > -0.45f && v < 0.45f) linha(y, -0.08f, 0.08f);
                    if (std::fabs(v + 0.08f) < 0.09f) linha(y, -0.38f, 0.38f);
                    break;
                }
                case Aprendizados::Tipo::Campo: {
                    // O alvo: o anel de fora, o ponto do meio, e o campo translucido entre eles.
                    if (std::fabs(v) > 0.92f) break;
                    const auto meia = [v](const float r) { return std::sqrt(std::max(0.0f, r * r - v * v)); };
                    const float fora = meia(0.92f), dentro = meia(0.72f), ponto = meia(0.28f);
                    Pincel::Cor(renderer, cor, alfa);
                    linha(y, -fora, -dentro);
                    linha(y, dentro, fora);
                    Pincel::Cor(renderer, cor, alfa * 0.28f);
                    linha(y, -dentro, dentro);
                    Pincel::Cor(renderer, cor, alfa);
                    linha(y, -ponto, ponto);
                    break;
                }
                case Aprendizados::Tipo::PontoExtra: {
                    // A estrela cheia, e o brilho curto em cada diagonal, por fora dela.
                    const float meia = Estrela(v);
                    if (meia > 0.0f) {
                        Pincel::Cor(renderer, cor, alfa);
                        linha(y, -meia, meia);
                    }
                    if (std::fabs(v) > 0.44f && std::fabs(v) < 0.72f) {
                        Pincel::Cor(renderer, cor, alfa * 0.6f);
                        const float x = std::fabs(v);
                        linha(y, -x - 0.08f, -x + 0.08f);
                        linha(y, x - 0.08f, x + 0.08f);
                    }
                    break;
                }
                case Aprendizados::Tipo::Foco: {
                    // O visor: os quatro cantos do quadro, com o miolo translucido, e o ponto de quem mira no meio.
                    constexpr float kFora = 0.85f, kDentro = 0.63f, kBraco = 0.36f;
                    const float a = std::fabs(v);
                    if (a > kFora) break;
                    Pincel::Cor(renderer, cor, alfa);
                    if (a > kBraco) {
                        const float ate = a > kDentro ? kBraco : kDentro;
                        linha(y, -kFora, -ate);
                        linha(y, ate, kFora);
                    }
                    const float ponto = std::sqrt(std::max(0.0f, 0.30f * 0.30f - v * v));
                    if (ponto > 0.0f) linha(y, -ponto, ponto);
                    if (a > kDentro) break;
                    Pincel::Cor(renderer, cor, alfa * 0.2f);
                    linha(y, -kDentro, -ponto);
                    linha(y, ponto, kDentro);
                    break;
                }
            }
        }
    }
}
